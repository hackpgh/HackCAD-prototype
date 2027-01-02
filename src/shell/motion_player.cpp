#include "motion_player.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <utility>

namespace {

constexpr int FRAME = 8, STEP = 1000; ///< In ms: more often than a screen shows a picture, and the steps with reduced motion.
constexpr double SAME = 1e-6;         ///< Seconds.

} // namespace

MotionPlayer::MotionPlayer(std::function<bool()> wantsNoMotion, QObject *parent) : QObject(parent), m_wantsNoMotion(std::move(wantsNoMotion)) {
    m_beat.setTimerType(Qt::PreciseTimer);
    connect(&m_beat, &QTimer::timeout, this, &MotionPlayer::beat);
}

void MotionPlayer::setLength(double seconds) {
    m_beat.stop();
    m_length = seconds;
    m_stop = std::numeric_limits<double>::infinity();
    m_started = 0;
    go(0);
    emit stateChanged();
}

void MotionPlayer::setSpeed(double speed) {
    m_speed = speed;
    m_from = m_seconds;
    m_since.start();
    emit stateChanged();
}

void MotionPlayer::setStop(double seconds) {
    m_stop = seconds;
    if (isPlaying() && m_started < m_stop - SAME && m_seconds >= m_stop)
        stopThere();
}

// trace: R-MOT-008.C12, SCR-MOTION-01.A2, UXR-MOTION-002.C1
void MotionPlayer::play() {
    if (m_length <= 0 || isPlaying())
        return;
    if (m_seconds >= m_length - SAME)
        go(0);
    m_from = m_started = m_seconds;
    m_since.start();
    m_beat.start(m_wantsNoMotion() ? STEP : FRAME);
    emit stateChanged();
}

void MotionPlayer::pause() {
    if (!isPlaying())
        return;
    m_beat.stop();
    emit stateChanged();
}

void MotionPlayer::seek(double seconds) {
    go(seconds);
    m_from = m_started = m_seconds;
    m_since.start();
}

// trace: SCR-MOTION-01.A1
bool MotionPlayer::use(int key) {
    const double step = m_length / 100;
    switch (key) {
    case Qt::Key_Left:
    case Qt::Key_Down:
        seek(m_seconds - step);
        return true;
    case Qt::Key_Right:
    case Qt::Key_Up:
        seek(m_seconds + step);
        return true;
    case Qt::Key_PageDown:
        seek(m_seconds - 10 * step);
        return true;
    case Qt::Key_PageUp:
        seek(m_seconds + 10 * step);
        return true;
    case Qt::Key_Home:
        seek(0);
        return true;
    case Qt::Key_End:
        seek(m_length);
        return true;
    case Qt::Key_Space:
        toggle();
        return true;
    default:
        return false;
    }
}

// trace: R-MOT-009.C3
void MotionPlayer::beat() {
    const double seconds = m_wantsNoMotion() ? m_seconds + m_length / STEPS * m_speed : m_from + double(m_since.nsecsElapsed()) * 1e-9 * m_speed;
    if (m_started < m_stop - SAME && seconds >= m_stop) {
        stopThere();
        return;
    }
    go(seconds);
    if (seconds >= m_length - SAME)
        pause();
}

void MotionPlayer::stopThere() {
    m_beat.stop();
    m_seconds = std::clamp(m_stop, 0.0, m_length);
    m_started = m_seconds;
    m_isAtStop = true;
    emit moved();
    emit stateChanged();
    emit stopped();
}

void MotionPlayer::go(double seconds) {
    m_seconds = std::clamp(seconds, 0.0, m_length);
    m_isAtStop = false;
    emit moved();
}
