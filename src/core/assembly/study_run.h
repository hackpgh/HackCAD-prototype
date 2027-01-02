/**
 * @file
 * Runs a motion study (R-MOT-008, R-MOT-010): moves the joints as it asks and keeps where all parts stand at each moment, and where a
 * movement ended early. It works on a copy, so the project stays as it is, and it stops when it is told to. study_collisions.h looks
 * for parts that hit each other on the way.
 */
#pragma once

#include "core/assembly/motion_study.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace assembly {

/** What a free movement did in a study. */
struct Track {
    JointWay way;
    std::string name;           ///< What people read, such as `Rocker on Ground`.
    bool turns = false;         ///< In degrees, else in mm.
    bool driven = false;        ///< The study itself moves it.
    std::vector<double> values; ///< At each moment.
    double lowest = 0, highest = 0;
    std::string range;          ///< Such as `swings 43°` or `moves 500 mm`.
};

/** A movement that ended before its value (R-MOT-008 C8). */
struct Halt {
    std::size_t moment = 0; ///< The last one that the parts can reach.
    JointWay way;
    double value = 0;
    std::string words; ///< A sentence with the joint, the value and what stops it.
};

/** An end of the travel of a joint. */
struct Reach {
    std::size_t moment = 0;
    JointWay way;
};

/** One movement from where the parts stand in the project. Between two of them the parts are set back, which is no movement. */
struct Leg {
    std::string name; ///< The joint, or that all move together.
    std::size_t first = 0, last = 0; ///< Its moments.
    std::vector<Reach> ends;
};

struct StudyRun {
    std::string problem;       ///< Why nothing could be moved, as a sentence; the rest is then empty.
    std::vector<double> times; ///< In seconds, rising.
    std::vector<std::string> moved; ///< The IDs of the instances that stand elsewhere at some moment.
    std::vector<std::vector<kernel::Motion>> places; ///< At each moment, of each of those, in its sub-assembly.
    std::vector<Track> tracks; ///< Of every free movement of every joint.
    std::vector<std::size_t> plots; ///< The tracks that are shown as curves.
    std::vector<Leg> legs;
    std::vector<Halt> halts;
    std::vector<std::string> notes; ///< What was left out, and why; sentences.
};

/** Nothing when it was stopped. A study that presses buttons moves no joint; button_press.h has that one. */
std::optional<StudyRun> run_study(const core::Model &model, const MotionStudy &study, const std::function<bool()> &stop);

/** Differs when anything is another one that the result of a study depends on (R-MOT-008 C5): a part, a joint, a motor, or what it asks. */
std::string study_key(const core::Model &model, const MotionStudy &study);

/** What people read of a range: `swings 43°`, `turns 360°` or `moves 500 mm`. */
std::string range_words(const core::Model &model, bool turns, double lowest, double highest);

} // namespace assembly
