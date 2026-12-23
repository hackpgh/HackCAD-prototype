/**
 * @file
 * The convex hull of the points of a body (A-PRT-1), whose flat sides are the ways a body can rest on the bed (R-PRT-006 C1).
 */
#pragma once

#include "core/print/space.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

namespace core::print {

/** A flat side of the hull: the triangles of the hull that lie in one plane, joined. */
struct HullSide {
    Vec3 normal;                      ///< Outwards, length 1.
    double offset = 0;                ///< normal · p of its points.
    double area = 0;                  ///< mm²
    std::vector<std::size_t> corners; ///< Indices of the points on it, in no order.
};

/**
 * The flat sides of the convex hull of points, by quickhull: neighbouring triangles of the hull whose planes are the same to
 * `flat` mm are joined. Nothing when the points span no volume, or when `stop` says so.
 * @param flat how far apart two planes may be at the points and still count as one, in mm
 */
std::optional<std::vector<HullSide>> hull_sides(const std::vector<Vec3> &points, double flat, const std::function<bool()> &stop);

} // namespace core::print
