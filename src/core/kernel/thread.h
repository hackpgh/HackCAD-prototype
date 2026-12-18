/**
 * @file
 * Modelled screw threads: the real 60° helix (R-FEAT-017 C3, C4). Part of the kernel adapter; no Open CASCADE here.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <vector>

namespace kernel {

/** A thread as it is cut: where it lies, its sizes, and which way it turns. */
struct Thread {
    Vec3 origin;                ///< On the axis, where the thread starts.
    Vec3 axis{0, 0, 1};         ///< Along the thread, from its start into the material.
    double major = 0;           ///< The nominal diameter, mm.
    double pitch = 0;           ///< mm from one crest to the next.
    double length = 0;          ///< mm along the axis.
    bool inside = true;         ///< A thread in a hole (a nut); false for one on a shaft.
    double clear = 0;           ///< The printer's clearance, mm: each flank moves by half of it, away from the material.
    bool left = false;          ///< A left-hand thread.
};

/** The smallest and largest pitch, and the most turns, that a modelled thread is made for (R-FEAT-017 C4). */
inline constexpr double FINEST_PITCH = 0.4, COARSEST_PITCH = 4, MOST_TURNS = 20;

/**
 * What is cut away to make the thread: in a hole, the hole up to its minor diameter with the helical groove of the
 * thread; on a shaft, what lies outside the thread's ridge, between its minor diameter and beyond the nominal one.
 * The profile is ISO 68-1: 60° flanks, a flat of a pitch/8 at the major diameter and of a pitch/4 at the minor one.
 */
Result<Shape> thread_cutter(const Thread &thread);

/** The distances along a straight line, from `from` in `direction`, where it enters or leaves a solid; in order. */
Result<std::vector<double>> crossings(const Shape &shape, const Vec3 &from, const Vec3 &direction);

} // namespace kernel
