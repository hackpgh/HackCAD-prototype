#include "export_job.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <array>
#include <atomic>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>

namespace {

QByteArray compact(const QJsonObject &object) { return QJsonDocument(object).toJson(QJsonDocument::Compact); }

QByteArray optionsText(const ExportOptions &options) {
    QJsonObject object{{QStringLiteral("project"), options.project},
                       {QStringLiteral("format"), options.format},
                       {QStringLiteral("folder"), options.folder},
                       {QStringLiteral("onePerBody"), options.onePerBody},
                       {QStringLiteral("units"), options.inInches ? QStringLiteral("in") : QStringLiteral("mm")},
                       {QStringLiteral("encoding"), QStringLiteral("binary")}};
    switch (options.existing) {
    case ExportOptions::Existing::Ask:
        object[QStringLiteral("existing")] = QStringLiteral("ask");
        break;
    case ExportOptions::Existing::Replace:
        object[QStringLiteral("existing")] = QStringLiteral("replace");
        break;
    case ExportOptions::Existing::KeepBoth:
        object[QStringLiteral("existing")] = QStringLiteral("keep_both");
        break;
    }
    if (!options.names.isEmpty())
        object[QStringLiteral("names")] = QJsonArray::fromStringList(options.names);
    if (options.format == QLatin1String("3mf"))
        object[QStringLiteral("slicer")] = options.slicer;
    return compact(object);
}

QList<ExportFile> filesOf(const char *text) {
    QList<ExportFile> files;
    for (const auto &value : QJsonDocument::fromJson(text).object()[QLatin1String("files")].toArray()) {
        const auto file = value.toObject();
        ExportFile read{.name = file[QLatin1String("name")].toString(),
                        .bodies = {},
                        .triangles = file[QLatin1String("triangles")].toInteger(),
                        .size = file[QLatin1String("size")].toInteger(),
                        .faces = file[QLatin1String("faces")].toInteger(),
                        .plainThreads = file[QLatin1String("plainThreads")].toInteger(),
                        .exists = file[QLatin1String("exists")].toBool()};
        for (const auto &body : file[QLatin1String("bodies")].toArray())
            read.bodies << body.toString();
        files << read;
    }
    return files;
}

OpenEdge edgeOf(const QJsonArray &numbers) {
    std::array<double, 6> at{};
    for (std::size_t i = 0; i < at.size(); ++i)
        at[i] = numbers.at(static_cast<qsizetype>(i)).toDouble();
    return {.from = {at[0], at[1], at[2]}, .to = {at[3], at[4], at[5]}};
}

std::shared_ptr<const render::Body> meshOf(const hc_export &made, const QByteArray &body) {
    const hc_mesh *mesh = nullptr;
    if (hc_export_mesh(&made, body.constData(), &mesh) != HC_OK)
        return nullptr;
    const std::unique_ptr<const hc_mesh, decltype(&hc_free_mesh)> owned(mesh, &hc_free_mesh);
    return std::make_shared<render::Body>(*owned);
}

} // namespace

QByteArray exportRequest(const QStringList &bodies, const QString &quality) {
    return compact({{QStringLiteral("bodies"), QJsonArray::fromStringList(bodies)}, {QStringLiteral("quality"), quality}});
}

ExportReport makeExport(const std::shared_ptr<hc_export> &taken, const std::atomic<bool> &stop) {
    const char *text = nullptr;
    const auto asked = [](void *flag) { return static_cast<const std::atomic<bool> *>(flag)->load() ? 1 : 0; };
    if (hc_make_export(taken.get(), asked, const_cast<std::atomic<bool> *>(&stop), &text) != HC_OK) // the core only reads the flag
        return {.made = nullptr, .bodies = {}, .problem = QString::fromUtf8(hc_last_error())};
    ExportReport report{.made = taken, .bodies = {}, .problem = {}};
    for (const auto &value : QJsonDocument::fromJson(text).object()[QLatin1String("bodies")].toArray()) {
        const auto body = value.toObject();
        const auto id = body[QLatin1String("id")].toString();
        ExportBody read{.id = id,
                        .name = body[QLatin1String("name")].toString(),
                        .problem = body[QLatin1String("problem")].toString(),
                        .triangles = body[QLatin1String("triangles")].toInteger(),
                        .openEdges = {},
                        .mesh = meshOf(*taken, id.toUtf8())};
        for (const auto &edge : body[QLatin1String("openEdges")].toArray())
            read.openEdges.push_back(edgeOf(edge.toArray()));
        report.bodies << std::move(read);
    }
    return report;
}

std::optional<QList<ExportFile>> planExport(hc_export &made, const ExportOptions &options, QString *reason) {
    QList<QJsonObject> notes;
    return planExport(made, options, reason, notes);
}

std::optional<QList<ExportFile>> planExport(hc_export &made, const ExportOptions &options, QString *reason, QList<QJsonObject> &notes) {
    const char *files = nullptr;
    notes.clear();
    if (hc_plan_export(&made, optionsText(options).constData(), &files) != HC_OK) {
        if (reason)
            *reason = QString::fromUtf8(hc_last_error());
        return std::nullopt;
    }
    for (const auto &note : QJsonDocument::fromJson(files).object()[QLatin1String("notes")].toArray())
        notes << note.toObject();
    return filesOf(files);
}

ExportEnd writeExport(hc_export &made, const ExportOptions &options, const ExportProgress &progress) {
    const char *files = nullptr;
    const auto tell = [](void *to, size_t file, double done) { return (*static_cast<const ExportProgress *>(to))(file, done) ? 1 : 0; };
    switch (hc_write_export(&made, optionsText(options).constData(), tell, const_cast<ExportProgress *>(&progress), &files)) {
    case HC_OK:
        return {.files = filesOf(files), .stopped = false, .problem = {},
                .message = QJsonDocument::fromJson(files).object()[QLatin1String("message")].toObject()};
    case HC_STOPPED:
        return {.files = {}, .stopped = true, .problem = {}, .message = {}};
    default:
        return {.files = {}, .stopped = false, .problem = QString::fromUtf8(hc_last_error()), .message = {}};
    }
}
