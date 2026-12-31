#include "tutorial_offer.h"

#include "project.h"
#include "translations.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

using namespace Qt::StringLiterals;

QList<TutorialOffer> tutorialOffers(const Project &project) {
    QList<TutorialOffer> offers;
    const auto read = QJsonDocument::fromJson(project.query(u"tutorials"_s).value_or(QByteArray())).object();
    for (const auto &value : read["tutorials"_L1].toArray()) {
        const auto one = value.toObject();
        offers.append({.id = one["id"_L1].toString(),
                       .type = one["type"_L1].toString(),
                       .toolSets = one["toolSets"_L1].toVariant().toStringList(),
                       .name = coreWords(one["name"_L1].toString()),
                       .make = coreWords(one["make"_L1].toString()),
                       .finished = coreWords(one["finished"_L1].toString()),
                       .picture = one["picture"_L1].toString(),
                       .minutes = one["minutes"_L1].toInt(),
                       .steps = one["steps"_L1].toInt()});
    }
    return offers;
}
