/**
 * @file
 * The work of a batch export, on a thread of its own: a file for each variant, one after the other (R-PRM-016).
 */
#pragma once

#include "export_job.h"

#include <QList>
#include <QString>
#include <QStringList>

#include <atomic>
#include <climits>
#include <functional>
#include <memory>

/** A file of a batch: its name, whose it is, and the export that the core took for it. */
struct BatchItem {
    QString name; ///< Without its ending.
    QString who;  ///< The variant or the part, for the member.
    std::shared_ptr<hc_export> taken;
    QString problem; ///< Why the core did not take it; then `taken` is null.
};

/** What the thread of a batch and the window share. */
struct BatchProgress {
    std::atomic<int> index = 0;          ///< The file that is made or written now.
    std::atomic<bool> stop = false;      ///< Cancel.
    std::atomic<int> stopAfter = INT_MAX; ///< Stops before this file, as Cancel would; for tests.
};

/** A batch: its files, how they are written, and its progress. */
struct BatchJob {
    QList<BatchItem> items;
    ExportOptions options; ///< `names` is set for each file.
    std::shared_ptr<BatchProgress> progress;
};

/** How a batch ended. */
struct BatchEnd {
    QStringList written; ///< The names of the files, with their endings.
    QStringList failed;  ///< "Thick: the reason", of each file that was left out.
    bool stopped = false;
};

using BatchMake = std::function<ExportReport(const std::shared_ptr<hc_export> &, const std::atomic<bool> &)>;
using BatchWrite = std::function<ExportEnd(hc_export &, const ExportOptions &, const ExportProgress &)>;

/**
 * Builds and writes each file of a batch in turn. A file whose variant does not build, or one of whose bodies cannot be written, is
 * left out with the reason, and the others are written all the same (R-PRM-016 C5). Each file is complete or not there at all, for
 * writeExport() writes beside it first; Cancel ends the batch after the files written so far, which stay (DLG-PARAM-04 I2).
 */
BatchEnd runBatch(const BatchJob &job, const BatchMake &make, const BatchWrite &write, const std::atomic<bool> &cancelled);
