/**
 * @file
 * Whether the springs of each mechanism in the assembly match what it lifts (R-MOT-015), read beside the window.
 */
#pragma once

#include "apart_reader.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTimer>

#include <optional>

class AssemblyWork;
class LibraryRail;
class Project;

/**
 * The one reading of the view `lift_checks`, for the panel (DLG-MOTION-06) and the list of joints. Every change of the project makes it
 * out of date at once, and it stays so until the core has looked at the rebuilt parts: an old answer is never taken for a new one.
 */
class LiftChecks : public QObject {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    LiftChecks(Project &project, AssemblyWork &work, LibraryRail &library, QObject *parent);

    /** Whether the results are about the assembly as it is now. */
    bool isCurrent() const { return m_isCurrent; }
    /** Every mechanism with springs in use, as the view describes it; the last ones known while they are not current. */
    const QJsonArray &checks() const { return m_checks; }
    /** The one that an instance belongs to, by its ID; empty when that has no springs. */
    QJsonObject of(const QString &instance) const;
    /** A few words for a result, such as "Too heavy". */
    static QString titleOf(const QJsonObject &check);

signals:
    /** The results are others, or current no longer. */
    void changed();

private:
    void spoil();
    void ask();
    void take(const QJsonObject &answer);

    Project &m_project;
    AssemblyWork &m_work;
    LibraryRail &m_library;
    QJsonArray m_checks;
    QTimer m_soon; ///< Asks when what happens now is over, and again while the parts are rebuilt.
    bool m_isCurrent = false;
    ApartReader m_reader; ///< Last, so that it ends first.
};
