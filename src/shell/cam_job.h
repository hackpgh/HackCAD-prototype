/**
 * @file
 * What the window knows about a machining job: the answer of the view `jobs`, and where its blank lies (R-CAM-001 to R-CAM-003).
 */
#pragma once

#include "vec.h"

#include <QJsonObject>
#include <QList>
#include <QString>

#include <optional>

/** Where a blank lies in the model, and the zero and the axes of the machine there. */
struct BlankPlace {
    render::Vec3 low, high; ///< The corners of the blank.
    render::Vec3 origin, x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    bool operator==(const BlankPlace &) const = default;

    /** From the fields `box` and `frame` of the core; nothing when one is missing. */
    static std::optional<BlankPlace> from(const QJsonObject &box, const QJsonObject &frame);
};

/** What an operation still lacks, which is its mark in the list (SCR-CAM-01 E4). */
enum class OperationState { NeedsBit, NoToolpath, Problem, Off };

struct CamOperation {
    QString id, name, type, tool, problem;
    OperationState state = OperationState::NeedsBit;
};

struct CamSetup {
    QString id, name;
    bool isBottom = false;
    QString flip; ///< `none`, `x` or `y`.
    QList<CamOperation> operations;
    std::optional<BlankPlace> place; ///< Nothing while the blank cannot be placed.
};

struct CamJob {
    QString id, name, body, bodyName, line, size, problem;
    QString machine, machineName;
    bool isFound = false, isTooLarge = false;
    QJsonObject blank, zero;
    QList<CamSetup> setups;
    QString noSimulation, noPost; ///< Why it cannot be simulated or posted; empty when nothing of the job is in the way.

    static CamJob from(const QJsonObject &read);
};
