/**
 * @file
 * What came of a motion study, as the window reads it from the core: the movement with its curves, what hit what, and which switches
 * are reached (R-MOT-008, R-MOT-009, R-MOT-010).
 */
#pragma once

#include "fit_places.h"
#include "placement.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

/** A free movement of a joint. */
struct MotionWay {
    QString mate, freedom;

    static MotionWay of(const QJsonValue &one);
    QJsonObject json() const;
    bool operator==(const MotionWay &) const = default;
};

/** How a value of a joint is shown. */
struct MotionUnit {
    QString text;   ///< "°", " mm" or " in".
    double per = 1; ///< So many millimetres or degrees are one of it.

    static MotionUnit of(const QJsonValue &one);
    /** Such as `-21.3°`. */
    QString shown(double value) const;
};

/** The movement of a study. */
struct MotionRun {
    /** What one joint did. */
    struct Track {
        MotionWay way;
        QString name, range; ///< Such as `Rocker on Ground` and `swings 43°`.
        double lowest = 0, highest = 0;
        QString lowestWords, highestWords;
        MotionUnit unit;
        QList<double> values; ///< One for each time.

        /** The value at a place between two times. */
        double at(double place) const;
    };
    /** Where the movement ended early. */
    struct Halt {
        double time = 0;
        QString words; ///< Such as `The crank stops at 118°`.
    };

    QString problem; ///< Why nothing could be moved; empty when something was.
    QString key;     ///< What it was made from.
    QList<double> times;
    QStringList moved; ///< The instances that move, by ID.
    QJsonArray frames; ///< For each time the places of all of them in a row, twelve numbers each.
    QList<Track> tracks;
    QList<int> plots; ///< The tracks that are shown when nobody chose any.
    QList<Halt> halts;
    QStringList notes;
    QHash<QString, std::pair<QString, QString>> parameters; ///< The name and the value of each parameter, by its ID.

    static MotionRun read(const QJsonObject &answer);

    bool hasMoved() const { return times.size() > 1; }
    /** How long it takes, in seconds. */
    double length() const { return times.isEmpty() ? 0 : times.last(); }
    /** Where a time is among the times: 2.5 is half way between the third and the fourth. */
    double placeOf(double seconds) const;
    /** Where everything that moves stands at a place. */
    QHash<QString, render::Placement> standAt(double place) const;
    const Track *track(const MotionWay &way) const;
};

/** What hit what in a study. */
struct MotionCollisions {
    /** Two parts at a time: a contact, or a place where they come close. */
    struct Found {
        FitPlace place; ///< Of a contact what is shared; of a clearance only its two parts.
        QString words;
        double time = 0;
        QHash<QString, render::Placement> stand; ///< Where the parts stood.
        QList<double> again;
    };

    QString verdict; ///< `clear`, `partly`, `collides` or `unchecked`.
    QString headline, key;
    QList<Found> contacts, clearances;
    QList<FitPlace> already; ///< What overlaps before anything moves.
    QStringList unchecked, notes;

    static MotionCollisions read(const QJsonObject &answer);
};

/** Which switches the button caps reach. */
struct ButtonPresses {
    struct Switch {
        QString id, end, words; ///< The end is `reaches`, `short`, `binds`, `held` or `unchecked`.
    };

    QString headline, key;
    bool good = false;
    QList<Switch> switches;
    QStringList unchecked;

    static ButtonPresses read(const QJsonObject &answer);
};

/** Such as `0.42 s`. */
QString secondsText(double seconds);
