#include "snap_mode.h"

#include "assembly_scene.h"
#include "assembly_work.h"
#include "length_field.h"
#include "library_rail.h"
#include "picked_place.h"
#include "project.h"
#include "render_image.h"
#include "sheet_dimensions.h"
#include "theme.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLineF>
#include <QMouseEvent>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;
using render::Vec3;

namespace {

/** How near the pointer has to be to the end of a rail, in pixels of a 100 % screen (C1). */
constexpr double REACH = 20;
/** How near it has to be to a dimension to take it. */
constexpr double GRIP = 8;
/** A dragged offset goes in steps of this, in mm; any other can be typed. */
constexpr double STEP = 0.5;
constexpr double PULLEY = 6.4; ///< The radius on which a GT2 belt runs round 20 teeth.

bool isMotorFile(const QJsonValue &file) {
    const auto its = file.isString() ? QJsonDocument::fromJson(file.toString().toUtf8()).object() : file.toObject();
    return its["metadata"_L1]["tags"_L1].toArray().contains("motor"_L1);
}

} // namespace

SnapMode::SnapMode(const ModeHost &host, AssemblyWork &work, QObject *parent)
    : AssemblyTool(host, work, new SnapPanel(host.project, host.properties.parentWidget()), parent), m_panel(&static_cast<SnapPanel &>(shownPanel())),
      m_library(host.library), m_trial(host.project, u"snap_plan"_s, [this](const QJsonObject &plan) { show(plan); }) {
    connect(&m_library, &LibraryRail::read, this, [this] {
        if (isInUse())
            tryIt(); // now with its pulley
    });
}

SnapMode::~SnapMode() = default;

QJsonObject SnapMode::ends() const {
    const auto answer = m_project.query(u"snap_ends"_s, QJsonDocument(inOpen({})).toJson(QJsonDocument::Compact));
    return answer ? QJsonDocument::fromJson(*answer).object() : QJsonObject();
}

QPointF SnapMode::seen(const Vec3 &point) const {
    const auto at = m_view.camera().project(point, {double(m_view.width()), double(m_view.height())}).at;
    return {at.x, at.y};
}

std::optional<SnapMode::End> SnapMode::endNear(const QPointF &at) const {
    std::optional<End> nearest;
    double best = REACH;
    for (const auto &one : ends()["ends"_L1].toArray()) {
        const auto point = one["at"_L1].toArray();
        const double away = QLineF(at, seen(frame().point({point.at(0).toDouble(), point.at(1).toDouble(), point.at(2).toDouble()}))).length();
        if (away <= best) {
            best = away;
            nearest = End{.rail = one["rail"_L1].toString(), .name = one["end"_L1].toString()};
        }
    }
    return nearest;
}

bool SnapMode::isMotor(const QString &path) const {
    return AssemblyList::parentOf(path) == m_work.open() && ends()["motors"_L1].toArray().contains(AssemblyList::lastOf(path));
}

bool SnapMode::drop(const QJsonObject &libraryPart, const print_meshes::Placement &place, const QPointF &at) {
    if (!m_work.isShown() || !isMotorFile(libraryPart["file"_L1]))
        return false;
    const auto end = endNear(at);
    if (!end || !m_work.insert({{"library"_L1, libraryPart}}, render::Placement::of(place)))
        return false;
    begin(AssemblyList::lastOf(m_work.chosen().value(0)), *end);
    return true;
}

bool SnapMode::offer(const QString &path, const QPointF &at) {
    if (!m_work.isShown() || !isMotor(path))
        return false;
    const auto end = endNear(at);
    if (end)
        begin(AssemblyList::lastOf(path), *end);
    return end.has_value();
}

void SnapMode::pickRail(const QString &path) {
    if (m_work.isShown() && isMotor(path))
        begin(AssemblyList::lastOf(path), {});
}

void SnapMode::begin(const QString &motor, const End &end) {
    close();
    m_panel->begin();
    m_motor = motor;
    m_end = end;
    AssemblyTool::begin();
}

void SnapMode::forget() {
    m_trial.cancel();
    m_motor.clear();
    m_end = {};
    m_hovered.reset();
    m_drag.reset();
    m_plan = {};
    m_work.showElsewhere({});
}

QString SnapMode::pulleyFile() const {
    const auto parts = m_library.parts();
    return parts && parts->part(u"gt2-pulley"_s) ? parts->file(u"gt2-pulley"_s) : QString();
}

QJsonObject SnapMode::arguments() const {
    auto args = m_panel->arguments();
    args.insert("motor"_L1, m_motor);
    args.insert("rail"_L1, m_end.rail);
    args.insert("end"_L1, m_end.name);
    if (m_panel->wantsPulley())
        if (const auto file = pulleyFile(); !file.isEmpty())
            args.insert("pulley"_L1, QJsonObject{{"file"_L1, file}, {"size"_L1, "20 teeth"_L1}});
    return inOpen(args);
}

void SnapMode::tryIt() {
    if (!canAsk() || m_end.rail.isEmpty())
        return m_trial.cancel();
    if (!m_trial.read(arguments())) {
        m_panel->refuse(m_project.problem());
        m_panel->setAcceptable(false);
    }
}

void SnapMode::show(const QJsonObject &plan) {
    if (!isInUse())
        return;
    m_plan = plan;
    if (m_panel->wantsPulley() && pulleyFile().isEmpty()) {
        auto remarks = plan["remarks"_L1].toArray();
        remarks.append(tr("The library is still being read, so the motor gets no pulley yet."));
        m_plan.insert("remarks"_L1, remarks);
    }
    m_panel->show(m_plan);
    if (const auto at = print_meshes::placementOf(plan["motor"_L1]))
        m_work.showElsewhere({{m_motor, render::Placement::of(*at)}});
    else
        m_work.showElsewhere({});
    m_view.update();
    announce();
}

void SnapMode::follow() {
    const auto isGone = [&](const QString &id) { return !id.isEmpty() && !m_work.list().instance(AssemblyList::join(m_work.open(), id)); };
    if (isGone(m_motor) || isGone(m_end.rail))
        return close();
    tryIt();
}

bool SnapMode::accept() {
    if (!isInUse() || m_end.rail.isEmpty() || !run(u"snap_motor"_s, arguments()))
        return false;
    const auto motor = AssemblyList::join(m_work.open(), m_motor);
    close();
    m_work.choose({motor});
    return true;
}

// In the view ------------------------------------------------------------------------------------------------------------------------

/** The middle of the end of the rail, in the project. */
render::Placement SnapMode::place() const {
    const auto at = print_meshes::placementOf(m_plan["place"_L1]);
    return frame().then_inside(at ? render::Placement::of(*at) : render::Placement());
}

std::array<SnapMode::Dimension, 2> SnapMode::dimensions() const {
    const auto at = place();
    const double out = m_plan["out"_L1].toDouble(), beside = m_plan["beside"_L1].toDouble();
    const double x = m_end.name == "start"_L1 ? -out : out, y = m_panel->isBack() ? beside : -beside;
    return {Dimension{.from = at.point({0, y, 0}), .to = at.point({x, y, 0}), .words = exactLength(m_project, out)},
            Dimension{.from = at.point({x, 0, 0}), .to = at.point({x, y, 0}), .words = exactLength(m_project, beside)}};
}

std::array<QPointF, 2> SnapMode::grips() const {
    const auto all = dimensions();
    return {(seen(all[Out].from) + seen(all[Out].to)) / 2, (seen(all[Beside].from) + seen(all[Beside].to)) / 2};
}

void SnapMode::draw(render::View &view, const ViewColours &colours) {
    view.hovered = m_hovered;
    if (!m_plan["fits"_L1].toBool())
        return;
    const auto at = place();
    const auto all = dimensions();
    render::Lines lines;
    for (const auto &one : all)
        lines.push_back({one.from, one.to});
    lines.push_back({at.shift, all[Beside].from}); // the lines that the dimensions count from
    lines.push_back({at.shift, all[Out].from});
    if (m_panel->wantsPulley()) {
        auto &ring = lines.emplace_back();
        const auto middle = at.back(all[Out].to);
        for (int i = 0; i <= 48; ++i) {
            const double angle = i * std::numbers::pi / 24;
            ring.push_back(at.point({middle.x + PULLEY * std::cos(angle), middle.y + PULLEY * std::sin(angle), 0}));
        }
    }
    drawOver(view, lines, colours.accent);
    const double ratio = m_view.devicePixelRatio();
    const auto middles = grips();
    for (std::size_t i = 0; i < all.size(); ++i) {
        const auto label = renderImage(valuePicture(all[i].words, false, ratio));
        view.labels.push_back({{middles[i].x() * ratio - label->width / 2.0, middles[i].y() * ratio - label->height / 2.0}, label});
    }
}

void SnapMode::hover(const std::optional<QPointF> &at) {
    m_hovered.reset();
    if (at && isShown() && m_end.rail.isEmpty())
        m_hovered = PickedPlace::under(m_view, m_work, *at);
}

bool SnapMode::click(const QPointF &at) {
    if (!isShown())
        return false;
    const auto hits = m_end.rail.isEmpty() ? m_view.hitsAt(at) : std::vector<render::Hit>();
    if (hits.empty())
        return true;
    const auto &hit = hits.front();
    const auto rail = AssemblyList::lastOf(AssemblyList::unitIn(assembly_scene::pathOf(hit.item.body), m_work.open()));
    const auto there = frame().back(hit.point);
    double best = std::numeric_limits<double>::max();
    for (const auto &one : ends()["ends"_L1].toArray()) {
        const auto point = one["at"_L1].toArray();
        const double away = render::length(there - Vec3{point.at(0).toDouble(), point.at(1).toDouble(), point.at(2).toDouble()});
        if (!rail.isEmpty() && one["rail"_L1].toString() == rail && away < best) {
            best = away;
            m_end = {.rail = rail, .name = one["end"_L1].toString()};
        }
    }
    if (m_end.rail.isEmpty())
        m_panel->refuse(tr("That is no rail or extrusion of the library. Click one near the end where the motor goes."));
    else
        tryIt();
    announce();
    return true;
}

bool SnapMode::press(const QMouseEvent &event, bool twice) {
    if (!isShown() || event.button() != Qt::LeftButton)
        return false;
    if (m_plan["fits"_L1].toBool()) {
        const auto all = dimensions();
        double best = GRIP;
        for (const auto which : {Out, Beside}) {
            const double away = std::min(distanceToLine(seen(all[which].from), seen(all[which].to), event.position()), QLineF(grips()[which], event.position()).length() / 2);
            if (away <= best) {
                best = away;
                m_drag = Drag{.which = which, .pressed = event.position(), .value = m_plan[which == Out ? "out"_L1 : "beside"_L1].toDouble()};
            }
        }
        if (m_drag)
            return true;
    }
    return twice; // a double-click opens no sub-assembly while the panel is open
}

bool SnapMode::move(const QMouseEvent &event) {
    if (!m_drag)
        return false;
    const auto axes = place();
    const auto from = onLevel(m_drag->pressed, axes, 0), at = onLevel(event.position(), axes, 0);
    if (from && at) {
        const auto way = *at - *from; // the shaft goes as far as the pointer
        const auto stepped = [&](double by) { return std::max(0.0, std::round((m_drag->value + by) / STEP) * STEP); };
        double out = m_plan["out"_L1].toDouble(), beside = m_plan["beside"_L1].toDouble();
        if (m_drag->which == Out)
            out = stepped(m_end.name == "start"_L1 ? -way.x() : way.x());
        else
            beside = stepped(m_panel->isBack() ? way.y() : -way.y());
        m_plan["out"_L1] = out; // the lines follow the pointer at once, and the motor when the core has worked it out
        m_plan["beside"_L1] = beside;
        m_panel->setOffsets(out, beside);
        m_view.update();
    }
    return true;
}

bool SnapMode::release(const QMouseEvent &event) {
    if (!m_drag || event.button() != Qt::LeftButton)
        return false;
    m_drag.reset();
    return true;
}

void SnapMode::escape() {
    if (m_drag)
        m_drag.reset();
    else
        close();
}

std::optional<QString> SnapMode::hint() const {
    if (!isInUse())
        return {};
    if (m_end.rail.isEmpty())
        return tr("Click a rail or an extrusion near the end where the motor goes · Esc closes the panel");
    return tr("Drag a dimension or type it · OK puts the motor there · Esc leaves it where it was");
}

std::optional<QString> SnapMode::name() const {
    if (!isInUse())
        return {};
    const auto *motor = m_work.list().instance(AssemblyList::join(m_work.open(), m_motor));
    return motor ? motor->name : QString();
}
