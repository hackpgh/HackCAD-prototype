#include "exploded_view.h"

#include "print_meshes.h"
#include "viewport.h"

#include <QJsonArray>

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr double NEARLY = 1e-9;

render::Vec3 vectorOf(const QJsonValue &value) { return {value[0].toDouble(), value[1].toDouble(), value[2].toDouble()}; }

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
        step.own = vectorOf(one["own"_L1]);
        step.offset = vectorOf(one["offset"_L1]);
        steps << step;
    }
    return steps;
}

ExplodedView::ExplodedView(Viewport &viewport, QObject *parent) : QObject(parent), m_viewport(viewport) {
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
    if (steps.size() != m_steps.size()) {
        m_run.stop();
        m_plays = false;
        if (m_time)
            m_time = std::min(std::round(*m_time), double(steps.size()));
    }
    m_steps = steps;
    show();
}

void ExplodedView::setShare(double share) {
    const bool leaves = isTogether() && share > 0;
    m_run.stop();
    m_plays = false;
    m_time.reset();
    m_share = std::clamp(share, 0.0, 1.0);
    if (leaves)
        emit leaving();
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
        emit leaving();
    if (!m_time || *m_time >= end)
        m_time = 0;
    run(end, true);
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
        emit leaving();
    m_time = from;
    run(to, false);
}

/** From m_time to a time at one step a second; with less motion a single step jumps, and playing shows each step whole (C5). */
void ExplodedView::run(double to, bool plays) {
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
    m_run.setDuration(std::max(1, int(std::lround(std::abs(to - from) * STEP_TIME))));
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

/** Copies only what is elsewhere than in the picture before. */
void ExplodedView::show() {
    std::unordered_map<std::string, Copy> copies;
    if (!isTogether() || isMoving())
        for (qsizetype i = 0; i < m_steps.size(); ++i) {
            const auto by = offsetOf(i);
            if (render::length(by) < NEARLY)
                continue;
            for (const auto &id : QStringList{m_steps[i].body} + m_steps[i].with) {
                const auto key = id.toStdString();
                const auto found = m_viewport.bodies().bodies().find(key);
                if (found == m_viewport.bodies().bodies().end())
                    continue;
                const auto before = m_copies.find(key);
                if (before != m_copies.end() && before->second.of == found->second && render::length(before->second.by - by) < NEARLY)
                    copies.insert(*before);
                else
                    copies.emplace(key, Copy{.of = found->second,
                                             .body = print_meshes::placedBody(*found->second, {1, 0, 0, 0, 1, 0, 0, 0, 1, by.x, by.y, by.z}),
                                             .by = by});
            }
        }
    m_copies = std::move(copies);
    if (!m_copies.empty()) {
        auto scene = m_viewport.bodies();
        for (const auto &[id, copy] : m_copies)
            scene.set(id, copy.body);
        m_viewport.setStandIn(std::move(scene));
        m_stands = true;
    } else if (std::exchange(m_stands, false)) {
        m_viewport.setStandIn(std::nullopt);
    }
    m_viewport.update();
    emit moved();
}
