#include "cabinets.h"

#include "project.h"

#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

QList<CabinetPart> partsOf(const QJsonValue &read) {
    QList<CabinetPart> parts;
    for (const auto &one : read.toArray()) {
        CabinetPart part{.role = one["role"_L1].toString(),
                         .name = one["name"_L1].toString(),
                         .feature = one["feature"_L1].toString(),
                         .body = one["body"_L1].toString(),
                         .joint = one["joint"_L1].toString(),
                         .stock = one["stock"_L1]["id"_L1].toString(),
                         .size = {},
                         .problem = one["problem"_L1].toString(),
                         .offset = one["offset"_L1].toDouble()};
        if (const auto shown = one["shown"_L1]; shown.isObject())
            part.size = u"%1 × %2 × %3"_s.arg(shown["length"_L1]["text"_L1].toString(), shown["width"_L1]["text"_L1].toString(),
                                              shown["thickness"_L1]["text"_L1].toString());
        parts << part;
    }
    return parts;
}

} // namespace

const CabinetPart *Cabinet::part(const QString &step) const {
    for (const auto *list : {&panels, drawers ? &drawers->parts : nullptr})
        if (list)
            if (const auto found = std::ranges::find(*list, step, &CabinetPart::feature); found != list->end())
                return &*found;
    return nullptr;
}

bool Cabinet::has(const QString &body) const {
    const auto isIn = [&](const QList<CabinetPart> &list) { return std::ranges::find(list, body, &CabinetPart::body) != list.end(); };
    return isIn(panels) || (drawers && (isIn(drawers->parts) || drawers->slides.contains(body)));
}

QList<Cabinet> readCabinets(const Project &project) {
    QList<Cabinet> all;
    const auto read = QJsonDocument::fromJson(project.query(u"cabinets"_s).value_or(QByteArray())).object()["cabinets"_L1].toArray();
    for (const auto &one : read) {
        Cabinet cabinet{.feature = one["feature"_L1].toString(),
                        .name = one["name"_L1].toString(),
                        .problem = one["problem"_L1].toString(),
                        .panels = partsOf(one["panels"_L1]),
                        .drawers = {}};
        if (const auto drawers = one["drawers"_L1]; drawers.isObject()) {
            CabinetDrawers set{.feature = drawers["feature"_L1].toString(),
                               .name = drawers["name"_L1].toString(),
                               .problem = drawers["problem"_L1].toString(),
                               .parts = partsOf(drawers["parts"_L1]),
                               .slides = {}};
            for (const auto &pair : drawers["slides"_L1].toArray())
                set.slides << pair["body"_L1].toString();
            cabinet.drawers = set;
        }
        all << cabinet;
    }
    return all;
}
