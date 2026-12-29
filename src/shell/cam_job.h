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
    QString id, name, type, problem;
    QString tool, toolName;    ///< The ID of its bit and its name; empty while none is chosen.
    int toolNumber = 0;        ///< The T-number in the job; 0 without a bit.
    QJsonObject need, settings; ///< As the commands take them.
    OperationState state = OperationState::NeedsBit;
};

struct CamSetup {
    QString id, name;
    bool isBottom = false;
    QString flip; ///< `none`, `x` or `y`.
    QList<CamOperation> operations;
    std::optional<BlankPlace> place; ///< Nothing while the blank cannot be placed.
};

/** A bit of a job with its T-number (R-CAM-008 C7). */
struct CamTool {
    int number = 0;
    QString id, name, kind, drawer;
};

struct CamJob {
    QString id, name, body, bodyName, line, size, problem;
    QString machine, machineName;
    bool isFound = false, isTooLarge = false;
    QJsonObject blank, zero;
    QList<CamSetup> setups;
    QJsonObject material;  ///< Its `id` as chosen, empty for that of the stock.
    QList<CamTool> tools;  ///< In the order of their numbers.
    QString gap;           ///< What is wrong with the numbers of the tools; empty when they run from T1 on.
    QString postKey;       ///< Of what a posted file would hold now; it is different after anything of it changed.
    bool isPostOld = false; ///< The files that were posted no longer match the job.
    QString noSimulation, noPost; ///< Why it cannot be simulated or posted; empty when nothing of the job is in the way.

    static CamJob from(const QJsonObject &read);
};
