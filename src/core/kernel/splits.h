/**
 * @file
 * Where a plane cuts a body, for splitting it into halves and for the lip of an enclosure (R-FEAT-021, R-FEAT-022).
 * Part of the kernel adapter; no Open CASCADE here.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <vector>

namespace kernel {

/** A closed loop where a plane cuts a body, in the coordinates of the plane, as a Profile on it has them. */
struct Loop {
    Outline outline;            ///< Lines, arcs and circles; other curves as short lines.
    std::vector<Point2> points; ///< Along it, in order, no farther than 0.02 mm from it.
    bool outer = false;         ///< The outside of a piece of the section; else a hole in one.
};

/** The loops where a plane cuts a shape, those of each piece outer first; none when it misses the shape. */
Result<std::vector<Loop>> section(const Shape &shape, const Plane &plane);

/** A loop on a plane grown outwards by a distance, or shrunk when it is below 0, with sharp corners. */
Result<Outline> grown(const Outline &outline, const Plane &plane, double by);

} // namespace kernel
