/**
 * @file
 * The rules that position whole parts, and how firmly each part is placed, as the core reads them out (R-ASM-011, R-ASM-012).
 */
#pragma once

#include "vec.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

class QByteArray;

/** The rules that position the parts of the assembly, and which ways each part is still free to go. */
struct PlacementList {
    /** What a rule is about. */
    struct End {
        QString instance; ///< Its ID in the sub-assembly of the rule.
        QJsonObject pick; ///< As a command takes it: the place, and the face, edge or opening.
        QString words;    ///< Such as "the left side of Case".
        bool isLost = false; ///< It has to be picked again.
    };
    /** One rule. */
    struct Placing {
        QString id, kind; ///< `centre`, `concentric`, `distance`, `align`, `spacing`, `symmetric`, `angle` or `lock`.
        QString name, words; ///< "Distance: D-pad" and "D-pad is 22 mm from the left side of Case".
        QString parent; ///< The sub-assembly that it is in; empty for the assembly of the project.
        QString along;
        std::optional<double> value; ///< In millimetres or degrees.
        QString formula; ///< Empty for a plain number.
        bool isOff = false;
        QString problem;
        QStringList conflicts;
        QList<End> ends;
    };
    /** A way in which a part is free to go. */
    struct Way {
        bool turns = false;
        render::Vec3 way, through; ///< Along or round which, and a point on the axis of a turn, in the axes of the sub-assembly.
    };
    /** How firmly a part is placed. */
    enum class Firmness { Placed, Partly, Free };
    /** That of one part. */
    struct State {
        QString instance;
        Firmness firmness = Firmness::Free;
        QList<Way> ways;
        QString words; ///< Such as "Partly placed: can slide left and right".
    };

    QList<Placing> placings;
    QList<State> states; ///< Of the parts of the sub-assembly that is open.
    int placed = 0, partly = 0, free = 0;

    /** Reads the answer of the core. */
    static PlacementList read(const QByteArray &answer);

    /** A rule by its ID; null when it is gone. */
    const Placing *placing(const QString &id) const;
    /** The rules about an instance, by its ID. */
    QList<const Placing *> of(const QString &instance) const;
    /** How firmly an instance is placed, by its ID; null for one that is not in the open sub-assembly. */
    const State *state(const QString &instance) const;
    /** Whether a sub-assembly, or the assembly of the project for an empty ID, has such rules. */
    bool isIn(const QString &parent) const;
};
