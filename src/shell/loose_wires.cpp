#include "loose_wires.h"

#include "ghosts.h"
#include "pin_words.h"
#include "project.h"
#include "render_image.h"
#include "settings.h"
#include "theme.h"
#include "viewport.h"
#include "workspace_mode.h"
#include "workspace_tabs.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QMap>
#include <QMenu>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

constexpr double REACH = 12;             ///< How far from a pin a click still means it, in pixels.
constexpr double CLEAR = 4, APART = 8;   ///< A pin this close is meant when the next one is that far off, in pixels.
constexpr QColor CABLE{0x70, 0x76, 0x7d}; ///< Seen on a light and on a dark view.
constexpr qsizetype MOST_CHOICES = 12;   ///< In the list of pins that are close together.
constexpr double MARK = 0.8, FIRST = 2.5; ///< Half the size of the mark of a pin, and of the one picked first, in mm.

render::Colour colourOf(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), 1}; }

std::vector<render::Vec3> pointsOf(const QJsonValue &line) {
    std::vector<render::Vec3> points;
    const auto all = line.toArray();
    for (const auto &one : all)
        points.push_back({one[0].toDouble(), one[1].toDouble(), one[2].toDouble()});
    return points;
}

/** Lines as a shape, without gaps; null when there are none. */
std::shared_ptr<const render::Body> linesOf(const render::Lines &lines) { return lines.empty() ? nullptr : render::dashes(lines, std::numeric_limits<float>::max(), 0); }

void addCross(render::Lines &lines, const QJsonValue &place, double half) {
    if (place.toArray().size() != 3)
        return;
    const render::Vec3 at{place[0].toDouble(), place[1].toDouble(), place[2].toDouble()};
    lines.push_back({{at.x - half, at.y, at.z}, {at.x + half, at.y, at.z}});
    lines.push_back({{at.x, at.y - half, at.z}, {at.x, at.y + half, at.z}});
    lines.push_back({{at.x, at.y, at.z - half}, {at.x, at.y, at.z + half}});
}

void addLine(render::Lines &lines, const QJsonValue &points) {
    if (auto line = pointsOf(points); line.size() > 1)
        lines.push_back(std::move(line));
}

} // namespace

LooseWires::LooseWires(const ModeHost &host)
    : m_project(host.project), m_settings(host.settings), m_viewport(host.viewport), m_workspaces(host.workspaces),
      m_choose([this](const QList<Pin> &pins, const QPoint &at, const std::function<void(const QString &)> &picked) {
          auto *menu = new QMenu(&m_viewport);
          menu->setAttribute(Qt::WA_DeleteOnClose);
          menu->setAccessibleName(tr("Which pin?"));
          for (const auto &pin : pins)
              menu->addAction(QString(pin.label).replace(u'&', u"&&"_s), this, [picked, id = pin.id] { picked(id); });
          menu->popup(at);
      }),
      m_reader(host.project, u"wiring_list"_s, [this](const QJsonObject &list) { take(list); }) {
    setParent(&host.owner);
    m_later.setSingleShot(true);
    connect(&m_later, &QTimer::timeout, this, &LooseWires::read);
    const auto later = [this] {
        m_reader.cancel();
        m_later.start(0);
    };
    for (const auto moved : {&Project::opened, &Project::changed, &Project::rebuildMoved})
        connect(&m_project, moved, this, later);
    connect(&m_project, &Project::bodiesChanged, this, later);
    const auto redraw = [this] { m_viewport.update(); };
    connect(&m_workspaces, &WorkspaceSwitch::shown, this, redraw);
    connect(&m_settings, &Settings::wiresChanged, this, redraw);
    m_viewport.addLayer(*this, Rank::Wires);
    m_viewport.keep(*this);
    later();
}

LooseWires::~LooseWires() = default;

bool LooseWires::isInModel() const { return m_workspaces.workspace() == WorkspaceSwitch::Model; }

/** Asks the core, unless nothing is connected and nobody connects anything: most projects have no circuit. A rebuild asks again. */
void LooseWires::read() {
    if (m_project.isClosed())
        return take({});
    if (!m_picks) {
        const auto netlist = m_project.query(u"netlist"_s);
        const auto circuit = netlist ? QJsonDocument::fromJson(*netlist) : QJsonDocument();
        if (circuit[u"nets"].toArray().isEmpty() && circuit[u"cables"].toArray().isEmpty())
            return take({});
    }
    m_reader.read({});
}

void LooseWires::take(const QJsonObject &list) {
    const bool wasEmpty = m_list.isEmpty();
    m_list = list;
    if (list.isEmpty() && wasEmpty)
        return;
    struct Both {
        render::Lines inModel, inAssembly;
    };
    QMap<QString, Both> lines;
    const auto rows = list[u"rows"].toArray();
    for (const auto &row : rows) {
        auto &both = lines[row[u"colour"].toString()];
        addLine(both.inModel, row[u"model_points"]);
        addLine(both.inAssembly, row[u"points"]);
    }
    m_strands.clear();
    for (auto one = lines.cbegin(); one != lines.cend(); ++one)
        m_strands << Strand{.colour = one.key(), .inModel = linesOf(one->inModel), .inAssembly = linesOf(one->inAssembly)};
    Both cables;
    const auto all = list[u"cables"].toArray();
    for (const auto &cable : all) {
        addLine(cables.inModel, cable[u"model_line"]);
        addLine(cables.inAssembly, cable[u"line"]);
    }
    m_cables = {.colour = {}, .inModel = linesOf(cables.inModel), .inAssembly = linesOf(cables.inAssembly)};
    m_near.reset();
    m_label.reset();
    m_lit = -1;
    shapeLit();
    shapePins();
    emit listRead();
    m_viewport.update();
}

void LooseWires::shapePins() {
    render::Lines all, first;
    if (m_picks) {
        const auto pins = m_list[u"pins"].toArray();
        for (const auto &pin : pins)
            if (pin[u"pin"].toString() == m_firstPin)
                addCross(first, pin[u"model_at"], FIRST);
            else
                addCross(all, pin[u"model_at"], MARK);
    }
    m_pins = linesOf(all);
    m_first = linesOf(first);
}

void LooseWires::shapeLit() {
    render::Lines inModel, inAssembly;
    const auto row = m_lit < 0 ? QJsonValue() : m_list[u"rows"][m_lit];
    addLine(inModel, row[u"model_points"]);
    addLine(inAssembly, row[u"points"]);
    m_litInModel = linesOf(inModel);
    m_litInAssembly = linesOf(inAssembly);
    m_litColour = pin_words::wireColour(row[u"colour"].toString());
}

void LooseWires::setPicking(bool picks) {
    if (picks == m_picks)
        return;
    m_picks = picks;
    m_near.reset();
    m_label.reset();
    if (picks)
        m_later.start(0);
    shapePins();
    m_viewport.update();
}

void LooseWires::setFirst(const QString &pin) {
    m_firstPin = pin;
    shapePins();
    m_viewport.update();
}

void LooseWires::setLit(int row) {
    if (row == m_lit)
        return;
    m_lit = row;
    shapeLit();
    m_viewport.update();
}

int LooseWires::drawnWires() const {
    if (!m_settings.showsWires())
        return 0;
    const auto rows = m_list[u"rows"].toArray();
    return int(std::ranges::count_if(rows, [this](const auto &row) { return row[isInModel() ? u"model_points" : u"points"].toArray().size() > 1; }));
}

// trace: R-ELEC-031.C7, SCR-ELEC-06.E4, I3
void LooseWires::draw(render::View &view, const ViewColours &colours) {
    const bool inModel = isInModel();
    if (!inModel && m_workspaces.workspace() != WorkspaceSwitch::Assembly)
        return;
    const auto add = [&view](const Shape &shape, const QColor &colour, double width) {
        if (shape)
            view.layers.push_back({.body = shape, .fill = {}, .line = colourOf(colour), .width = width, .over = true});
    };
    if (m_settings.showsWires()) {
        add(inModel ? m_cables.inModel : m_cables.inAssembly, CABLE, 5); // below the wires, whose colours are to be seen
        for (const auto &strand : std::as_const(m_strands)) {
            const auto &shape = inModel ? strand.inModel : strand.inAssembly;
            if (strand.colour == "white"_L1) // which a light view would swallow
                add(shape, CABLE, 3.5);
            add(shape, pin_words::wireColour(strand.colour), 1.5);
        }
        const auto &lit = inModel ? m_litInModel : m_litInAssembly;
        add(lit, colours.accent, 6);
        add(lit, m_litColour, 2.5);
    }
    if (!m_picks || !inModel)
        return;
    add(m_pins, colours.accent, 1.5);
    add(m_first, colours.accent, 3);
    if (!m_near)
        return;
    const double ratio = m_viewport.devicePixelRatio();
    if (!m_label || m_labelRatio != ratio)
        m_label = renderImage(valuePicture(m_near->pin.label, false, ratio));
    m_labelRatio = ratio;
    view.labels.push_back({{std::round((m_near->at.x() + 10) * ratio), std::round((m_near->at.y() + 10) * ratio)}, m_label});
}

QList<LooseWires::Near> LooseWires::pinsNear(const QPointF &at) const {
    QList<Near> found;
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const auto &camera = m_viewport.camera();
    const auto pins = m_list[u"pins"].toArray();
    for (const auto &pin : pins) {
        const auto place = pin[u"model_at"].toArray();
        if (place.size() != 3)
            continue;
        const auto seen = camera.project({place[0].toDouble(), place[1].toDouble(), place[2].toDouble()}, size);
        if (camera.perspective && seen.depth <= 0)
            continue;
        if (const double distance = std::hypot(seen.at.x - at.x(), seen.at.y - at.y()); distance <= REACH)
            found << Near{.pin = {.id = pin[u"pin"].toString(), .label = pin[u"label"].toString()}, .at = {seen.at.x, seen.at.y}, .distance = distance};
    }
    std::ranges::stable_sort(found, {}, &Near::distance);
    return found;
}

void LooseWires::hover(const std::optional<QPointF> &at) {
    std::optional<Near> nearest;
    if (m_picks && at && isInModel())
        if (const auto pins = pinsNear(*at); !pins.isEmpty())
            nearest = pins.first();
    if ((nearest ? nearest->pin.id : QString()) == (m_near ? m_near->pin.id : QString()))
        return;
    m_near = std::move(nearest);
    m_label.reset();
    m_viewport.update();
}

// trace: R-ELEC-031.C2, SCR-ELEC-06.I2
bool LooseWires::click(const QPointF &at) {
    if (!m_picks || !isInModel())
        return false;
    const auto pins = pinsNear(at);
    if (pins.isEmpty())
        return false;
    if (pins.size() == 1 || (pins[0].distance <= CLEAR && pins[1].distance >= APART))
        emit pinPicked(pins.first().pin.id);
    else
        ask(pins, at);
    return true;
}

void LooseWires::ask(const QList<Near> &pins, const QPointF &at) {
    QList<Pin> choices;
    for (const auto &one : pins.first(std::min(MOST_CHOICES, pins.size())))
        choices << one.pin;
    m_choose(choices, m_viewport.mapToGlobal(at.toPoint()), [this](const QString &pin) { emit pinPicked(pin); });
}
