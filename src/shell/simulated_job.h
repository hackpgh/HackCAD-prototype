/**
 * @file
 * What the simulation of a machining job found, as the core reports it (R-CAM-020, R-CAM-021).
 */
#pragma once

#include "hold_shapes.h"
#include "vec.h"

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

/** A round piece of a tool, up to where the next one begins. */
struct SimulatedPiece {
    double from = 0, radius = 0; ///< In mm; the height is above the tip.
    bool cuts = false, isHolder = false;
};

/** An operation on the time line of a simulation. */
struct SimulatedOperation {
    QString id, name, setup;
    int number = 0; ///< Counted through all setups, from 1.
    double begin = 0, end = 0; ///< In seconds from the start of the job; changing the bit before it is a part of it.
    QString time;
    QList<SimulatedPiece> bit;
};

/** A setup on the time line. */
struct SimulatedSetup {
    QString id, name;
    double begin = 0, end = 0;
    QString time;
    render::Vec3 up; ///< Where the spindle is, in the model.
    QList<SimulatedBox> holds; ///< The clamps, or the jaws of the vise.
    QList<SimulatedOperation> operations;
};

/** A problem that the simulation found (R-CAM-020 C8). */
struct SimulatedFinding {
    QString kind, setup, operation; ///< The kind in the word of the core; the IDs.
    double moment = 0;              ///< In seconds from the start of the job.
    render::Vec3 at;                ///< Where it is worst.
    SimulatedBox around;
    QString text;                   ///< "1.0 mm too deep".
};

/** A size of a part as it comes out of the simulation (SCR-CAM-03 E6). */
struct FinishedSize {
    QString name, reached, asked;
    bool isOff = false;
};

/** The report of a simulation. */
struct SimulatedJob {
    bool isComplete = false; ///< False when it was stopped, failed or ran out of memory (R-CAM-020 C12).
    QString reason;          ///< Why it is not complete.
    QString key;             ///< Of the job as it was simulated, as the view `jobs` has it.
    double length = 0;       ///< In seconds.
    QString time;
    QList<SimulatedSetup> setups;
    QList<SimulatedFinding> findings; ///< By time.
    QStringList notes, unknown;       ///< Good to know, and what the simulation does not know.
    QList<FinishedSize> sizes;

    static SimulatedJob from(const QByteArray &report);
    /** The operation that runs at a moment; null without one. */
    const SimulatedOperation *at(double seconds) const;
    /** An operation by its ID; null when it is not there. */
    const SimulatedOperation *operation(const QString &id) const;
    /** "2 Pocket · Setup A". */
    QString placeOf(const SimulatedFinding &finding) const;
};

/** What a kind of finding is called: "Gouge". */
QString troubleName(const QString &kind);

/** A moment as it is shown, such as `1:08:45` or `8:45`. */
QString clockText(double seconds);

/** A moment of the playback. */
struct SimulatedMoment {
    double seconds = 0, begin = 0, end = 0; ///< The moment, and when its move begins and ends.
    double next = 0;                        ///< When the move after it ends; the same as `end` at the last one.
    QString setup, operation;
    render::Vec3 tip;
    bool isChanging = false;     ///< The bit is being changed.
    QList<quint32> tiles;        ///< What of the blank looks different since the last moment.

    static SimulatedMoment from(const QByteArray &read);
};
