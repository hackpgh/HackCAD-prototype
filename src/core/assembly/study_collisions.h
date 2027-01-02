/**
 * @file
 * Looks for parts that hit each other while a motion study moves them, and for those that come close (R-MOT-009). It asks meetings.h
 * what two parts have in common, as the check for interference does, and says "not checked" of everything that it did not look at.
 */
#pragma once

#include "core/assembly/interference.h"
#include "core/assembly/motion_study.h"
#include "core/assembly/study_run.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace assembly {

/** A time of a study as people read it. */
struct Happening {
    double time = 0; ///< In seconds.
    struct Value {
        JointWay way;
        std::string name;
        double value = 0;
        std::string words; ///< Such as `123.4 mm`.
    };
    std::vector<Value> values; ///< Of the joints that the study moves then (C3).
    std::vector<std::pair<std::string, At>> stand; ///< The instances that moved, by their ID, each in its sub-assembly.
};

/** Two parts that hit each other. */
struct Collision {
    Overlap shared;
    Happening when;            ///< The first time.
    std::vector<double> again; ///< When they hit each other after they had come apart; only in the complete list.
    std::string words;
};

/** Two parts that no joint connects and that come close (C6). */
struct Clearance {
    Pair pair;
    double distance = 0; ///< 0 when they touch.
    bool at_end = false; ///< At an end of the travel of a joint; else on the way.
    Happening when;
    std::string words; ///< Such as `Camera is 12 mm from Idler end plate at 500 mm`.
};

/** What can be said of the whole movement. */
enum class Verdict {
    clear,    ///< All was looked at, from the start to the end, and nothing hits anything.
    partly,   ///< Nothing was hit in what was looked at, but something was not looked at.
    collides,
    unchecked ///< It was stopped, or there is nothing that it could look at.
};

struct Collisions {
    Verdict verdict = Verdict::unchecked;
    std::string headline = "Not checked";
    std::vector<Collision> contacts; ///< In the order of time. Without `complete` only what is hit first.
    std::vector<Overlap> already;    ///< What shares volume before anything moves; these pairs are not followed.
    std::vector<Clearance> clearances; ///< The closest first.
    std::vector<Unchecked> unchecked;
    std::vector<std::string> notes;
    std::size_t bodies = 0, pairs = 0; ///< That were looked at; the pairs are those that move against each other and come near.
    double until = 0;                  ///< The time up to which it looked.
};

/**
 * Always gives an answer: of a check that was stopped it says "Not checked".
 * @param complete goes on after the first contact and lists all (C7)
 */
Collisions study_collisions(const core::Model &model, const MotionStudy &study, const StudyRun &run, bool complete, const std::function<bool()> &stop);

} // namespace assembly
