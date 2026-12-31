#include "simulation_player.h"

#include "hackcad/hc_api.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <utility>

namespace {

constexpr int FRAME = 8, STEP = 1000; ///< In ms: more often than a screen shows a picture, and the steps with reduced motion.
constexpr double SAME = 1e-6;         ///< Seconds.
constexpr double INTO = 0.005;        ///< Seconds into an operation: at the moment where it begins, the one before is just done.

} // namespace

SimulationPlayer::SimulationPlayer(std::function<bool()> wantsNoMotion, QObject *parent) : QObject(parent), m_wantsNoMotion(std::move(wantsNoMotion)) {
    m_beat.setTimerType(Qt::PreciseTimer);
    connect(&m_beat, &QTimer::timeout, this, &SimulationPlayer::beat);
}

void SimulationPlayer::show(std::shared_ptr<hc_simulation> simulation, const SimulatedJob &job) {
    m_beat.stop();
    m_simulation = std::move(simulation);
    m_job = job;
    go(0);
    emit stateChanged();
}

void SimulationPlayer::clear() {
    if (!m_simulation)
        return;
    m_beat.stop();
    m_simulation.reset();
    m_job = {};
    m_moment = {};
    emit moved();
    emit stateChanged();
}

std::shared_ptr<const hc_mesh> SimulationPlayer::tile(quint32 number) const {
    hc_mesh *mesh = nullptr;
    if (!m_simulation || hc_simulation_tile(m_simulation.get(), number, &mesh) != HC_OK)
        return nullptr;
    return {mesh, &hc_free_mesh};
}

double SimulationPlayer::rate() const {
    switch (m_speed) {
    case Speed::One:
        return 1;
    case Speed::Ten:
        return 10;
    case Speed::Fifty:
        return 50;
    case Speed::Fit:
        break;
    }
    return std::max(m_job.length / FIT, SAME);
}

void SimulationPlayer::setSpeed(Speed speed) {
    m_speed = speed;
    m_from = m_moment.seconds;
    m_since.start();
    emit stateChanged();
}

// trace: R-CAM-021.C4, R-CAM-021.C5, SCR-CAM-03.A2
void SimulationPlayer::play() {
    if (!m_simulation || isPlaying())
        return;
    if (m_moment.seconds >= m_job.length - SAME)
        go(0);
    m_from = m_moment.seconds;
    m_since.start();
    m_beat.start(m_wantsNoMotion() ? STEP : FRAME);
    emit stateChanged();
}

void SimulationPlayer::pause() {
    if (!isPlaying())
        return;
    m_beat.stop();
    emit stateChanged();
}

void SimulationPlayer::beat() {
    const double seconds = m_from + double(m_since.nsecsElapsed()) * 1e-9 * rate();
    go(seconds);
    if (seconds >= m_job.length)
        pause();
}

void SimulationPlayer::step() {
    if (!m_simulation)
        return;
    pause();
    go(m_moment.seconds < m_moment.end - SAME ? m_moment.end : m_moment.next);
}

void SimulationPlayer::seek(double seconds) {
    if (!m_simulation)
        return;
    go(seconds);
    m_from = m_moment.seconds;
    m_since.start();
}

// trace: SCR-CAM-03.A1
void SimulationPlayer::goToOperation(bool isNext) {
    QList<double> starts;
    for (const auto &setup : m_job.setups)
        for (const auto &operation : setup.operations)
            starts << operation.begin;
    if (starts.isEmpty())
        return;
    const double now = m_moment.seconds;
    if (isNext) {
        const auto after = std::ranges::find_if(starts, [now](double start) { return start > now + 2 * INTO; });
        seek(after == starts.end() ? m_job.length : *after + INTO);
        return;
    }
    const auto before = std::find_if(starts.crbegin(), starts.crend(), [now](double start) { return start < now - 2 * INTO; });
    seek(before == starts.crend() || *before <= 0 ? 0 : *before + INTO);
}

void SimulationPlayer::go(double seconds) {
    const char *read = nullptr;
    if (hc_seek_simulation(m_simulation.get(), std::clamp(seconds, 0.0, m_job.length), &read) != HC_OK)
        return;
    m_moment = SimulatedMoment::from(read);
    emit moved();
}
