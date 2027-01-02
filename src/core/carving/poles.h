/**
 * @file
 * From a depth picture to the heights of a carving (R-CAM-031 C4 to C8): how deep, smoothed and with a soft edge, on the poles of the
 * surface that kernel/carved.h makes of them.
 */
#pragma once

#include "core/carving/depths.h"
#include "core/units.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace core::carving {

/** The settings of a relief, in mm. */
struct Sizes {
    double width = 0, height = 0;
    double depth = 0, base = 0; ///< From the highest to the lowest point, and what stays below it.
    double smoothing = 0;       ///< How far around a point the mean over the picture goes; 0 for none.
    double fade = 0;            ///< How far from its edge it goes over to the level around it; 0 for none.
    std::optional<double> stock = {}; ///< How thick the stock is, when it is known.
    bool black_high = false;
    bool raised = false; ///< It stands on its plane; otherwise it goes down from it.
};

/** The height that keeps the proportions of the picture (C5). */
double linked_height(const Depths &depths, double width);

/** Why it cannot be made so (C6, C7); empty when it can. */
std::string problem_of(const Sizes &sizes, Units units);

/** The heights, and what there is to know about them. */
struct Poles {
    std::size_t columns = 0, rows = 0;
    std::vector<double> heights; ///< From the plane, in mm, by rows from the lowest one on, as kernel::Carving has them.
    double base = 0;             ///< Where the body ends below.
    double off = 0;              ///< The most that the surface is away from the smoothed picture, in mm.
    double share_off = 0;        ///< The share of the picture where it is more than NEAR away.
};

/** What counts as the same height, in mm: less than a router can hold. */
inline constexpr double NEAR = 0.05;

Poles poles_of(const Depths &depths, const Sizes &sizes);

} // namespace core::carving
