/**
 * @file
 * What of a sketch is selected as the member sees it: whole shapes, or single edges; and how to say what can still change of it.
 */
#pragma once

#include "sketch_rules.h"

#include <QList>
#include <QString>
#include <QStringList>

/** A shape that is selected, or a part of one. */
struct SketchTarget {
    QString name;         ///< As a sentence begins with it, such as "Top edge".
    QStringList entities; ///< What the arrows stand beside.
    QStringList around;   ///< All of the shape that it belongs to.
    QStringList missing;  ///< What of it is not set yet; empty for a part of a shape.
    QList<SketchDirection> moves; ///< Without sizes, which have no direction.
    bool isFree = false;
    bool isWhole = false;
};

/**
 * What the items select, in their order: a shape when all its edges are selected, or else each of them (R-SKT-020 C1 and C2).
 * Points of shapes select nothing here.
 */
QList<SketchTarget> targetsOf(const SketchRules &rules, const QList<SketchItem> &items);

/** The target itself, or the edges that can move when it is a whole that can't (R-SKT-020 C2). */
QList<SketchTarget> movingPartsOf(const SketchRules &rules, const SketchTarget &target);

/** Says in words how the one thing that is selected can still change; empty when that is none, or more than one, or in conflict. */
QString sayFreedom(const SketchRules &rules, const QList<SketchItem> &items);

/** Whether Lock position has something to do. */
enum class SelectionPlace {
    none,  ///< Nothing is drawn.
    loose, ///< Something can move.
    placed ///< All of it is in place.
};
/** Of the shapes that the items belong to, or of all shapes when they belong to none. */
SelectionPlace placeOfSelection(const SketchRules &rules, const QList<SketchItem> &items);
