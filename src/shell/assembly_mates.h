/**
 * @file
 * The view `mates` of the core as the window reads it: the joints between placed parts (R-ASM-004, R-ASM-005).
 *
 * Members read "joint"; the code says "mate", because a joint in the code is one between boards (src/shell/joint_mode.h).
 */
#pragma once

#include "placement.h"

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

class Project;

/** The joints of the assembly and how freely its parts move. */
struct MateList {
    /** One end of what a joint leaves free. */
    struct Limit {
        double value = 0; ///< In millimetres or degrees.
        QString formula;  ///< Empty for a plain number.
    };
    /** One way in which a joint lets its part move. */
    struct Freedom {
        QString name;       ///< `turn`, `travel`, `x`, `y`, `tilt_x` or `tilt_y`.
        bool turns = false; ///< It is an angle.
        double value = 0;
        std::optional<Limit> lowest, highest;
    };
    /** One of the two parts of a joint. */
    struct End {
        QString instance; ///< Its ID.
        QJsonObject pick; ///< As a command takes it: the place, and the face, edge or corner.
        bool isLost = false;
    };
    /** A joint. */
    struct Mate {
        QString id, type;
        QString parent; ///< The sub-assembly that it is in; empty for the assembly of the project.
        End still, moving;
        render::Placement axis; ///< In its parent; its third direction is the one along which or around which the part moves.
        QList<Freedom> freedoms;
        bool automatic = false; ///< HackCAD made it because the parts touch (R-ASM-006 C6).
        bool notNeeded = false; ///< Others hold the part already (R-ASM-004 C6).
        QString problem;
        QStringList conflicts;
    };

    QList<Mate> mates;
    QHash<QString, int> free; ///< In how many ways an instance can still move, by ID; none for the one that stays still.

    /** Reads the answer of the core. */
    static MateList read(const QByteArray &answer);
    /** Reads one joint. */
    static Mate read(const QJsonObject &one);

    /** A joint by its ID; null when it is gone. */
    const Mate *mate(const QString &id) const;
    /** The joints of an instance, by its ID. */
    QList<const Mate *> of(const QString &instance) const;
    /** An instance and all that is fixed to it, directly or through others; not through the joint `except`. */
    QStringList fixedTo(const QString &instance, const QString &except = {}) const;
    /** Whether a sub-assembly, or the assembly of the project for an empty ID, has joints. */
    bool isIn(const QString &parent) const;
    /** How far a joint lets its part move, such as "0 mm to 300 mm" or "No limit"; empty when it holds it still. */
    static QString rangeOf(const Mate &mate, const Project &project);
    /** A value of a freedom as a member reads it. */
    static QString shown(const Freedom &freedom, double value, const Project &project);
    /** What a way to move is called, such as "Travel". */
    static QString wayName(const QString &freedom);
};
