#include "mounting_plate_mode.h"

#include "drawing.h"
#include "theme.h"
#include "joint_ghost.h"
#include "project.h"
#include "renderer.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QKeyEvent>
#include <QListWidget>
#include <QPolygonF>

#include <cstddef>
#include <optional>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

constexpr double STEP = 1; ///< One press of an arrow key, in mm (A1).

/** The way an arrow key moves a module over the plate; none for another key. */
QPointF wayOf(int key) {
    switch (key) {
    case Qt::Key_Left: return {-STEP, 0};
    case Qt::Key_Right: return {STEP, 0};
    case Qt::Key_Up: return {0, STEP};
    case Qt::Key_Down: return {0, -STEP};
    default: return {};
    }
}

/** The outline of a board, closed. */
std::vector<render::Vec3> outlineOf(const QJsonValue &corners) {
    std::vector<render::Vec3> points;
    for (const auto &one : corners.toArray())
        points.push_back(vectorIn(one));
    if (!points.empty())
        points.push_back(points.front());
    return points;
}

void addLines(render::View &view, const render::Drawing &lines, const QColor &colour, float width) {
    if (const auto body = lines.body())
        view.layers.push_back({.body = body, .fill = {}, .line = {colour.redF(), colour.greenF(), colour.blueF(), 1}, .width = width, .over = true});
}

} // namespace

MountingPlateMode::MountingPlateMode(const ModeHost &host)
    : PreviewedMode(host, u"mounting_plate_preview"_s), m_panel(new MountingPlatePanel(host.project, host.properties.parentWidget())) {
    setUp(u"mounting_plate"_s, *m_panel, host);
    opens(u"mounting_plate"_s, u"mounting_plate"_s); // R-HIST-013
    listen(*m_panel);
    connect(&m_project, &Project::changed, this, [this] {
        if (mayAdd())
            m_panel->readModules(); // one can be dropped in meanwhile
    });
    followProject();
    connect(m_panel, &MountingPlatePanel::currentChanged, this, [this] { m_viewport.update(); });
    join(host.modes);
}

void MountingPlateMode::begin() {
    m_nudges.clear();
    m_height = QJsonValue::Undefined;
    forgetAnswer();
    m_panel->reset();
    m_panel->nameParts(true);
    m_panel->show();
    show();
}

void MountingPlateMode::forget() {
    forgetAnswer();
    m_nudges.clear();
    m_panel->nameParts(false);
}

bool MountingPlateMode::load(const QJsonObject &step) {
    const auto settings = step["settings"_L1].toObject();
    m_nudges.clear();
    m_height = settings["z"_L1];
    m_panel->load(settings, step["formulas"_L1].toObject());
    show();
    return true;
}

void MountingPlateMode::show() {
    if (!isOn())
        return;
    present(true, [this] { m_panel->modules().setFocus(); });
    ask();
}

QJsonObject MountingPlateMode::arguments() const {
    auto args = m_panel->arguments();
    QJsonObject nudges;
    const auto chosen = m_panel->chosen();
    for (const auto &id : chosen)
        if (const auto way = m_nudges.value(id); !way.isNull())
            nudges.insert(id, QJsonArray{way.x(), way.y()});
    if (!nudges.isEmpty())
        args.insert(u"nudges"_s, nudges);
    if (!edited().isEmpty() && !m_height.isUndefined())
        args.insert(u"z"_s, m_height);
    return args;
}

QJsonObject MountingPlateMode::wish() const {
    if (!m_panel->sizes().isComplete() || m_panel->chosen().isEmpty())
        return {};
    auto args = arguments();
    if (!edited().isEmpty()) {
        args.insert(u"feature"_s, edited());
        if (!args.contains("length"_L1))
            args.insert(u"fitted"_s, true); // the view keeps what is not given
    }
    return {{u"args"_s, args}};
}

void MountingPlateMode::take(const QJsonObject &answer) {
    m_panel->showPreview(answer);
    m_panel->setAcceptable(answer.contains("modules"_L1));
}

void MountingPlateMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn() || !conditionIsMet() || !answer().contains("modules"_L1))
        return;
    const auto &plate = answer();
    const auto low = vectorIn(plate["at"_L1]);
    const auto high = low + render::Vec3{plate["length"_L1].toDouble(), plate["width"_L1].toDouble(), plate["thickness"_L1].toDouble()};
    addGhost(view, boardGhost({QJsonObject{{u"low"_s, QJsonArray{low.x, low.y, low.z}}, {u"high"_s, QJsonArray{high.x, high.y, high.z}}}}), colours.ghost);
    render::Drawing before(render::Plane{}), after(render::Plane{}), chosen(render::Plane{});
    for (const auto &one : plate["modules"_L1].toArray()) {
        const auto to = outlineOf(one["to"_L1]);
        (one["feature"_L1].toString() == m_panel->current() ? chosen : after).line_in_space(to);
        if (one["moved"_L1].toDouble() > 0) { // E5: where it was, and the way it goes
            const auto from = outlineOf(one["from"_L1]);
            before.line_in_space(from);
            for (std::size_t i = 0; i + 1 < from.size() && i + 1 < to.size(); ++i)
                before.line_in_space({from[i], to[i]});
        }
    }
    addLines(view, before, m_panel->palette().color(QPalette::Mid), 1);
    addLines(view, after, colours.ghost, 2);
    addLines(view, chosen, colours.accent, 3);
}

/** Chooses the module under the pointer. */
bool MountingPlateMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    for (const auto &one : answer()["modules"_L1].toArray()) {
        QPolygonF board;
        for (const auto &corner : outlineOf(one["to"_L1])) {
            const auto seen = m_viewport.camera().project(corner, size);
            board << QPointF(seen.at.x, seen.at.y);
        }
        if (board.containsPoint(at, Qt::OddEvenFill)) {
            m_panel->setCurrent(one["feature"_L1].toString());
            break;
        }
    }
    return true;
}

bool MountingPlateMode::key(QKeyEvent &event) {
    const auto way = wayOf(event.key());
    const auto module = m_panel->current();
    if (!isOn() || way.isNull() || module.isEmpty() || event.modifiers() & ~Qt::KeypadModifier || !m_panel->chosen().contains(module))
        return PreviewedMode::key(event);
    if (event.type() == QEvent::ShortcutOverride) {
        event.accept();
    } else if (event.type() == QEvent::KeyPress) {
        m_nudges[module] += way;
        ask();
    }
    return true;
}

std::optional<QString> MountingPlateMode::hint() const {
    if (!isOn())
        return {};
    if (m_panel->modules().count() == 0)
        return tr("Drag modules from the Electronics shelf first.");
    return tr("Click a module and move it with the arrow keys · Enter makes the plate");
}

bool MountingPlateMode::hintIsNeeded() const { return false; }

bool MountingPlateMode::readFields() { return m_panel->sizes().enter(); }

std::optional<ModelOperationMode::Command> MountingPlateMode::command(QString *why) const {
    if (!why && edited().isEmpty()) // the base asks so for a ghost of the step; this tool draws its own
        return std::nullopt;
    if (lacks(m_panel->modules().count() == 0      ? tr("Drag modules from the Electronics shelf first.")
              : m_panel->chosen().isEmpty()        ? tr("Tick at least one module")
              : !m_panel->sizes().isComplete()     ? tr("Type the sizes of the plate")
                                                   : QString(),
              why))
        return std::nullopt;
    return Command{.type = u"add_mounting_plate"_s, .args = arguments()};
}

void MountingPlateMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString MountingPlateMode::saying(const QString &name) const {
    const int count = int(m_panel->chosen().size());
    return count == 1 ? tr("%1 added for 1 module").arg(name) : tr("%1 added for %2 modules").arg(name).arg(count);
}
