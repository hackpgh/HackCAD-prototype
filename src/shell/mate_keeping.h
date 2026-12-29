/**
 * @file
 * Keeps the joints of the assembly true after changes elsewhere (R-ASM-004 C3, R-ASM-006 C6).
 */
#pragma once

#include "apart_reader.h"

#include <QObject>

class AssemblyWork;
class Project;

/**
 * While Assembly is shown it asks the core, beside the window, whether a part was changed so that joined parts no longer meet, and
 * whether loose parts now touch others. It then has the parts put together again, or fixes the loose ones where they touch. Both join the step
 * of undo before them. While something can be redone it does nothing, so that an undo is never taken back.
 */
class MateKeeping : public QObject {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    MateKeeping(Project &project, AssemblyWork &work, QObject *parent = nullptr);

    /** Whether it is still looking. */
    bool isRunning() const { return m_upkeep.isRunning(); }
    /** Leaves everything as it is while something else is about to join a part. */
    void setPaused(bool isPaused);

private:
    void look();
    void keep(const QJsonObject &answer);

    Project &m_project;
    AssemblyWork &m_work;
    bool m_isPaused = false;
    ApartReader m_upkeep; ///< Last, so that it ends first.
};
