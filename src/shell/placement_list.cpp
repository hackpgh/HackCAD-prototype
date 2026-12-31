#include "placement_list.h"

#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

render::Vec3 threeIn(const QJsonValue &value) {
    const auto all = value.toArray();
    return {all.at(0).toDouble(), all.at(1).toDouble(), all.at(2).toDouble()};
}

PlacementList::End endIn(const QJsonObject &one) {
    QJsonObject pick;
    for (const auto &key : {"place"_L1, "on"_L1, "name"_L1, "opening"_L1})
        if (one.contains(key))
            pick.insert(key, one[key]);
    return {.instance = one["place"_L1].toString().section(u'/', 0, 0), .pick = pick, .words = one["words"_L1].toString(), .isLost = one.contains("state"_L1)};
}

PlacementList::Placing placingIn(const QJsonObject &one) {
    PlacementList::Placing its;
    its.id = one["id"_L1].toString();
    its.kind = one["kind"_L1].toString();
    its.name = one["name"_L1].toString();
    its.words = one["words"_L1].toString();
    its.parent = one["parent"_L1].toString();
    its.along = one["along"_L1].toString();
    if (one.contains("value"_L1))
        its.value = one["value"_L1].toDouble();
    its.formula = one["formula"_L1].toString();
    its.isOff = one["off"_L1].toBool();
    its.problem = one["problem"_L1].toString();
    its.conflicts = one["conflicts"_L1].toVariant().toStringList();
    for (const auto &end : one["ends"_L1].toArray())
        its.ends << endIn(end.toObject());
    return its;
}

PlacementList::State stateIn(const QJsonObject &one) {
    using Firmness = PlacementList::Firmness;
    const auto name = one["state"_L1].toString();
    PlacementList::State its;
    its.instance = one["instance"_L1].toString();
    its.firmness = name == "placed"_L1 ? Firmness::Placed : name == "partly"_L1 ? Firmness::Partly : Firmness::Free;
    its.words = one["words"_L1].toString();
    for (const auto &way : one["ways"_L1].toArray())
        its.ways << PlacementList::Way{.turns = way["turns"_L1].toBool(), .way = threeIn(way["way"_L1]), .through = threeIn(way["through"_L1])};
    return its;
}

} // namespace

PlacementList PlacementList::read(const QByteArray &answer) {
    const auto all = QJsonDocument::fromJson(answer).object();
    PlacementList list;
    for (const auto &one : all["placings"_L1].toArray())
        list.placings << placingIn(one.toObject());
    for (const auto &one : all["states"_L1].toArray())
        list.states << stateIn(one.toObject());
    const auto totals = all["totals"_L1];
    list.placed = totals["placed"_L1].toInt();
    list.partly = totals["partly"_L1].toInt();
    list.free = totals["free"_L1].toInt();
    return list;
}

const PlacementList::Placing *PlacementList::placing(const QString &id) const {
    const auto found = std::ranges::find(placings, id, &Placing::id);
    return found == placings.end() ? nullptr : &*found;
}

QList<const PlacementList::Placing *> PlacementList::of(const QString &instance) const {
    QList<const Placing *> found;
    for (const auto &one : placings)
        if (std::ranges::any_of(one.ends, [&](const End &end) { return end.instance == instance; }))
            found << &one;
    return found;
}

const PlacementList::State *PlacementList::state(const QString &instance) const {
    const auto found = std::ranges::find(states, instance, &State::instance);
    return found == states.end() ? nullptr : &*found;
}

bool PlacementList::isIn(const QString &parent) const {
    return std::ranges::any_of(placings, [&](const Placing &one) { return one.parent == parent; });
}
