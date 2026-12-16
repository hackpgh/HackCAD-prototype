/**
 * @file
 * Where a sketch lies on a face (R-SKT-005 C3 to C6, R-SKT-007 C5). Part of the kernel adapter; no Open CASCADE here.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstdint>
#include <vector>

namespace kernel {

/** A flat face as a sketch sees it. */
struct FlatFace {
    /** Origin at the centroid, the outward normal, and the x axis along the longest straight edge. */
    Plane plane;
    double width = 0, height = 0; ///< The rectangle around the face, along the x axis and across it, in mm.
};

/** The plane of a flat face, from 1 to Measures::faces; `bad_input` for a face that is not flat. */
Result<FlatFace> flat_face(const Shape &shape, std::uint32_t face);

/** The same of several faces that lie in one plane, such as the pieces of a divided one, as if they were one face. */
Result<FlatFace> flat_face(const Shape &shape, const std::vector<std::uint32_t> &faces);

/** The plane that touches a face at its point closest to `at`, which becomes the origin. */
Result<Plane> tangent_plane(const Shape &shape, std::uint32_t face, const Vec3 &at);

/**
 * The x axis of a plane without a straight edge to follow: the project's X seen on the plane, or its Y when X runs
 * along the normal. Of length 1.
 */
Vec3 level_axis(const Vec3 &normal);

/** Turns a direction round when its largest part is negative; of equally large ones the first counts. */
Vec3 pointing_up(const Vec3 &axis);

} // namespace kernel
