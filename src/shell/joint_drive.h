/**
 * @file
 * Turns or slides one joint with everything that is linked to it, by a handle or as its motor does (R-MOT-002).
 */
#pragma once

#include "apart_reader.h"

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTimer>

#include <optional>

class AssemblyWork;
class Project;

/**
 * Shows how the parts stand while a joint is brought to other values, and keeps where it ended as one step of undo. The core works out
 * each picture beside the window, starting from the one before, so that a joint can go on past a full turn. A value that comes while
 * one is worked out waits, and only the newest counts.
 *
 * run() moves it at a steady speed. The time is counted by advance() alone, which a timer calls while the window shows it and which a
 * test calls by itself; where the joint stands depends on nothing else.
 */
class JointDrive : public QObject {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    JointDrive(Project &project, AssemblyWork &work, QObject *parent);

    /** Shows a joint, which stands at `from` in the project, at another value; again and again while a handle is dragged. */
    void show(const QString &mate, double from, double value);
    /** Lets it move by so much each second, from where it stands. */
    void run(const QString &mate, double from, double perSecond);
    /** So many seconds of a run went by. */
    void advance(double seconds);
    /** Ends a run or a drag, and keeps where the joint stands as one step of undo; false when the core refuses. */
    bool keep();
    /** Ends it; the parts are shown as they stand in the project. */
    void cancel();

    bool isActive() const { return !m_mate.isEmpty(); }
    bool isRunning() const { return m_perSecond.has_value(); }
    /** Whether a picture is worked out. */
    bool isWaiting() const { return m_frames.isRunning(); }
    /** The value that is shown. */
    double value() const { return m_value; }
    /** Leaves the time of a run to whoever calls advance(), for the tests. */
    void setOwnClock(bool isOwn) { m_hasOwnClock = isOwn; }

signals:
    /** The joint is shown at another value; `why` says what stops it there and is empty while it is free. */
    void moved(double value, const QString &why);
    /** A run began or ended. */
    void runningChanged();

private:
    void begin(const QString &mate, double from);
    void ask();
    void take(const QJsonObject &answer);

    AssemblyWork &m_work;
    QString m_mate;
    double m_from = 0, m_value = 0, m_wanted = 0, m_seconds = 0;
    std::optional<double> m_perSecond;
    bool m_hasOwnClock = false, m_isAsked = true;
    QJsonObject m_values; ///< Of all joints in the last picture.
    QTimer m_timer;
    ApartReader m_frames; ///< Last, so that it ends first.
};
