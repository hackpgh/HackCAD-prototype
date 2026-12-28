/**
 * @file
 * Raises flat artwork from a face of a body or sinks it in (R-FEAT-028): on a flat face straight, on a cylinder or a cone wrapped
 * round it without a change of its lengths, on any other face projected along the normal. Part of the kernel adapter; no Open CASCADE here.
 */
#pragma once

#include "core/kernel/history.h"

#include <cstdint>
#include <vector>

namespace kernel {

/** How artwork is put on a face. */
struct Relief {
    std::uint32_t face = 0; ///< The face, from 1.
    Plane plane;            ///< Where 0,0 of the artwork lies, on the face; the normal points out of the body.
    double depth = 0;       ///< How far it is raised or sunk, in mm.
    bool raise = false;
    bool through = false;   ///< Cuts all the way, whatever `depth` is.
};

/** What became of it. */
struct Relieved {
    /**
     * Operand 0 is the body. What came from the artwork has What::piece with the number of its outline among all outlines of all
     * shapes as operand, or What::end with the number of its shape: the raised or sunk faces.
     */
    Made made;
    double tolerance = 0;
    bool over_edge = false; ///< Part of an outline is beside the face; not looked at on a face it is projected onto.
};

/**
 * Raises or sinks shapes; the plane of each profile is not read. Shapes may overlap: they become one.
 * `bad_input` with "This goes through the part." when a sunk shape would come out on the other side and `through` is off.
 */
Result<Relieved> relief(const Shape &body, const std::vector<Profile> &shapes, const Relief &how);

/** The smallest upright rectangle around flat faces, along the x and y axes of a plane, from its origin. */
struct Extent {
    Point2 low, high;
};
Result<Extent> extent_of(const Shape &body, const std::vector<std::uint32_t> &faces, const Plane &plane);

/** The same outline of free curves only; circles become four pieces. */
Outline as_beziers(const Curve &curve);

} // namespace kernel
