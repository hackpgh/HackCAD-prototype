#include "batch_export.h"

#include <QCoreApplication>
#include <QFileInfo>

#include <atomic>
#include <cstddef>

namespace {

/** Why a file of a batch cannot be written from what the core made; empty when it can. */
QString problemOf(const ExportReport &report) {
    if (!report.made)
        return report.problem;
    for (const auto &body : report.bodies) {
        if (!body.problem.isEmpty())
            return body.problem;
        if (!body.openEdges.empty())
            return QCoreApplication::translate("BatchExport", "%1 is not closed").arg(body.name);
    }
    return {};
}

} // namespace

BatchEnd runBatch(const BatchJob &job, const BatchMake &make, const BatchWrite &write, const std::atomic<bool> &cancelled) {
    BatchEnd end;
    auto &progress = *job.progress;
    const auto stopped = [&](int at) { return progress.stop.load() || cancelled.load() || at >= progress.stopAfter.load(); };
    for (int i = 0; i < job.items.size(); ++i) {
        const auto &item = job.items[i];
        progress.index = i;
        if (stopped(i)) {
            end.stopped = true;
            break;
        }
        if (!item.taken) {
            end.failed << item.who + QStringLiteral(": ") + item.problem;
            continue;
        }
        const auto report = make(item.taken, progress.stop);
        if (stopped(i)) {
            end.stopped = true;
            break;
        }
        if (const auto problem = problemOf(report); !problem.isEmpty()) {
            end.failed << item.who + QStringLiteral(": ") + problem;
            continue;
        }
        auto options = job.options;
        options.names = {item.name};
        const auto wrote = write(*report.made, options, [&](std::size_t, double) { return progress.stop.load() || cancelled.load(); });
        if (wrote.stopped) {
            end.stopped = true;
            break;
        }
        if (!wrote.problem.isEmpty())
            end.failed << item.who + QStringLiteral(": ") + wrote.problem;
        for (const auto &file : wrote.files)
            end.written << QFileInfo(file.name).fileName();
    }
    return end;
}
