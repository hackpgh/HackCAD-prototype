/**
 * @file
 * What the window knows about a machining job: the answer of the view `jobs`, and where its blank lies (R-CAM-001 to R-CAM-003).
 */
#pragma once

#include "hold_shapes.h"
#include "vec.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

/** Where a blank lies in the model, and the zero and the axes of the machine there. */
struct BlankPlace {
    render::Vec3 low, high; ///< The corners of the blank.
    render::Vec3 origin, x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    bool operator==(const BlankPlace &) const = default;

    /** From the fields `box` and `frame` of the core; nothing when one is missing. */
    static std::optional<BlankPlace> from(const QJsonObject &box, const QJsonObject &frame);
};

/** How far an operation is, which is its mark in the list (SCR-CAM-01 E4). */
enum class OperationState { NeedsBit, NoToolpath, Calculating, Ready, Problem, Off };

/** A point as the core writes it. */
render::Vec3 vectorOf(const QJsonValue &read);
/** Whether HackCAD can work out where the bit goes in an operation of this type. */
bool hasToolpath(const QString &type);
struct CamOperation;
struct CamSetup;
struct CamJob;
/** An operation of a job; null when it is not there. */
const CamOperation *operationOf(const CamJob &job, const QString &id);
/** A setup of a job; null when it is not there. */
const CamSetup *setupOf(const CamJob &job, const QString &id);
/** How deep an operation goes, in how many layers and how long it takes, in a sentence; only while its toolpath is there. */
QString pathLine(const CamOperation &operation);

struct CamOperation {
    QString id, name, type, problem;
    QString tool, toolName;    ///< The ID of its bit and its name; empty while none is chosen.
    int toolNumber = 0;        ///< The T-number in the job; 0 without a bit.
    QJsonObject need, settings; ///< As the commands take them.
    QJsonArray geometry;       ///< The faces and edges that it cuts.
    OperationState state = OperationState::NeedsBit;
    // What its toolpath says once it is there (CamPaths).
    QStringList warnings;
    QString time, depth, cannotReach;
    int layers = 0;
    double tightestCorner = 0, narrowestPlace = 0; ///< How wide a bit may be to get into all of them, in mm; 0 when it does.
};

/** Whether what holds a setup holds enough of the blank (R-CAM-022). */
struct CamGrip {
    bool isEnough = false, isConfirmed = false;
    QString text, key; ///< What it is in words, and what the workholding keeps once a member has checked it.
    QStringList reasons;
    QList<SimulatedBox> holds; ///< The clamps, or the jaws of the vise.

    /** From the field `grip` of the core; nothing when it is missing. */
    static std::optional<CamGrip> from(const QJsonObject &read);
};

struct CamSetup {
    QString id, name;
    bool isBottom = false;
    QString flip; ///< `none`, `x` or `y`.
    QJsonObject turn = {}; ///< How the blank is turned before it, and its pins, as the core's view `setup_turn` has it.
    QList<CamOperation> operations;
    std::optional<BlankPlace> place; ///< Nothing while the blank cannot be placed.
    QStringList notes;     ///< What has to be known before this setup, such as what has to be cut first (R-CAM-040 C7).
    QStringList otherSide; ///< What can only be cut with the blank turned over (R-CAM-009 C4).
    QString heightZero = {}; ///< Where and when Z is set while the isolation follows measured heights; empty without a height map (R-CAM-037).
    int missing = 0;       ///< How many shapes of the model this side reaches that no operation cuts.
    QJsonObject workholding = {};         ///< What holds the blank, as the commands take it.
    std::optional<CamGrip> grip = {}; ///< Nothing while the blank does not hold the body.
};

/** A bit of a job with its T-number (R-CAM-008 C7). */
struct CamTool {
    int number = 0;
    QString id, name, kind, drawer;
};

/** How a job stands to the board of the project that it mills (R-ELEC-016 C8, R-CAM-038 C6). */
struct JobBoard {
    enum class State { None, Current, OutOfDate, Gone }; ///< None: the job mills something else.
    State state = State::None;
    QString text;                          ///< What is wrong, as the core says it.
    QString layout;                        ///< The ID of the board; empty when it was deleted.
    QStringList changes;                   ///< What the last Update job changed by itself.
    QList<QPair<QString, QString>> others; ///< The boards to choose from when it was, as ID and name.

    static JobBoard from(const QJsonObject &read);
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
    QString key;           ///< Of what a simulation looks at; it is different after anything of it changed (R-CAM-020 C11).
    QString postKey;       ///< Of what a posted file would hold now; it is different after anything of it changed.
    bool isPostOld = false; ///< The files that were posted no longer match the job.
    JobBoard board;
    QString noSimulation, noPost; ///< Why it cannot be simulated or posted; empty when nothing of the job is in the way.

    static CamJob from(const QJsonObject &read);
};
