#include "timeline.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

QList<HistoryPart> readHistory(const QByteArray &view) {
    QList<HistoryPart> parts;
    for (const auto &partValue : QJsonDocument::fromJson(view).object().value(u"parts").toArray()) {
        const auto part = partValue.toObject();
        HistoryPart read{.id = part.value(u"id").toString(), .marker = part.value(u"marker").toInt(), .steps = {}};
        for (const auto &stepValue : part.value(u"steps").toArray()) {
            const auto step = stepValue.toObject();
            const auto value = step.value(u"value").toObject();
            HistoryStep one{.id = step.value(u"id").toString(),
                            .type = step.value(u"type").toString(),
                            .name = step.value(u"name").toString(),
                            .suppressed = step.value(u"suppressed").toBool(),
                            .free = step.value(u"free").toBool(),
                            .field = value.value(u"name").toString(),
                            .mm = value.value(u"mm").toDouble(),
                            .formula = value.value(u"formula").toString(),
                            .needs = {},
                            .needed = {},
                            .condition = {},
                            .gone = step.value(u"gone").toString(),
                            .off = {},
                            .link = readLink(step.value(u"link").toObject())};
            if (const auto condition = step.value(u"condition").toObject(); !condition.isEmpty()) {
                one.condition = condition.value(u"text").toString();
                if (condition.value(u"off").toBool())
                    one.off = one.condition;
            }
            for (const auto &need : step.value(u"needs").toArray()) {
                one.needs << need.toObject().value(u"id").toString();
                one.needed << need.toObject().value(u"what").toString();
            }
            read.steps << one;
        }
        parts << read;
    }
    return parts;
}
