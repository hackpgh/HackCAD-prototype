/**
 * @file
 * The moves of a whole job one after the other, with the ways between its operations, and when the machine is where (R-CAM-021).
 */
#pragma once

#include "core/cam/simulation.h"

#include <cstddef>
#include <vector>

namespace core::cam {

/** Fitting another bit, in seconds (R-CAM-021 C3). */
inline constexpr double BIT_CHANGE = 30;
/** Until a spindle turns at its speed, in seconds: an assumption, for no profile says it. */
inline constexpr double SPINDLE_START = 3;
/** What a machine counts as that does not say how fast it gets faster, in mm/s²: what is published for a Shapeoko 3. */
inline constexpr double USUAL_ACCELERATION = 400;
/** How far a controller may cut a corner, in mm: the usual setting of Grbl for `$11` on a Shapeoko 3. */
inline constexpr double JUNCTION = 0.02;

/** A move of the machine on its way through a job. */
struct Step {
    std::size_t setup = 0, operation = 0; ///< Their places in the program.
    int number = 0;                       ///< Within the setup, from 1.
    bool linking = false;                 ///< On the way to its operation, which no path of it holds.
    cutting::Point from = {};
    double from_z = 0;
    Move move = {};
    double speed = 0;              ///< The highest, in mm/s.
    double begin = 0, end = 0;     ///< When, in seconds from the start of the job.
};

/** All moves of a job with their times. */
std::vector<Step> steps_of(const Program &program);

/**
 * Sets when each step begins and ends: every move gets faster and slower as the machine can, corners are taken as fast as Grbl takes them,
 * and before an operation with another bit it stands still for BIT_CHANGE and SPINDLE_START.
 */
void time(std::vector<Step> &steps, const Program &program);

} // namespace core::cam
