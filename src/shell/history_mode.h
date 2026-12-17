/**
 * @file
 * What the timeline says in the hint bar, as a mode of the workspace.
 */
#pragma once

#include "workspace_mode.h"

#include <QObject>

/**
 * Says in the hint bar where a dragged step or the rollback bar lands, SCR-MODEL-02 I5, also with hints off, and that the part is
 * rolled back, S2. It joins after the modes of the tools, so that what a tool says wins over S2.
 */
class HistoryMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Listens to the timeline of the host and joins its list. */
    explicit HistoryMode(const ModeHost &host);

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override;

private:
    Timeline &m_timeline;
};
