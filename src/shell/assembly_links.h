/**
 * @file
 * The view `links` of the core as the window reads it: the links between joints and the motors of the assembly (R-MOT-001, R-MOT-002).
 */
#pragma once

#include "assembly_mates.h"

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

/** How joints move each other, and which of them a motor drives. */
struct LinkList {
    /** What the ratio of a link is worked out from. */
    struct Size {
        QString name; ///< `teeth`, `driven_teeth`, `pitch`, `lead` or `module`.
        double value = 0;
        bool isStated = false; ///< A part says it.
        bool isTyped = false;  ///< A member typed it, so it does not follow the part.
    };
    /** The two gears of a link that HackCAD made as a pair (R-MOT-003, R-MOT-004). */
    struct Gears {
        QString pinionJoint, gearJoint;  ///< The joints that they turn on.
        QStringList steps;               ///< The steps that made their teeth: of the pinion, of the large gear.
        QStringList motors;              ///< The joints of those that a motor of the assembly stands on.
        QString meshKey;                 ///< Another one when a check of the teeth is out of date (R-MOT-004 C6).
        bool isFixed = false;            ///< They stand on two shafts, whose distance does not change.
    };
    /** The belt of a link that HackCAD laid round pulleys (R-MOT-006). */
    struct Belt {
        QStringList wheels; ///< The instances of its pulleys, that of the motor first.
        QString clamp;      ///< The instance that it pulls; empty when it turns a pulley.
        bool isClosed = false;
        std::optional<double> slot = {}; ///< How far the idler can be moved, when somebody said it.
        QString length;     ///< As people read them: the loop, and what to buy for it.
        QString buy;
        QStringList remarks;
    };
    /** Gears, a belt, a lead screw or a rack between joints. */
    struct Link {
        QString id, kind, name;
        QString parent; ///< The sub-assembly that it is in, as in MateList::Mate.
        QStringList drivers;
        QString driven;
        QList<Size> sizes;
        QString ratio, firmware; ///< As people read them.
        bool isReverse = false, isWhole = true;
        int steps = 200, microsteps = 16;
        QString problem; ///< Why it moves nothing.
        std::optional<Gears> gears = {}; ///< None for gears that a member linked by hand.
        std::optional<Belt> belt = {};   ///< None for a belt between two joints that a member linked by hand.
    };
    /** A motor on a joint. */
    struct Motor {
        QString id, mate;
        double speed = 0; ///< Turns per minute, or mm per second.
        bool turns = true, isStated = false, isTyped = false;
    };

    QList<Link> links;
    QList<Motor> motors;

    /** Reads the answer of the core. */
    static LinkList read(const QByteArray &answer);
    /** Reads one link. */
    static Link read(const QJsonObject &one);

    /** A link by its ID; null when it is gone. */
    const Link *link(const QString &id) const;
    /** The ID of the link that is here and was not among those of `before`, the last such one; empty when there is none. */
    QString addedSince(const QList<Link> &before) const;
    /** The pair whose gear turns on a joint; null for none. */
    const Link *gearsOn(const QString &mate) const;
    /** The pair that a step made a gear of; null for none. */
    const Link *gearsOf(const QString &step) const;
    /** The motor on a joint; null for none. */
    const Motor *motorOn(const QString &mate) const;
    /** What a kind is called, such as "Belt drive" for `belt`. */
    static QString nameOf(const QString &kind);
    /** Whether a joint can drive a link of a kind, or be driven by one, by its type. */
    static bool canDrive(const QString &kind, const QString &type);
    static bool canBeDriven(const QString &kind, const QString &type);
    /** The movement of a joint that a motor drives; null when none can. */
    static const MateList::Freedom *drivenWay(const MateList::Mate &mate);
};
