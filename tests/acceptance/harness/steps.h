/**
 * @file
 * Tutorials as lists of scripted steps, and how one step runs on its own (R-APP-906 C1, C4; R-APP-907 C1-C5).
 */
#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>

#include <functional>

class Driver;
class Project;
class StartWindow;

/** One step of a tutorial: what a member does, and what the core must say afterwards. */
struct Step {
    QString title;
    std::function<bool(Driver &)> script;
};

/** A tutorial whose first steps are scripted. */
struct Tutorial {
    QString id; ///< Such as "S7".
    QList<Step> steps;
};

/** Where a step leaves what it made, and what it compares with. */
struct StepOptions {
    QString output;    ///< Pictures, reports and saved projects, one set per step.
    QString baselines; ///< The folder with one folder per operating system.
    int limit = 30000; ///< How long a wait lasts, in milliseconds.
    /** Changes the window before the step, for the harness's own tests. */
    std::function<void(StartWindow &, Project &)> beforeStep{};
    /** Changes the window after the step and before its picture, for the harness's own tests. */
    std::function<void(StartWindow &)> beforePicture{};
};

/** What a step did. */
struct StepResult {
    bool passed = false;
    QString name;    ///< Such as "S7.01".
    QString failure; ///< Why it did not pass; empty when it did.
    QString start;   ///< "start screen", "saved" or "replayed": where it began.
    QString picture; ///< "same", "differs", "not accepted" or "not comparable".
    QJsonObject report; ///< As written to <name>.json beside the picture.
};

/** The name of a step, such as "S7.01". */
QString stepName(const Tutorial &tutorial, int number);

/**
 * Runs step `number` (from 1) in a new window, from the saved result of the step before it or by replaying the earlier ones
 * when there is none; then saves its picture, compares it with the baseline and saves its result.
 */
StepResult runStep(const Tutorial &tutorial, int number, const StepOptions &options);
