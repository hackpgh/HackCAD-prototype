/**
 * @file
 * The depth picture of a model as it is seen from one side (R-CAM-032): of each place the highest surface. Which way round its
 * triangles are does not matter, nor whether some are missing (C4).
 */
#pragma once

#include "core/carving/depths.h"
#include "core/kernel/kernel.h"

#include <functional>
#include <optional>

namespace core::carving {

/** From sample to sample, in mm (C1). */
inline constexpr double USUAL_SPACING = 0.1;

/** What was seen. */
struct Seen {
    Depths depths;      ///< Its proportions are in mm.
    double range = 0;   ///< From the lowest to the highest level of `depths`, in mm: with this depth it is at true scale (C3).
    double spacing = 0; ///< From sample to sample; more than what was asked for when that would have been too many.
    double hidden = 0;  ///< The share of its surface under an overhang, which no carving from this side reaches (C6), 0 to 1.
};

/**
 * Looks at triangles from the side that `toward` points to. Places where there is nothing are at the lowest level of the model (C5).
 * Refuses what is flat or nothing from there; an empty reason means that `stop` said so.
 */
std::variant<Seen, Refusal> seen_from(const kernel::Mesh &mesh, const kernel::Vec3 &toward, double spacing, const std::function<bool()> &stop);

} // namespace core::carving
