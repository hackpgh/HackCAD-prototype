/**
 * @file
 * Which flat shapes stand on their own on a face, so that they can be set into it without comparing everything with everything
 * (R-FEAT-028, R-FEAT-029). Plain geometry: no Open CASCADE here.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstddef>
#include <vector>

namespace kernel {

/** Lines nearer than this may touch, in mm. */
inline constexpr double APART = 0.01;

/** An outline on a face that shapes are set into, or another place they keep away from, as points. */
using Ring = std::vector<Point2>;

/** An upright rectangle. */
struct Upright {
    Point2 low{1e300, 1e300}, high{-1e300, -1e300};
    void add(const Point2 &point);
    [[nodiscard]] bool meets(const Upright &other, double within) const;
};
Upright around(const Outline &outline);

/** Where a shape is among the others. */
struct Standing {
    bool alone = false; ///< Inside the face, and it touches, covers and is covered by nothing.
    /** Which hole of which shape it lies in; `shape` is the number of shapes when it lies on the face itself. */
    std::size_t shape = 0, hole = 0;
};

/**
 * Says for each shape whether it stands alone. A hole of a shape that does not is no place for others: they lie where it lies.
 * @param face the outlines of the face, each closed; what an odd number of them surrounds is the face
 * @param walls lines of other faces that stand upright on the plane, each from its first point to its last one
 * @param taken rectangles where something else of the body is in the way
 */
std::vector<Standing> standing(const std::vector<Profile> &shapes, const std::vector<Ring> &face, const std::vector<Ring> &walls,
                               const std::vector<Upright> &taken);

} // namespace kernel
