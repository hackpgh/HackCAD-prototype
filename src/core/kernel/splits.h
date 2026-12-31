/**
 * @file
 * Where a plane cuts a body, for splitting it into halves and for the lip of an enclosure or of two halves (R-FEAT-021,
 * R-FEAT-022, R-FEAT-034).
 * Part of the kernel adapter; no Open CASCADE here.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <optional>
#include <vector>

namespace kernel {

/** A closed loop where a plane cuts a body, in the coordinates of the plane, as a Profile on it has them. */
struct Loop {
    Outline outline;            ///< Lines, arcs and circles; other curves as short lines.
    std::vector<Point2> points; ///< Along it, in order, no farther than asked for from it.
    bool outer = false;         ///< The outside of a piece of the section; else a hole in one.
};

/**
 * The loops where a plane cuts a shape, those of each piece outer first; none when it misses the shape.
 * @param within how far the points, and the short lines of a curve that is no arc, may be from it, in mm
 */
Result<std::vector<Loop>> section(const Shape &shape, const Plane &plane, double within = 0.02);

/** What a plane leaves of a shape on the side away from its normal (R-DRW-006 C1); nothing when the shape lies wholly on the other side. */
Result<std::optional<Shape>> behind(const Shape &shape, const Plane &plane);

/**
 * The plane where flat faces of two shapes lie against each other, its normal from `a` towards `b` (R-FEAT-034 C1); of
 * several, the one where they share the most area. no_common_plane when they meet on none.
 */
Result<Plane> seam_of(const Shape &a, const Shape &b);

/** The thinnest wall of a section: the smallest distance between a hole and the outside of its piece; bad_input without a hole. */
Result<double> thinnest(const std::vector<Loop> &loops, const Plane &plane);

/** A loop on a plane grown outwards by a distance, or shrunk when it is below 0, with sharp corners. */
Result<Outline> grown(const Outline &outline, const Plane &plane, double by);

} // namespace kernel
