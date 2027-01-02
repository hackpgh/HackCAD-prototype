#include "assembly_links.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>

#include <algorithm>

using namespace Qt::StringLiterals;

LinkList::Link LinkList::read(const QJsonObject &one) {
    const bool turns = one["turns"_L1].toBool();
    const auto amount = one["amount"_L1].toString(), steps = one["steps_each"_L1].toString();
    Link link{.id = one["id"_L1].toString(),
              .kind = one["kind"_L1].toString(),
              .name = one["name"_L1].toString(),
              .parent = one["parent"_L1].toString(),
              .drivers = {},
              .driven = one["driven"_L1]["mate"_L1].toString(),
              .sizes = {},
              .ratio = turns ? amount : QCoreApplication::translate("LinkList", "%1 per turn").arg(amount),
              .firmware = (turns ? QCoreApplication::translate("LinkList", "%1 steps per degree") : QCoreApplication::translate("LinkList", "%1 steps per mm")).arg(steps),
              .isReverse = one["reverse"_L1].toBool(),
              .isWhole = one["complete"_L1].toBool(),
              .steps = one["steps"_L1].toInt(),
              .microsteps = one["microsteps"_L1].toInt(),
              .problem = one["problem"_L1].toString()};
    for (const auto &driver : one["drivers"_L1].toArray())
        link.drivers << driver["mate"_L1].toString();
    for (const auto &size : one["sizes"_L1].toArray())
        link.sizes << Size{.name = size["name"_L1].toString(),
                           .value = size["value"_L1].toDouble(),
                           .isStated = size["stated"_L1].toBool(),
                           .isTyped = size["typed"_L1].toBool()};
    if (const auto pair = one["gears"_L1].toObject(); !pair.isEmpty()) {
        Gears gears{.pinionJoint = link.drivers.value(0),
                    .gearJoint = link.driven,
                    .steps = {},
                    .motors = {},
                    .meshKey = pair["meshKey"_L1].toString(),
                    .isFixed = pair["fixed"_L1].toBool()};
        for (const auto &step : pair["steps"_L1].toArray())
            gears.steps << step.toString();
        for (const auto &mate : pair["motors"_L1].toArray())
            gears.motors << mate.toString();
        link.gears = gears;
    }
    if (const auto its = one["belt"_L1]; its.isObject()) {
        Belt belt{.wheels = {}, .clamp = its["clamp"_L1].toString(), .isClosed = its["closed"_L1].toBool(), .length = its["loopText"_L1].toString(),
                  .buy = its[its["stockText"_L1].isString() ? "stockText"_L1 : "buyText"_L1].toString(), .remarks = {}};
        if (const auto slot = its["slot"_L1]; slot.isDouble())
            belt.slot = slot.toDouble();
        for (const auto &wheel : its["wheels"_L1].toArray())
            belt.wheels << wheel.toString();
        for (const auto &remark : its["remarks"_L1].toArray())
            belt.remarks << remark.toString();
        link.belt = belt;
    }
    return link;
}

LinkList LinkList::read(const QByteArray &answer) {
    LinkList list;
    const auto all = QJsonDocument::fromJson(answer).object();
    for (const auto &one : all["links"_L1].toArray())
        list.links << read(one.toObject());
    for (const auto &one : all["drives"_L1].toArray())
        list.motors << Motor{.id = one["id"_L1].toString(),
                             .mate = one["mate"_L1].toString(),
                             .speed = one["speed"_L1].toDouble(),
                             .turns = one["turns"_L1].toBool(),
                             .isStated = one["stated"_L1].toBool(),
                             .isTyped = one["typed"_L1].toBool()};
    return list;
}

const LinkList::Link *LinkList::link(const QString &id) const {
    const auto found = std::ranges::find(links, id, &Link::id);
    return found == links.end() ? nullptr : &*found;
}

QString LinkList::addedSince(const QList<Link> &before) const {
    QString added;
    for (const auto &one : links)
        if (std::ranges::none_of(before, [&](const auto &old) { return old.id == one.id; }))
            added = one.id;
    return added;
}

const LinkList::Link *LinkList::gearsOn(const QString &mate) const {
    const auto found = std::ranges::find_if(links, [&](const Link &link) { return link.gears && (link.gears->pinionJoint == mate || link.gears->gearJoint == mate); });
    return found == links.end() ? nullptr : &*found;
}

const LinkList::Link *LinkList::gearsOf(const QString &step) const {
    const auto found = std::ranges::find_if(links, [&](const Link &link) { return link.gears && link.gears->steps.contains(step); });
    return found == links.end() ? nullptr : &*found;
}

const LinkList::Motor *LinkList::motorOn(const QString &mate) const {
    const auto found = std::ranges::find(motors, mate, &Motor::mate);
    return found == motors.end() ? nullptr : &*found;
}

QString LinkList::nameOf(const QString &kind) {
    return kind == "gears"_L1   ? QCoreApplication::translate("LinkList", "Gear pair")
           : kind == "belt"_L1  ? QCoreApplication::translate("LinkList", "Belt drive")
           : kind == "screw"_L1 ? QCoreApplication::translate("LinkList", "Lead screw")
                                : QCoreApplication::translate("LinkList", "Rack and pinion");
}

bool LinkList::canDrive(const QString &kind, const QString &type) { return type == "revolute"_L1 || (kind == "screw"_L1 && type == "cylindrical"_L1); }

bool LinkList::canBeDriven(const QString &kind, const QString &type) {
    if (type == "slider"_L1)
        return kind != "gears"_L1;
    return type == "revolute"_L1 ? kind == "gears"_L1 || kind == "belt"_L1 : type == "cylindrical"_L1 && kind == "screw"_L1;
}

const MateList::Freedom *LinkList::drivenWay(const MateList::Mate &mate) {
    if (mate.type != "revolute"_L1 && mate.type != "slider"_L1 && mate.type != "cylindrical"_L1)
        return nullptr;
    const auto turning = std::ranges::find_if(mate.freedoms, &MateList::Freedom::turns);
    return turning != mate.freedoms.end() ? &*turning : mate.freedoms.isEmpty() ? nullptr : &mate.freedoms.first();
}
