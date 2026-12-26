#include "process_export.h"

#include <QByteArray>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>

#include <atomic>

namespace {

struct Flags {
    const std::atomic<bool> &stop, &cancelled;
};

int asked(void *flags) {
    const auto &both = *static_cast<const Flags *>(flags);
    return both.stop.load() || both.cancelled.load() ? 1 : 0;
}

ProcessExportEnd endOf(hc_status status, const char *text) {
    if (status == HC_STOPPED)
        return {.how = ProcessExportEnd::Stopped, .folder = {}, .groups = {}, .problem = {}};
    if (status != HC_OK)
        return {.how = ProcessExportEnd::Failed, .folder = {}, .groups = {}, .problem = QString::fromUtf8(hc_last_error())};
    const auto report = QJsonDocument::fromJson(text).object();
    return {.how = ProcessExportEnd::Done,
            .folder = report[QLatin1String("folder")].toString(),
            .groups = report[QLatin1String("groups")].toArray(),
            .problem = {}};
}

} // namespace

ProcessExportEnd runProcessExport(const ProcessExportJob &job, const std::atomic<bool> &cancelled) {
    Flags flags{.stop = *job.stop, .cancelled = cancelled};
    const char *text = nullptr;
    const auto status = hc_plan_process_export(job.taken.get(), asked, &flags, &text);
    auto end = endOf(status, text);
    if (!job.writes || end.how != ProcessExportEnd::Done)
        return end;
    if (!job.replaces && QFileInfo::exists(QDir(job.folder).filePath(end.folder))) {
        end.how = ProcessExportEnd::Exists;
        return end;
    }
    const QJsonObject options{{QStringLiteral("folder"), job.folder},
                              {QStringLiteral("existing"), job.replaces ? QStringLiteral("replace") : QStringLiteral("ask")}};
    const auto wrote = hc_write_process_export(job.taken.get(), QJsonDocument(options).toJson(QJsonDocument::Compact).constData(), asked, &flags, &text);
    return endOf(wrote, text);
}
