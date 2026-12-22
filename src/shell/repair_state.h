/**
 * @file
 * What a step that needs somebody has lost, and what could take its place.
 */
#pragma once

#include "rebuild_state.h"
#include "vec.h"

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <cstdint>
#include <optional>

class Project;

/** A part of the model that is like the one that is gone. */
struct RepairCandidate {
    QString what;              ///< Such as "Edge between Top face and Side 4".
    double likeness = 0;       ///< From 0 to 1.
    QString body;
    std::uint32_t number = 0;  ///< Of the face or edge in the mesh of the body.
    render::Vec3 place;
    QJsonObject target;        ///< What the command takes that puts it in the place of the other.
};

/** A face or an edge that a step used and that cannot be found any more. */
struct MissingPart {
    bool isFace = false;
    QString entity;       ///< The shape that follows the edge; empty for a face.
    QString what, maker;  ///< Such as "Edge between Top face and Side 3", and "Extrude 1".
    bool isLikely = false; ///< One is so much like it that it takes only a yes.
    QString reason;       ///< Why it cannot be found; may be empty.
    std::optional<render::Vec3> place; ///< Where it was.
    QList<RepairCandidate> candidates; ///< The best first.
};

/** A step with all that it misses. */
struct RepairState {
    StepToFix step;
    QList<MissingPart> missing; ///< Empty when the step is wrong for another reason.
};

/** Asks the core what a step misses. */
RepairState readRepair(const Project &project, const StepToFix &step);

/** What the error coach says of a failed step (R-APP-017, SCR-HELP-03), from the view `coach`, which is read beside the window. */
struct Coach {
    QString step;               ///< Its ID.
    QString why, other;         ///< Why it failed in plain words with the measured sizes, and what else helps.
    QString details;            ///< The technical text, under Details (E6).
    int later = 0;              ///< How many steps after it are not built (S3).
    QString fix;                ///< The first fix, such as "Try 2.5 mm" (E3); empty when no size was found that builds (S1).
    QString command;            ///< Which applies it, such as `edit_fillet`.
    QJsonObject arguments;      ///< Of the command.
    bool operator==(const Coach &) const = default;
};

/** Reads the view `coach`; nothing when it says nothing about a failure. */
std::optional<Coach> readCoach(const QByteArray &view);
