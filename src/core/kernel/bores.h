/**
 * @file
 * The round walls that a shape has around holes, and whether places in it are filled (R-DRW-008). Part of the kernel adapter; no
 * Open CASCADE here.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstdint>
#include <vector>

namespace kernel {

/** A face of a cylinder or a cone with the material outside it, as a hole has one, a rounded inner corner or a groove. */
struct HollowWall {
    std::uint32_t face = 0; ///< Counted from 1.
    bool cone = false;
    Vec3 at, axis;            ///< A point on its axis, and the way that runs, of length 1.
    double from = 0, to = 0;  ///< Its two ends along the axis, from that point; `from` is the smaller one.
    double radius = 0, other = 0; ///< At `from` and at `to`; equal for a cylinder.
    double sweep = 0;         ///< How far it goes round, in radians; a full circle has 2 pi.
};

/** The hollow walls of a shape. */
Result<std::vector<HollowWall>> hollow_walls(const Shape &shape);

/** For each point, whether it lies in the material of a shape. */
Result<std::vector<bool>> filled(const Shape &shape, const std::vector<Vec3> &points);

/** For each point, whether a straight line from it, running one way for ever, meets a shape. */
Result<std::vector<bool>> meets(const Shape &shape, const std::vector<Vec3> &points, const Vec3 &way);

} // namespace kernel
