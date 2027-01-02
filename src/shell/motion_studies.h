/**
 * @file
 * The motion studies of the project and what came of running them (R-MOT-008, R-MOT-009, R-MOT-010).
 */
#pragma once

#include "apart_reader.h"
#include "motion_run.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QTimer>

#include <optional>

class MateKeeping;
class Project;

/** What was asked of a motion study, as the project keeps it. */
struct MotionStudy {
    QString id, kind, name; ///< The kind is `turn`, `travel`, `press` or `custom`.
    QString mate;           ///< The joint whose motor makes the turn.
    QList<MotionWay> plots; ///< The curves that were chosen; empty for those of the run.
    bool collisions = true, references = true;
    QJsonArray rows; ///< Of `custom`: a joint each, with its values over time.
    QString key;     ///< What a run of it now would be made from.

    bool presses() const { return kind == u"press"; }
};

/** A joint that a study can move or plot. */
struct MotionChoice {
    MotionWay way;
    QString name;
    double value = 0;
    std::optional<double> lowest, highest;
    MotionUnit unit;
};

/** What came of a study. */
struct MotionResult {
    /** How far the collision check is. */
    enum class Check { off, running, done, stopped, failed };

    std::optional<MotionRun> run, before; ///< This run, and the one before the last change.
    QString beforeName;                   ///< Such as `before: rocker_l 18 mm`.
    Check check = Check::off;
    MotionCollisions collisions; ///< Only with Check::done.
    std::optional<ButtonPresses> presses;
    bool isOutOfDate = false; ///< Something that it depends on was changed since (R-MOT-008 C5).

    /** What is said of collisions in one line; never that there are none unless they were looked for (R-MOT-009 C8). */
    QString headline() const;
    /** Whether it was checked everywhere and nothing was hit. */
    bool isClear() const { return check == Check::done && collisions.verdict == u"clear"; }
};

/**
 * Keeps the list of studies as the project has it, and runs the chosen one beside the window. What it found stays in memory for as long as
 * the project is open; a study of a project that was just opened has not run yet.
 */
class MotionStudies : public QObject {
    Q_OBJECT
public:
    MotionStudies(Project &project, const MateKeeping &keeping, QObject *parent);

    const QList<MotionStudy> &list() const { return m_list; }
    /** Everything that can move by itself, and the joints with a motor by ID and name. */
    const QList<MotionChoice> &ways() const { return m_ways; }
    const QList<std::pair<QString, QString>> &motors() const { return m_motors; }

    /** The chosen study, or nothing. */
    const MotionStudy *chosen() const;
    void choose(const QString &id);
    /** What came of the chosen study, or nothing. */
    const MotionResult *result() const;
    /** The curves to show of a run: those that were chosen for the study, or else its own. */
    QList<const MotionRun::Track *> curves(const MotionRun &run) const;

    /** Adds a study, or takes the one that asks the same, and chooses it; false with problem() when it is refused. */
    bool take(const QJsonObject &asked);
    /** Changes what the chosen study asks. */
    bool edit(QJsonObject change);
    void remove();

    /** Runs the chosen study; `plays` comes back with moved(). */
    void run(bool plays);
    /** Looks for every contact and not only the first ones. */
    void checkAll();
    /** Ends what runs; what was found before stays. */
    void cancel();
    /** The joints are being moved, or the switches looked at. */
    bool isRunning() const { return !m_running.isEmpty(); }
    bool isChecking() const { return m_collisions.isRunning(); }
    /** Why nothing was done. */
    const QString &problem() const { return m_problem; }

signals:
    /** The studies, the chosen one or the joints are different. */
    void listChanged();
    /** The chosen study has another result, or what is known of it changed. */
    void resultChanged();
    /** A run of the chosen study is there. */
    void moved(bool plays);
    /** Its collisions are there. */
    void checked();

private:
    void refresh();
    void forgetAll();
    void start();
    void startCheck(bool complete);
    bool isCurrent(const QString &key) const;
    void again();
    void fail(const QString &why);
    void takeRun(const QJsonObject &answer);
    void takeCollisions(const QJsonObject &answer);
    void takePresses(const QJsonObject &answer);

    Project &m_project;
    const MateKeeping &m_keeping;
    QList<MotionStudy> m_list;
    QList<MotionChoice> m_ways;
    QList<std::pair<QString, QString>> m_motors;
    QString m_chosen, m_running, m_problem;
    QHash<QString, MotionResult> m_results; ///< By study.
    bool m_plays = false;
    int m_tries = 0; ///< Of this run, as the model changed while it ran.
    QTimer m_wait;
    ApartReader m_movement, m_presses, m_collisions; ///< Last, so that they end first.
};
