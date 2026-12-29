#include "assembly_mates.h"

#include "assembly_list.h"
#include "project.h"
#include "stock_facts.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>

#include <algorithm>
#include <iterator>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_L1;

QString words(const char *text) { return QCoreApplication::translate("MateList", text); }

std::optional<MateList::Limit> limitIn(const QJsonValue &value) {
    if (!value.isObject())
        return std::nullopt;
    const auto one = value.toObject();
    return MateList::Limit{.value = one["value"_L1].toDouble(), .formula = one["formula"_L1].toString()};
}

MateList::End endIn(const QJsonObject &one) {
    QJsonObject pick;
    for (const auto &key : {"place"_L1, "on"_L1, "name"_L1})
        if (one.contains(key))
            pick.insert(key, one[key]);
    return {.instance = one["place"_L1].toString().section(u'/', 0, 0), .pick = pick, .isLost = one["state"_L1].toString() == "lost"_L1};
}

} // namespace

MateList::Mate MateList::read(const QJsonObject &one) {
    Mate mate{.id = one["id"_L1].toString(), .type = one["type"_L1].toString(), .parent = one["parent"_L1].toString(),
              .still = endIn(one["still"_L1].toObject()),
              .moving = endIn(one["moving"_L1].toObject()), .axis = placementIn(one["axis"_L1]), .freedoms = {},
              .automatic = one["automatic"_L1].toBool(), .notNeeded = one["notNeeded"_L1].toBool(), .problem = one["problem"_L1].toString(),
              .conflicts = one["conflicts"_L1].toVariant().toStringList()};
    for (const auto &value : one["freedoms"_L1].toArray()) {
        const auto way = value.toObject();
        mate.freedoms << Freedom{.name = way["name"_L1].toString(), .turns = way["turn"_L1].toBool(), .value = way["value"_L1].toDouble(),
                                 .lowest = limitIn(way["lowest"_L1]), .highest = limitIn(way["highest"_L1])};
    }
    return mate;
}

MateList MateList::read(const QByteArray &answer) {
    const auto all = QJsonDocument::fromJson(answer).object();
    MateList list;
    for (const auto &value : all["mates"_L1].toArray())
        list.mates << read(value.toObject());
    for (const auto &value : all["free"_L1].toArray())
        list.free.insert(value["instance"_L1].toString(), value["ways"_L1].toInt());
    return list;
}

const MateList::Mate *MateList::mate(const QString &id) const {
    const auto found = std::ranges::find(mates, id, &Mate::id);
    return found == mates.end() ? nullptr : &*found;
}

QList<const MateList::Mate *> MateList::of(const QString &instance) const {
    QList<const Mate *> found;
    for (const auto &one : mates)
        if (one.still.instance == instance || one.moving.instance == instance)
            found << &one;
    return found;
}

QStringList MateList::fixedTo(const QString &instance, const QString &except) const {
    QStringList group{instance}; // grows by what is fixed to it
    for (qsizetype i = 0; i < group.size(); ++i)
        for (const auto *mate : of(group[i]))
            if (mate->type == "fastened"_L1 && mate->id != except)
                for (const auto &end : {mate->still.instance, mate->moving.instance})
                    if (!group.contains(end))
                        group << end;
    return group;
}

bool MateList::isIn(const QString &parent) const {
    return std::ranges::any_of(mates, [&](const Mate &one) { return one.parent == parent; });
}

QString MateList::shown(const Freedom &freedom, double value, const Project &project) {
    return freedom.turns ? QLocale().toString(value, 'f', QLocale::FloatingPointShortest) + u'°'
                         : project.show(value).text + (usesMillimetres(project) ? u" mm" : u" in");
}

QString MateList::wayName(const QString &freedom) {
    static constexpr std::pair<QLatin1StringView, const char *> NAMES[] = {{"turn"_L1, QT_TRANSLATE_NOOP("MateList", "Turn")},
                                      {"travel"_L1, QT_TRANSLATE_NOOP("MateList", "Travel")},
                                      {"x"_L1, QT_TRANSLATE_NOOP("MateList", "Along")},
                                      {"y"_L1, QT_TRANSLATE_NOOP("MateList", "Across")},
                                      {"tilt_x"_L1, QT_TRANSLATE_NOOP("MateList", "Tilt forward")},
                                      {"tilt_y"_L1, QT_TRANSLATE_NOOP("MateList", "Tilt sideways")}};
    const auto *found = std::ranges::find(NAMES, freedom, [](const auto &one) { return QString(one.first); });
    return found == std::end(NAMES) ? freedom : words(found->second);
}

QString MateList::rangeOf(const Mate &mate, const Project &project) {
    QStringList ranges;
    const auto number = [&](const Freedom &way, double value) { return way.turns ? shown(way, value, project) : project.show(value).text; };
    for (const auto &way : mate.freedoms) {
        if (!way.lowest && !way.highest)
            continue;
        const auto range = way.lowest && way.highest ? words(QT_TRANSLATE_NOOP("MateList", "%1 to %2")).arg(number(way, way.lowest->value), shown(way, way.highest->value, project))
                           : way.lowest              ? words(QT_TRANSLATE_NOOP("MateList", "from %1")).arg(shown(way, way.lowest->value, project))
                                                     : words(QT_TRANSLATE_NOOP("MateList", "up to %1")).arg(shown(way, way.highest->value, project));
        ranges << (mate.freedoms.size() > 1 ? wayName(way.name) + u' ' + range : range);
    }
    if (!ranges.isEmpty())
        return ranges.join(u", ");
    return mate.freedoms.isEmpty() ? QString() : words(QT_TRANSLATE_NOOP("MateList", "No limit"));
}
