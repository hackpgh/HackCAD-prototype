#include "joint_drive.h"

#include "assembly_work.h"

#include <QElapsedTimer>

#include <algorithm>
#include <chrono>
#include <memory>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace {

constexpr auto FRAME = 16ms;
/** After a longer pause, as when the computer slept, the motor goes on from where it was. */
constexpr double LONGEST = 0.25;

} // namespace

JointDrive::JointDrive(Project &project, AssemblyWork &work, QObject *parent)
    : QObject(parent), m_work(work), m_frames(project, u"drive_preview"_s, [this](const QJsonObject &answer) { take(answer); }) {
    auto clock = std::make_shared<QElapsedTimer>();
    clock->start();
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(FRAME);
    connect(&m_timer, &QTimer::timeout, this, [this, clock] { advance(std::min(static_cast<double>(clock->nsecsElapsed()) / 1e9, LONGEST)); clock->restart(); });
    connect(this, &JointDrive::runningChanged, this, [clock] { clock->start(); });
}

void JointDrive::begin(const QString &mate, double from) {
    if (m_mate == mate)
        return;
    cancel();
    m_mate = mate;
    m_from = m_value = m_wanted = from;
    m_values = {};
    m_isAsked = true;
}

void JointDrive::show(const QString &mate, double from, double value) {
    begin(mate, from);
    m_wanted = value;
    m_isAsked = false;
    ask();
}

void JointDrive::run(const QString &mate, double from, double perSecond) {
    begin(mate, from);
    m_from = m_value;
    m_seconds = 0;
    m_perSecond = perSecond;
    emit runningChanged();
    if (!m_hasOwnClock)
        m_timer.start();
}

void JointDrive::advance(double seconds) {
    if (!m_perSecond)
        return;
    m_seconds += seconds;
    m_wanted = m_from + *m_perSecond * m_seconds;
    m_isAsked = false;
    ask();
}

/** Asks for the newest value, unless a picture is still worked out; that one asks when it is there. */
void JointDrive::ask() {
    if (m_isAsked || m_frames.isRunning())
        return;
    m_isAsked = true;
    if (!m_frames.read({{"mate"_L1, m_mate}, {"value"_L1, m_wanted}, {"from"_L1, m_values}}))
        cancel(); // the project is worked out anew just now
}

void JointDrive::take(const QJsonObject &answer) {
    if (!isActive())
        return;
    if (!answer["holds"_L1].toBool()) {
        const auto why = answer["reason"_L1].toString();
        const double value = m_value;
        cancel();
        emit moved(value, why);
        return;
    }
    m_value = answer["value"_L1].toDouble();
    m_values = answer["values"_L1].toObject();
    m_work.showElsewhere(AssemblyWork::placedIn(answer));
    const auto why = answer["stopped"_L1].toString();
    emit moved(m_value, why);
    if (isRunning() && !why.isEmpty()) {
        keep(); // the motor stands still where the parts stop it
        return;
    }
    ask();
}

bool JointDrive::keep() {
    if (!isActive())
        return true;
    // A handle that was let go ends where it was put, also when that picture is not there yet. A motor ends where it is seen.
    const auto mate = m_mate;
    const double value = isRunning() ? m_value : m_wanted;
    cancel();
    return m_work.run(u"drive_joint"_s, {{"mate"_L1, mate}, {"value"_L1, value}});
}

void JointDrive::cancel() {
    if (!isActive())
        return;
    const bool wasRunning = m_perSecond.has_value();
    m_timer.stop();
    m_frames.cancel();
    m_perSecond.reset();
    m_mate.clear();
    m_work.showElsewhere({});
    if (wasRunning)
        emit runningChanged();
}
