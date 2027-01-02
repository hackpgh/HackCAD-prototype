/**
 * @file
 * The moves of a whole job one after the other, with the ways between its operations, and when the machine is where (R-CAM-021).
 */
#pragma once

#include "core/cam/simulation.h"
#include "core/cam/stock_field.h"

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

/** How far over the blank and everything that holds it the bit goes sideways, in mm; assumed (R-CAM-024 C4). */
inline constexpr double SAFE_ABOVE = 10;
/** Down to so far over the blank the bit goes as fast as the machine can, and from there at the plunge feed, in mm; assumed (R-CAM-024 C8). */
inline constexpr double OVER_BLANK = 2;

/** The top of the blank as it came, in the coordinates of a setup. */
double blank_top(const Program &program, std::size_t setup);
/** Its underside. */
double blank_bottom(const Program &program, std::size_t setup);
/** The height in which the bit goes sideways in a setup, in its coordinates. */
double safe_height(const Program &program, std::size_t setup);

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
    /** How high the measured surface is over the top of the blank where it begins and ends; 0 for an operation that is cut flat (R-CAM-037). */
    double raised_from = 0, raised_to = 0;
};

/**
 * All moves of a job with their times: the simulation and the files for the machine both take them from here, so that nothing runs that
 * nobody simulated. Every operation ends in the safe height.
 */
std::vector<Step> steps_of(const Program &program);

/**
 * Those of a step in a blank that is drawn flat: seen from the surface that somebody measured (R-CAM-037 V1). The stock of a simulation
 * is always flat, so that a cut is as deep in it as it is in the real copper.
 */
std::vector<Stroke> strokes_in_stock(const Lying &lying, const Step &step, double part = 1);

/**
 * Sets when each step begins and ends: every move gets faster and slower as the machine can, corners are taken as fast as Grbl takes them,
 * and before an operation with another bit it stands still for BIT_CHANGE and SPINDLE_START.
 */
void time(std::vector<Step> &steps, const Program &program);

} // namespace core::cam
