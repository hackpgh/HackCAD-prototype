/**
 * @file
 * The work of an export by process beside the window: what each group would write, and the files (R-FAB-003).
 */
#pragma once

#include "hackcad/hc_api.h"

#include <QJsonArray>
#include <QString>

#include <atomic>
#include <functional>
#include <memory>

/** What to do with an export by process that the core took. */
struct ProcessExportJob {
    std::shared_ptr<hc_process_export> taken;
    QString project;       ///< Its name, for the printed plans.
    bool writes = false;   ///< Writes the files; otherwise it only tells of them.
    QString folder;        ///< In which the folder of the project goes.
    bool replaces = false; ///< Goes on when the folder of the project is there already.
    std::shared_ptr<std::atomic<bool>> stop = std::make_shared<std::atomic<bool>>(false); ///< Cancel.
};

/** How it ended. */
struct ProcessExportEnd {
    enum How { Done, Exists, Stopped, Failed } how = Failed;
    QString folder;    ///< The name of the project's folder.
    QJsonArray groups; ///< Of `process_export` in hc_schema.json.
    QString problem;   ///< Why it failed.
};

/** Does it on the calling thread; `cancelled` stops it as the flag of the job does. Before the first file it stops at once. */
ProcessExportEnd runProcessExport(const ProcessExportJob &job, const std::atomic<bool> &cancelled);
