#include "repair_state.h"

#include "project.h"
#include "sketch_canvas.h"

#include <QJsonArray>
#include <QJsonDocument>

#include <cstdint>
#include <optional>

RepairState readRepair(const Project &project, const StepToFix &step) {
    RepairState result{.step = step, .missing = {}};
    if (step.failed)
        return result; // the core says why, and no step that can fail takes faces or edges yet
    const auto args = QJsonDocument(QJsonObject{{QStringLiteral("feature"), step.id}}).toJson(QJsonDocument::Compact);
    const auto view = QJsonDocument::fromJson(project.query(QStringLiteral("repair"), args).value_or(QByteArray())).object();
    for (const auto &entry : view[QLatin1String("missing")].toArray()) {
        const auto json = entry.toObject();
        MissingPart part;
        part.isFace = json[QLatin1String("kind")].toString() == QLatin1String("face");
        part.entity = json[QLatin1String("entity")].toString();
        part.what = json[QLatin1String("what")].toString();
        part.maker = json[QLatin1String("maker")].toString();
        part.isLikely = json[QLatin1String("state")].toString() == QLatin1String("likely");
        part.reason = json[QLatin1String("reason")].toString();
        if (json.contains(QLatin1String("place")))
            part.place = readVector(json[QLatin1String("place")].toArray());
        for (const auto &one : json[QLatin1String("candidates")].toArray()) {
            const auto found = one.toObject();
            part.candidates << RepairCandidate{.what = found[QLatin1String("what")].toString(),
                                               .likeness = found[QLatin1String("score")].toDouble(),
                                               .body = found[QLatin1String("body")].toString(),
                                               .number = std::uint32_t(found[QLatin1String("number")].toInt()),
                                               .place = readVector(found[QLatin1String("place")].toArray()),
                                               .target = found[QLatin1String(part.isFace ? "attachment" : "edge")].toObject()};
        }
        result.missing << part;
    }
    return result;
}

std::optional<Coach> readCoach(const QByteArray &view) {
    const auto json = QJsonDocument::fromJson(view).object();
    if (!json.contains(QLatin1String("what")))
        return std::nullopt;
    const auto fix = json[QLatin1String("fix")].toObject();
    return Coach{.step = json[QLatin1String("feature")].toString(),
                 .why = json[QLatin1String("why")].toString(),
                 .other = json[QLatin1String("other")].toString(),
                 .details = json[QLatin1String("details")].toString(),
                 .later = json[QLatin1String("later")].toInt(),
                 .fix = fix[QLatin1String("text")].toString(),
                 .command = fix[QLatin1String("command")].toString(),
                 .arguments = fix[QLatin1String("args")].toObject()};
}
