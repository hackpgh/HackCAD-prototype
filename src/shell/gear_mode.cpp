#include "gear_mode.h"

#include "assembly_work.h"
#include "gear_preview.h"
#include "picked_place.h"
#include "print_meshes.h"
#include "project.h"
#include "step_edit.h"
#include "theme.h"
#include "viewport.h"
#include "workspace_tabs.h"

#include <QBoxLayout>
#include <QLineF>
#include <QMouseEvent>
#include <QTransform>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <ranges>
#include <utility>

using namespace Qt::StringLiterals;
using render::Vec3;

namespace {

/** A drag that is shorter was a click, in degrees round the large gear. */
constexpr double STILL = 0.05;

double angleOf(const QPointF &to) { return std::atan2(to.y(), to.x()) * 180 / std::numbers::pi; }

/** An angle between two others the short way round, in degrees. */
double shortWay(double from, double to) { return std::remainder(to - from, 360.0); }

} // namespace

GearMode::GearMode(const ModeHost &host, AssemblyWork &work, QObject *parent)
    : AssemblyTool(host, work, new GearPanel(host.project, host.properties.parentWidget()), parent), m_panel(&static_cast<GearPanel &>(shownPanel())),
      m_trial(host.project, u"gear_plan"_s, [this](const QJsonObject &plan) { show(plan); }) {
    if (auto *steps = host.modes.find<StepEdit>())
        steps->offer(u"gear"_s, [this, &switcher = host.workspaces](const QString &step) { // R-HIST-013
            switcher.go(WorkspaceSwitch::Assembly);
            const auto *link = m_work.links().gearsOf(step);
            if (!link)
                return false;
            edit(QString(link->id));
            return isInUse();
        });
}

GearMode::~GearMode() = default;

void GearMode::open() {
    if (!m_work.isShown())
        return;
    close();
    m_panel->begin();
    begin(Shows::newPair);
}

void GearMode::edit(const QString &link) {
    const auto *found = m_work.isShown() ? m_work.links().link(link) : nullptr;
    if (!found || !found->gears)
        return;
    const auto id = found->id; // also of a list that is read anew
    const bool isFixed = found->gears->isFixed;
    m_work.openParent(QString(found->parent));
    close();
    m_link = id;
    m_panel->change(isFixed);
    begin(Shows::pair);
}

void GearMode::begin(Shows shows) {
    m_shows = shows;
    AssemblyTool::begin();
}

void GearMode::forget() {
    m_trial.cancel();
    m_link.clear();
    m_direction.reset();
    m_hovered.reset();
    m_drag.reset();
    m_plan = {};
    m_outlines = {};
}

/** What add_gear_pair or edit_gear_pair takes. */
QJsonObject GearMode::arguments() const {
    auto args = m_panel->arguments();
    if (m_shows == Shows::pair) {
        args.insert("link"_L1, m_link);
        return args;
    }
    args = inOpen(args);
    if (m_direction && args.contains("host"_L1))
        args.insert("direction"_L1, *m_direction);
    return args;
}

void GearMode::tryIt() {
    if (!canAsk())
        return m_trial.cancel();
    if (!m_trial.read({{"type"_L1, m_shows == Shows::newPair ? u"add_gear_pair"_s : u"edit_gear_pair"_s}, {"args"_L1, arguments()}})) {
        m_panel->refuse(m_project.problem());
        m_panel->setAcceptable(false);
    }
}

void GearMode::show(const QJsonObject &plan) {
    if (!isInUse())
        return;
    if (m_drag && !m_drag->isHeld)
        m_drag.reset();
    m_plan = plan;
    m_outlines = {};
    if (plan.contains("at"_L1)) {
        const auto outlines = plan["outlines"_L1].toArray();
        m_outlines = {GearPreview::outlineOf(outlines.at(0)), GearPreview::outlineOf(outlines.at(1))};
    }
    m_panel->show(plan);
    m_view.update();
    announce();
}

void GearMode::follow() {
    const auto isGone = [&](GearPanel::Pick one) {
        const auto &its = m_panel->picked(one);
        return its && !m_work.list().instance(AssemblyList::join(m_work.open(), its->pick["place"_L1].toString()));
    };
    if (m_shows == Shows::pair) {
        const auto *link = m_work.links().link(m_link);
        if (!link || !link->gears)
            return close();
    } else if (isGone(GearPanel::Face) || isGone(GearPanel::Pinion) || isGone(GearPanel::Gear)) {
        return close();
    }
    tryIt();
}

bool GearMode::accept() {
    if (!isInUse())
        return false;
    if (m_shows == Shows::pair && !m_panel->isChanged()) {
        close();
        return true;
    }
    if (!m_panel->isPlaced())
        return false;
    const auto before = m_work.links().links;
    if (!run(m_shows == Shows::newPair ? u"add_gear_pair"_s : u"edit_gear_pair"_s, arguments()))
        return false;
    auto link = m_link;
    if (m_shows == Shows::newPair)
        for (const auto &one : m_work.links().links)
            if (std::ranges::none_of(before, [&](const auto &old) { return old.id == one.id; }))
                link = one.id;
    close();
    emit made(link);
    return true;
}

// In the view ------------------------------------------------------------------------------------------------------------------------

/** The axes of the large gear in the project. */
render::Placement GearMode::place() const {
    const auto at = print_meshes::placementOf(m_plan["at"_L1]);
    return frame().then_inside(at ? render::Placement::of(*at) : render::Placement());
}

double GearMode::top() const { return m_plan["width"_L1].toDouble() + m_plan["height"_L1].toDouble(); }

std::array<QPolygonF, 2> GearMode::outlines() const {
    if (!m_drag || m_outlines[0].isEmpty())
        return m_outlines;
    // Rolling round the large gear by an angle the pinion turns with it, and once more as far as its teeth roll off.
    const auto teeth = m_plan["pair"_L1]["teeth"_L1].toArray();
    const double roll = teeth.at(0).toDouble() > 0 ? m_drag->by * teeth.at(1).toDouble() / teeth.at(0).toDouble() : 0;
    const auto middle = GearPreview::middleOf(m_outlines[0]);
    QTransform way;
    way.rotate(m_drag->by);
    way.translate(middle.x(), middle.y());
    way.rotate(roll);
    way.translate(-middle.x(), -middle.y());
    return {way.map(m_outlines[0]), m_outlines[1]};
}

std::optional<std::array<Vec3, 2>> GearMode::middles() const {
    const auto drawn = outlines();
    if (drawn[0].isEmpty() || drawn[1].isEmpty())
        return {};
    const auto at = place();
    const auto pinion = GearPreview::middleOf(drawn[0]);
    return std::array{at.point({pinion.x(), pinion.y(), top()}), at.point({0, 0, top()})};
}

void GearMode::draw(render::View &view, const ViewColours &colours) {
    view.hovered = m_hovered;
    const auto drawn = outlines();
    if (drawn[0].isEmpty() || drawn[1].isEmpty())
        return;
    const auto at = place();
    render::Lines lines;
    for (const auto &[outline, height] : {std::pair(drawn[0], top()), std::pair(drawn[1], m_plan["width"_L1].toDouble())}) {
        auto &line = lines.emplace_back();
        for (const auto &point : outline)
            line.push_back(at.point({point.x(), point.y(), height}));
        line.push_back(line.front());
    }
    drawOver(view, lines, colours.accent);
}

void GearMode::hover(const std::optional<QPointF> &at) {
    m_hovered.reset();
    if (at && isShown() && m_shows == Shows::newPair)
        m_hovered = PickedPlace::under(m_view, m_work, *at);
}

/** Where a point of the view is on top of the gears, in the axes of the large one. */
std::optional<QPointF> GearMode::onTop(const QPointF &at) const { return onLevel(at, place(), top()); }

/** Shafts hold the pinion where it is. */
bool GearMode::canDrag() const { return isShown() && !m_outlines[0].isEmpty() && !m_plan.contains("fixed"_L1) && m_plan["fits"_L1].toBool(); }

bool GearMode::press(const QMouseEvent &event, bool twice) {
    if (!isShown() || event.button() != Qt::LeftButton)
        return false;
    if (canDrag() && !m_drag)
        if (const auto at = onTop(event.position())) {
            const auto middle = GearPreview::middleOf(m_outlines[0]);
            const auto reach = [&](const QPointF &point) { return QLineF(middle, point).length(); };
            const double outside = std::ranges::max(m_outlines[0] | std::views::transform(reach));
            if (reach(*at) <= outside) {
                m_drag = Drag{.at = angleOf(*at), .by = 0, .isHeld = true};
                return true;
            }
        }
    return twice; // a double-click opens no sub-assembly while places are picked
}

bool GearMode::move(const QMouseEvent &event) {
    if (!m_drag || !m_drag->isHeld)
        return false;
    if (const auto at = onTop(event.position())) {
        const double now = angleOf(*at);
        m_drag->by += shortWay(std::exchange(m_drag->at, now), now);
        m_view.update();
    }
    return true;
}

bool GearMode::release(const QMouseEvent &event) {
    if (!m_drag || !m_drag->isHeld || event.button() != Qt::LeftButton)
        return false;
    m_drag->isHeld = false;
    if (std::abs(m_drag->by) < STILL)
        m_drag.reset();
    else
        bring(m_drag->by);
    m_view.update();
    return true;
}

/** Leaves the pinion so far round the large gear; the core turns it so that its teeth lie in the gaps there. */
void GearMode::bring(double by) {
    const double direction = shortWay(0, m_plan["direction"_L1].toDouble() + by);
    if (m_shows == Shows::newPair) {
        m_direction = direction;
        return tryIt();
    }
    if (m_work.run(u"move_gear"_s, {{"link"_L1, m_link}, {"direction"_L1, direction}}))
        return;
    m_drag.reset();
    m_panel->refuse(m_project.problem());
}

void GearMode::take(const QPointF &at) {
    const auto picked = m_shows == Shows::newPair ? PickedPlace::at(m_view, m_work, m_project, at) : std::nullopt;
    if (!picked)
        return;
    if (picked->pick.isEmpty())
        return m_panel->refuse(picked->problem);
    const auto wanted = m_panel->wanted();
    if (wanted == GearPanel::Face)
        m_direction.reset(); // it counted from another face
    const auto point = frame().back(picked->point);
    m_panel->take({.pick = picked->pick, .at = {point.x, point.y, point.z}, .words = picked->words});
    announce();
}

bool GearMode::click(const QPointF &at) {
    if (!isShown())
        return false;
    take(at);
    return true;
}

void GearMode::escape() {
    if (m_drag && m_drag->isHeld) {
        m_drag.reset();
        m_view.update();
    } else {
        close();
    }
}

std::optional<QString> GearMode::hint() const {
    if (!isInUse())
        return {};
    if (m_shows == Shows::newPair && m_work.list().instances.isEmpty())
        return tr("Gears stand on a part · Make one in Model, or place one with Insert, then click a flat face of it");
    if (!m_panel->isPlaced()) {
        switch (m_panel->wanted()) {
        case GearPanel::Face:
            return tr("Click the flat face that the gears stand on, where the middle of the large gear goes");
        case GearPanel::Pinion:
            return tr("Click the shaft that the small gear sits on");
        case GearPanel::Gear:
            return tr("Now click the shaft of the large gear");
        }
    }
    if (canDrag())
        return tr("Drag the small gear round the large one to move it · OK keeps the pair · Esc closes the panel");
    return tr("OK keeps the pair · Esc closes the panel");
}

std::optional<QString> GearMode::name() const { return isInUse() ? std::optional(tr("Gear pair")) : std::nullopt; }
