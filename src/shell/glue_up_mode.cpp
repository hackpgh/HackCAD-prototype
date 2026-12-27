#include "glue_up_mode.h"

#include "drawing.h"
#include "extrude_arrow.h"
#include "interface_scale.h"
#include "joint_ghost.h"
#include "library_rail.h"
#include "project.h"
#include "renderer.h"
#include "stock_facts.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QMouseEvent>
#include <QPushButton>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

using namespace Qt::StringLiterals;

namespace {

constexpr double CLOSE_BY = 8;       ///< Pixels at 100 % within which the pointer takes a joint.
constexpr double NARROWEST = 25.4;   ///< A board, in mm (R-WOOD-010 C3).

render::Size sizeOf(const Viewport &view) { return {double(view.width()), double(view.height())}; }

} // namespace

GlueUpMode::GlueUpMode(const ModeHost &host) : PreviewedMode(host, u"glue_up_preview"_s), m_panel(new GlueUpPanel(host.project, host.properties.parentWidget())) {
    setUp(u"glue_up"_s, *m_panel, host);
    opens(u"glue_up"_s, u"glue_up"_s); // R-HIST-013
    listen(*m_panel);
    followProject(); // a board can be picked meanwhile
    connect(&m_panel->shelf(), &QPushButton::clicked, this, [&library = host.library] { library.openShelf(u"lumber"_s); });
    join(host.modes);
}

void GlueUpMode::begin() {
    m_place = {};
    m_moved.clear();
    m_shown.reset();
    forgetAnswer();
    m_panel->reset();
    m_panel->nameParts(true);
    m_panel->show();
    show();
}

void GlueUpMode::forget() {
    forgetAnswer();
    m_panel->nameParts(false);
    m_shown.reset();
    m_near.reset();
    m_drag.reset();
}

bool GlueUpMode::load(const QJsonObject &step) {
    const auto settings = step["settings"_L1].toObject();
    m_panel->load(settings, step["formulas"_L1].toObject());
    m_place = {{u"at"_s, settings["at"_L1]}};
    m_moved.clear();
    for (const auto &one : settings["moved"_L1].toArray())
        m_moved << one.toDouble();
    show();
    return true;
}

void GlueUpMode::show() {
    if (!isOn())
        return;
    present(true, [this] { m_panel->enter(); });
    ask();
}

/** What the panel and the joints say; one that was not moved is not sent. */
QJsonObject GlueUpMode::arguments() const {
    auto args = m_panel->sizes().arguments();
    if (std::ranges::any_of(m_moved, [](double one) { return one != 0; })) {
        QJsonArray moved;
        for (const double one : m_moved)
            moved.append(one);
        args.insert(u"moved"_s, moved);
    }
    return args;
}

QJsonObject GlueUpMode::wish() const {
    if (!m_panel->sizes().isComplete())
        return {};
    auto args = arguments();
    if (!edited().isEmpty())
        args.insert(u"feature"_s, edited());
    return {{u"args"_s, args}};
}

void GlueUpMode::take(const QJsonObject &answer) {
    m_panel->showPreview(answer);
    m_panel->setAcceptable(answer.contains("boards"_L1));
    m_shown.reset();
    const auto boards = answer["boards"_L1].toArray();
    if (boards.isEmpty())
        return;
    const auto at = answer["at"_L1];
    const render::Vec3 low{at[0].toDouble(), at[1].toDouble(), 0};
    Shown shown{.low = low, .high = low + render::Vec3{answer["length"_L1].toDouble(), answer["width"_L1].toDouble(), answer["thickness"_L1].toDouble()}, .joints = {}, .widths = {}};
    double across = low.y;
    for (const auto &one : boards) {
        shown.widths << one["width"_L1].toDouble();
        across += shown.widths.last();
        shown.joints << across;
    }
    shown.joints.removeLast(); // the edge of the panel
    if (m_moved.size() != shown.joints.size())
        m_moved = QList<double>(shown.joints.size(), 0.0); // equal boards again
    m_shown = shown;
}

/** Where the pointer is across the panel, on its upper face. */
std::optional<double> GlueUpMode::acrossAt(const QPointF &at) const {
    const auto met = render::meet(m_viewport.camera().ray({at.x(), at.y()}, sizeOf(m_viewport)), render::Plane{.origin = {0, 0, m_shown->high.z}});
    return met ? std::optional(met->y) : std::nullopt;
}

/** The joint under the pointer, along its whole line on the upper face. */
std::optional<int> GlueUpMode::jointAt(const QPointF &at) const {
    if (!isOn() || !m_shown)
        return {};
    std::optional<int> best;
    double nearest = scaled(CLOSE_BY);
    for (int i = 0; i < m_shown->joints.size(); ++i) {
        const auto from = m_viewport.camera().project({m_shown->low.x, m_shown->joints[i], m_shown->high.z}, sizeOf(m_viewport)),
                   to = m_viewport.camera().project({m_shown->high.x, m_shown->joints[i], m_shown->high.z}, sizeOf(m_viewport));
        if (m_viewport.camera().perspective && (from.depth <= 0 || to.depth <= 0))
            continue;
        const QPointF a(from.at.x, from.at.y), along = QPointF(to.at.x, to.at.y) - a, off = at - a;
        const double square = QPointF::dotProduct(along, along);
        const double part = square > 0 ? std::clamp(QPointF::dotProduct(off, along) / square, 0.0, 1.0) : 0;
        const auto away = off - along * part;
        if (const double distance = std::hypot(away.x(), away.y()); distance < nearest) {
            nearest = distance;
            best = i;
        }
    }
    return best;
}

void GlueUpMode::hover(const std::optional<QPointF> &at) {
    if (m_drag)
        return;
    if (const auto near_ = at ? jointAt(*at) : std::nullopt; near_ != m_near) {
        m_near = near_;
        m_viewport.update();
    }
}

bool GlueUpMode::press(const QMouseEvent &event, bool /*twice*/) {
    if (!mayAdd() || event.button() != Qt::LeftButton || event.modifiers())
        return false;
    const auto joint = jointAt(event.position());
    const auto across = joint ? acrossAt(event.position()) : std::nullopt;
    if (!across)
        return false;
    const auto stocks = readStocks(m_project);
    const auto *stock = edited().isEmpty() ? stockFor(stocks, false) : nullptr;
    const double widest = stock && stock->actual.width > 0 ? stock->actual.width : std::numeric_limits<double>::infinity();
    const double one = m_shown->widths[*joint], other = m_shown->widths[*joint + 1];
    // Neither board gets narrower than it may be, nor wider than the lumber.
    m_drag = Drag{.joint = *joint,
                  .from = *across,
                  .was = m_moved[*joint],
                  .least = -std::max(0.0, std::min(one - NARROWEST, widest - other)),
                  .most = std::max(0.0, std::min(other - NARROWEST, widest - one))};
    m_near = joint;
    return true;
}

bool GlueUpMode::move(const QMouseEvent &event) {
    if (!m_drag)
        return false;
    const auto across = acrossAt(event.position());
    if (!across || m_drag->joint >= m_moved.size())
        return true;
    const render::Vec3 middle{(m_shown->low.x + m_shown->high.x) / 2, *across, m_shown->high.z};
    const double step = ExtrudeArrow::step(m_viewport.camera().pixel(middle, sizeOf(m_viewport)), !usesMillimetres(m_project));
    const double by = std::clamp(std::round((*across - m_drag->from) / step) * step, m_drag->least, m_drag->most);
    if (const double now = m_drag->was + by; now != m_moved[m_drag->joint]) {
        m_moved[m_drag->joint] = now;
        ask();
    }
    return true;
}

bool GlueUpMode::release(const QMouseEvent &event) {
    if (!m_drag || event.button() != Qt::LeftButton)
        return false;
    m_drag.reset();
    return true;
}

void GlueUpMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn() || !m_shown || !conditionIsMet())
        return;
    QJsonArray boards;
    double from = m_shown->low.y;
    for (const double width : m_shown->widths) {
        boards.append(QJsonObject{{u"low"_s, QJsonArray{m_shown->low.x, from, m_shown->low.z}}, {u"high"_s, QJsonArray{m_shown->high.x, from + width, m_shown->high.z}}});
        from += width;
    }
    addGhost(view, boardGhost(boards), colours.ghost);
    if (!m_near || *m_near >= m_shown->joints.size())
        return;
    render::Drawing line(render::Plane{});
    const double at = m_shown->joints[*m_near];
    line.line_in_space({{m_shown->low.x, at, m_shown->high.z}, {m_shown->high.x, at, m_shown->high.z}});
    const auto &accent = colours.accent;
    view.layers.push_back({.body = line.body(), .fill = {}, .line = {accent.redF(), accent.greenF(), accent.blueF(), 1}, .width = 4, .over = true});
}

bool GlueUpMode::click(const QPointF & /*at*/) { return isOn(); }

std::optional<QString> GlueUpMode::hint() const {
    if (!isOn())
        return {};
    if (m_shown && !m_shown->joints.isEmpty())
        return tr("Drag a joint between two boards to change their widths");
    return tr("Type the size of the panel · Enter makes it");
}

bool GlueUpMode::hintIsNeeded() const { return false; }

bool GlueUpMode::readFields() { return m_panel->sizes().enter(); }

std::optional<ModelOperationMode::Command> GlueUpMode::command(QString *why) const {
    if (!why && edited().isEmpty()) // the base asks so for a ghost of the step; this tool draws its own
        return std::nullopt;
    if (lacks(m_panel->sizes().isComplete() ? QString() : tr("Type the length, the width and the width of a board"), why))
        return std::nullopt;
    auto args = arguments();
    if (!edited().isEmpty())
        args.insert(u"at"_s, m_place["at"_L1]);
    return Command{.type = u"add_glue_up"_s, .args = args};
}

void GlueUpMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString GlueUpMode::saying(const QString &name) const {
    const auto text = answer()["text"_L1].toString();
    return text.isEmpty() ? tr("%1 added").arg(name) : tr("%1 added: %2").arg(name, text);
}
