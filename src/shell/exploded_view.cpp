#include "exploded_view.h"

#include "joint_ghost.h"
#include "render_image.h"
#include "renderer.h"
#include "theme.h"
#include "viewport.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QJsonArray>
#include <QKeyEvent>

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

constexpr double NEARLY = 1e-9;

} // namespace

QList<BuildStep> buildSteps(const QJsonObject &answer) {
    QList<BuildStep> steps;
    for (const auto &one : answer["steps"_L1].toArray()) {
        BuildStep step;
        step.body = one["body"_L1].toString();
        step.name = one["name"_L1].toString();
        step.onto = one["onto"_L1].toString();
        step.warning = one["warning"_L1].toString();
        for (const auto &screw : one["with"_L1].toArray())
            step.with << screw.toString();
        step.own = vectorIn(one["own"_L1]);
        step.offset = vectorIn(one["offset"_L1]);
        steps << step;
    }
    return steps;
}

std::optional<int> buildOrderWay(const QKeyEvent &event) {
    if ((event.modifiers() & ~Qt::KeypadModifier) != Qt::NoModifier)
        return {};
    switch (event.key()) {
    case Qt::Key_Left:
        return -1;
    case Qt::Key_Right:
        return 1;
    case Qt::Key_Space:
        return 0;
    default:
        return {};
    }
}

ExplodedView::ExplodedView(Viewport &viewport, QObject *parent)
    : ExplodedView(viewport, parent, {.scene = nullptr, .names = [](const std::string &id) { return QStringList{QString::fromStdString(id)}; }}) {}

ExplodedView::ExplodedView(Viewport &viewport, QObject *parent, Parts parts)
    : QObject(parent), m_viewport(viewport), m_parts(std::move(parts)), m_oneByOne(m_parts.scene != nullptr) {
    if (!m_oneByOne)
        m_parts.scene = [this]() -> const render::Scene & { return m_viewport.bodies(); };
    connect(&m_run, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        if (!isMoving())
            return; // the start and the end are being set
        m_time = value.toDouble();
        show();
    });
    connect(&m_run, &QVariantAnimation::finished, this, [this] {
        m_time = m_target;
        m_plays = false;
        show();
    });
}

ExplodedView::~ExplodedView() {
    m_run.disconnect(this);
    if (m_stands)
        m_viewport.setStandIn(std::nullopt);
}

void ExplodedView::setSteps(const QList<BuildStep> &steps) {
    if (isTogether() && !isMoving())
        m_time.reset(); // a part that is new does not stand apart
    if (steps.size() != m_steps.size()) {
        m_run.stop();
        m_plays = false;
        if (m_time)
            m_time = std::min(std::round(*m_time), double(steps.size()));
    }
    m_steps = steps;
    show();
}

void ExplodedView::together() {
    m_time.reset();
    m_share = 0;
    pause();
}

void ExplodedView::setShare(double share) {
    if (share > 0 && isTogether())
        makeRoom();
    share = std::clamp(share, 0.0, 1.0);
    m_run.stop();
    m_plays = false;
    m_time.reset();
    m_share = m_oneByOne ? 0 : share;
    if (m_oneByOne && share > 0)
        m_time = double(m_steps.size()) * (1 - share);
    show();
}

double ExplodedView::share() const {
    if (!m_time)
        return m_share;
    return m_steps.isEmpty() ? 0 : 1 - *m_time / double(m_steps.size());
}

void ExplodedView::playOrPause() {
    if (isPlaying())
        return pause();
    if (m_steps.isEmpty())
        return;
    const double end = double(m_steps.size());
    if (isTogether())
        makeRoom();
    if (!m_time || *m_time >= end)
        m_time = 0;
    run(end, true);
}

void ExplodedView::swing() {
    if (m_steps.isEmpty())
        return;
    const double end = double(m_steps.size());
    const bool goesApart = isPlaying() ? m_target > 0 : isTogether();
    if (isTogether())
        makeRoom();
    m_time = m_time.value_or(isTogether() ? end : 0);
    run(goesApart ? 0 : end, true, LONGEST_SWING);
}

void ExplodedView::pause() {
    m_run.stop();
    m_plays = false;
    show();
}

void ExplodedView::step(int way) {
    if (m_steps.isEmpty())
        return;
    const double end = double(m_steps.size());
    double from = m_time.value_or(isTogether() ? end : 0);
    if (isMoving() && !m_plays)
        from = m_target; // a further press does not wait for the one before
    const double to = std::clamp(way > 0 ? std::floor(from + NEARLY) + 1 : std::ceil(from - NEARLY) - 1, 0.0, end);
    if (to == from)
        return;
    if (isTogether())
        makeRoom();
    m_time = from;
    run(to, false);
}

/** From m_time to a time at one step a second; with less motion a single step jumps, and playing shows each step whole (C5). */
void ExplodedView::run(double to, bool plays, int longest) {
    const double from = m_time.value_or(0);
    m_run.stop();
    m_plays = plays;
    m_target = to;
    if (!plays && m_viewport.wantsNoMotion()) {
        m_time = to;
        return show();
    }
    m_run.setStartValue(from);
    m_run.setEndValue(to);
    const int time = std::max(1, int(std::lround(std::abs(to - from) * STEP_TIME)));
    m_run.setDuration(longest > 0 ? std::min(time, longest) : time);
    m_run.start();
    show();
}

int ExplodedView::current() const { return m_time ? int(std::ceil(*m_time - NEARLY)) - 1 : -1; }

render::Vec3 ExplodedView::offsetOf(qsizetype step) const {
    const auto &one = m_steps[step];
    if (!m_time)
        return one.offset * m_share;
    // Playing with less motion shows the step of this second as already done.
    const double time = m_viewport.wantsNoMotion() ? std::ceil(*m_time - NEARLY) : *m_time;
    const double left = std::clamp(double(step) + 1 - time, 0.0, 1.0);
    if (left <= 0 || left >= 1)
        return one.offset * left;
    // First to the part that it goes on, which is in its place by now, then along the joint.
    return (one.offset - one.own) * std::max(0.0, 2 * left - 1) + one.own * left;
}

render::Vec3 ExplodedView::offsetIn(const QHash<QString, render::Vec3> &offsets, const std::string &id) const {
    for (const auto &name : m_parts.names(id))
        if (const auto found = offsets.constFind(name); found != offsets.cend())
            return *found;
    return {};
}

void ExplodedView::show() {
    QHash<QString, render::Vec3> offsets;
    if (!isTogether() || isMoving())
        for (qsizetype i = 0; i < m_steps.size(); ++i)
            if (const auto by = offsetOf(i); render::length(by) >= NEARLY)
                for (const auto &name : QStringList{m_steps[i].body} + m_steps[i].with)
                    offsets.insert(name, by);
    if (!offsets.isEmpty()) {
        auto scene = m_parts.scene();
        for (const auto &[id, body] : m_parts.scene().bodies())
            if (const auto by = offsetIn(offsets, id); render::length(by) >= NEARLY) {
                auto placed = body;
                placed.at.shift = placed.at.shift + by;
                scene.set(id, std::move(placed));
            }
        m_viewport.setStandIn(std::move(scene));
        m_stands = true;
    } else if (std::exchange(m_stands, false)) {
        m_viewport.setStandIn(std::nullopt);
    }
    m_viewport.update();
    tellStep();
    emit moved();
}

/** Says the step for those who do not see it. */
void ExplodedView::tellStep() {
    const int step = current();
    if (std::exchange(m_said, step) == step || step < 0 || step >= m_steps.size())
        return;
    QAccessibleAnnouncementEvent event(&m_viewport, tr("Step %1, %2").arg(step + 1).arg(m_steps[step].name));
    QAccessible::updateAccessibility(&event);
}

void ExplodedView::tintCurrent(render::View &view, const ViewColours &colours) const {
    const int step = current();
    if (step < 0 || step >= m_steps.size())
        return;
    const auto &tint = colours.accentFace;
    for (const auto &[id, body] : m_parts.scene().bodies())
        if (m_parts.names(id).contains(m_steps[step].body))
            view.colours[id] = {tint.redF(), tint.greenF(), tint.blueF(), 1};
}

bool ExplodedView::key(QKeyEvent &event) {
    const auto way = buildOrderWay(event);
    if (!way)
        return false;
    event.accept();
    if (event.type() != QEvent::KeyPress)
        return true;
    if (*way != 0)
        step(*way);
    else if (!event.isAutoRepeat())
        m_oneByOne ? swing() : playOrPause();
    return true;
}

/** The view shows all parts where they are farthest apart, so that it does not move while they do. */
void ExplodedView::makeRoom() {
    QHash<QString, render::Vec3> offsets;
    for (const auto &step : m_steps)
        offsets.insert(step.body, step.offset);
    std::vector<render::Vec3> corners;
    for (const auto &[id, body] : m_parts.scene().bodies())
        for (const auto &corner : cornersOf(render::box_of(body))) {
            corners.push_back(corner);
            corners.push_back(corner + offsetIn(offsets, id));
        }
    if (corners.empty())
        return;
    auto camera = m_viewport.camera();
    camera.fit(corners, {double(m_viewport.width()), double(m_viewport.height())});
    m_viewport.goTo({.camera = camera, .untouched = false});
}
