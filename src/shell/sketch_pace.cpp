#include "sketch_pace.h"

#include "project.h"

#include <utility>

SketchPace::SketchPace(Project &project, QObject *parent) : QObject(parent), m_project(project) {
    m_pause.setSingleShot(true);
    m_pause.setTimerType(Qt::PreciseTimer);
    m_pause.setInterval(PAUSE);
    connect(&m_pause, &QTimer::timeout, this, &SketchPace::request);
    connect(&project, &Project::rebuilt, this, &SketchPace::measured);
}

bool SketchPace::move(const QByteArray &command) {
    if (!m_project.executeLater(command))
        return false;
    m_waits = true;
    if (!m_onRelease)
        m_pause.start(); // again from now: the pointer moved (C3)
    return true;
}

void SketchPace::release() {
    m_pause.stop();
    if (m_waits)
        request();
}

void SketchPace::reset() {
    m_fast = 0;
    setOnRelease(false);
}

void SketchPace::request() {
    m_waits = false;
    if (!m_project.rebuildWaits())
        return; // something else changed the model since, and rebuilt it
    m_asked = true;
    ++m_requests;
    m_project.requestRebuild();
    emit requested();
}

/** How long the rebuild that it asked for took, from the request to the screen (R-HIST-017 C1). */
void SketchPace::measured(qint64 milliseconds) {
    if (!std::exchange(m_asked, false))
        return;
    if (milliseconds > SLOW) {
        m_fast = 0;
        setOnRelease(true);
    } else if (m_onRelease && milliseconds < FAST) {
        if (++m_fast >= 2)
            reset();
    } else {
        m_fast = 0;
    }
}

void SketchPace::setOnRelease(bool onRelease) {
    if (std::exchange(m_onRelease, onRelease) != onRelease)
        emit changed();
}
