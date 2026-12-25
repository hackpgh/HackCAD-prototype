#include "sketch_targets.h"

#include <QCoreApplication>
#include <QHash>
#include <QSet>

#include <algorithm>
#include <cmath>

namespace {

using Kind = SketchDirection::Kind;

/** The words of this file, in the context SketchTargets for the translators' tools as well. */
class TargetWords {
    Q_DECLARE_TR_FUNCTIONS(SketchTargets)
};

QList<SketchDirection> withoutSizes(QList<SketchDirection> all) {
    all.removeIf([](const SketchDirection &one) { return one.kind == Kind::Size; });
    return all;
}

QString capital(const QString &name) { return name.left(1).toUpper() + name.mid(1); }

/** Where something can go, as after "can still". */
QString sayMoves(const QList<SketchDirection> &ways) {
    QList<render::Vec2> moves;
    bool turns = false;
    for (const auto &way : ways) {
        if (way.kind == Kind::Move)
            moves << way.at;
        turns = turns || way.kind == Kind::Turn;
    }
    QString where;
    if (moves.size() > 1)
        where = TargetWords::tr("move in every direction");
    else if (moves.size() == 1 && std::abs(moves[0].y) < 1e-6)
        where = TargetWords::tr("move left and right");
    else if (moves.size() == 1 && std::abs(moves[0].x) < 1e-6)
        where = TargetWords::tr("move up and down");
    else if (moves.size() == 1)
        where = TargetWords::tr("move along one slope");
    if (!turns)
        return where;
    return where.isEmpty() ? TargetWords::tr("turn") : TargetWords::tr("%1 and turn").arg(where);
}

} // namespace

QList<SketchTarget> targetsOf(const SketchRules &rules, const QList<SketchItem> &items) {
    QSet<QString> selected;
    for (const auto &item : items)
        if (item.at.isEmpty())
            selected << item.entity;
    QHash<QString, const SketchFigure *> shapes; // by each of the entities
    for (const auto &shape : rules.shapes())
        for (const auto &entity : shape.entities)
            shapes.insert(entity, &shape);
    QList<SketchTarget> found;
    QSet<const SketchFigure *> whole;
    for (auto next = items.crbegin(); next != items.crend(); ++next) { // a shape stands where its last edge was selected
        const auto &item = *next;
        if (!item.at.isEmpty())
            continue;
        const auto *shape = shapes.value(item.entity);
        if (whole.contains(shape))
            continue;
        const auto isSelected = [&](const QString &edge) { return selected.contains(edge); };
        if (shape && !shape->edges.isEmpty() && std::all_of(shape->edges.begin(), shape->edges.end(), isSelected)) {
            whole << shape;
            const bool isFree = std::any_of(shape->entities.begin(), shape->entities.end(),
                                            [&](const QString &entity) { return rules.stateOf(entity) == ShapeState::Free; });
            found << SketchTarget{shape->name, shape->edges, shape->entities, shape->missing, withoutSizes(shape->directions), isFree, true};
        } else {
            found << SketchTarget{capital(rules.nameOf(item.entity)),
                                  {item.entity},
                                  shape ? shape->entities : QStringList{item.entity},
                                  {},
                                  withoutSizes(rules.directionsOf(item.entity)),
                                  rules.stateOf(item.entity) == ShapeState::Free,
                                  false};
        }
    }
    std::reverse(found.begin(), found.end());
    return found;
}

QList<SketchTarget> movingPartsOf(const SketchRules &rules, const SketchTarget &target) {
    if (!target.moves.isEmpty())
        return {target};
    QList<SketchTarget> parts;
    if (target.isWhole && target.entities.size() > 1)
        for (const auto &edge : target.entities)
            if (const auto moves = withoutSizes(rules.directionsOf(edge)); !moves.isEmpty())
                parts << SketchTarget{capital(rules.nameOf(edge)), {edge}, target.around, {}, moves, true, false};
    return parts;
}

QString sayFreedom(const SketchRules &rules, const QList<SketchItem> &items) {
    const auto targets = targetsOf(rules, items);
    if (targets.size() != 1)
        return {};
    const auto &target = targets[0];
    const auto isState = [&](ShapeState state) {
        return std::any_of(target.entities.begin(), target.entities.end(), [&](const QString &entity) { return rules.stateOf(entity) == state; });
    };
    if (isState(ShapeState::Conflict) || isState(ShapeState::Projected) || isState(ShapeState::Lost) || isState(ShapeState::Reference))
        return {};
    if (!target.isFree)
        return TargetWords::tr("%1 is fully defined").arg(target.name);
    auto missing = target.missing;
    if (!target.moves.isEmpty()) // which says as much
        missing.removeIf([](const QString &word) { return word.contains(QLatin1String("position")); });
    const auto unset = missing.join(QStringLiteral(", "));
    if (target.moves.isEmpty())
        return unset.isEmpty() ? TargetWords::tr("%1 can still change its size").arg(target.name) : TargetWords::tr("%1 stays in place · Not set yet: %2").arg(target.name, unset);
    const auto can = TargetWords::tr("%1 can still %2").arg(target.name, sayMoves(target.moves));
    return unset.isEmpty() ? can : TargetWords::tr("%1 · Not set yet: %2").arg(can, unset);
}

SelectionPlace placeOfSelection(const SketchRules &rules, const QList<SketchItem> &items) {
    const auto &shapes = rules.shapes();
    QList<bool> all, named;
    for (const auto &shape : shapes) {
        all << shape.placed;
        if (std::any_of(items.begin(), items.end(), [&](const SketchItem &item) { return shape.entities.contains(item.entity); }))
            named << shape.placed;
    }
    const auto &asked = named.isEmpty() ? all : named;
    return asked.isEmpty() ? SelectionPlace::none : asked.contains(false) ? SelectionPlace::loose : SelectionPlace::placed;
}
