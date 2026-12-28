#include "process_export.h"

#include "plan_pages.h"
#include "sheet_pdf.h"

#include <QByteArray>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <atomic>
#include <cstddef>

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

/** Draws the plans of the parts that are cut and gives them to the export, which writes them beside the cut list (R-FAB-003 C3). */
hc_status addPlans(hc_process_export *taken, Flags &flags, const QString &project) {
    const char *text = nullptr;
    if (const auto status = hc_process_export_plans(taken, asked, &flags, &text); status != HC_OK)
        return status;
    const auto pages = PlanPages::of(QJsonDocument::fromJson(text).object(), project);
    const auto pdf = pages.isEmpty() ? QByteArray() : pagesToPdf(pages, PlanPages::title(project));
    return hc_give_process_export_plans(taken, pdf.constData(), size_t(pdf.size()));
}

bool hasPlans(const ProcessExportEnd &end) {
    return std::ranges::any_of(end.groups, [](const QJsonValue &group) {
        return group[QLatin1String("process")] == QLatin1String("cut") && group[QLatin1String("problem")].toString().isEmpty();
    });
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
    if (hasPlans(end))
        if (const auto added = addPlans(job.taken.get(), flags, job.project); added != HC_OK)
            return endOf(added, nullptr);
    const QJsonObject options{{QStringLiteral("folder"), job.folder},
                              {QStringLiteral("existing"), job.replaces ? QStringLiteral("replace") : QStringLiteral("ask")}};
    const auto wrote = hc_write_process_export(job.taken.get(), QJsonDocument(options).toJson(QJsonDocument::Compact).constData(), asked, &flags, &text);
    return endOf(wrote, text);
}
