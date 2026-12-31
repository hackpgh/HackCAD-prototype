/**
 * @file
 * The edges of a shape that can cut into something soft beside it, such as the foil of a battery (R-ELEC-036 C3).
 */
#pragma once

#include "core/kernel/kernel.h"

#include <vector>

namespace kernel {

/** An edge whose material is sharper than a right angle. */
struct SharpEdge {
    Vec3 at;             ///< Its nearest place to the other shape, in mm.
    double angle = 0;    ///< Inside the material, the sharpest along the edge, in degrees.
    double distance = 0; ///< To the other shape, in mm.
};

/** The edges of `shape` that stick out with less than 90 degrees of material and are nearer than `within` to `soft`. */
Result<std::vector<SharpEdge>> sharp_edges(const Shape &shape, const Shape &soft, double within);

} // namespace kernel
