/**
 * @file
 * The two outlines of an inlay from one shape, and which bit cuts them (R-WOOD-015 C2 to C5).
 */
#pragma once

#include "core/artwork/outlines.h"
#include "core/kernel/kernel.h"

#include <array>
#include <optional>
#include <vector>

namespace inlay {

/** The diameters of straight bits that are chosen from, in mm, the largest first (C4): 1/4, 1/8 and 1/16 in. */
inline constexpr std::array<double, 3> BITS{6.35, 3.175, 1.5875};

/** How much smaller the insert is on every side, in mm (C2). */
struct Fit {
    const char *id;
    double gap;
};
inline constexpr std::array<Fit, 3> FITS{{{"tight", 0.0508}, {"standard", 0.127}, {"loose", 0.254}}};

/** A shape with more pieces than this is refused. */
inline constexpr std::size_t MOST_PIECES = 4000;

/** What a bit leaves of a shape. */
struct Reached {
    /** Lines along the parts of its edge that the bit does not reach: necks, slots and tips that lose more than 3/8 in (C5). */
    std::vector<std::vector<kernel::Point2>> missed;
    /** The corners that it rounds. */
    std::vector<kernel::Point2> corners;
};
/** Looks at the pocket and at the insert, whose notches the same bit cuts; nothing for a shape that crosses itself. */
std::optional<Reached> reached(const kernel::Profile &shape, double bit);

/** The largest of BITS that misses nothing, else the smallest one (C4); nothing for a shape that crosses itself. */
std::optional<double> best_bit(const kernel::Profile &shape);

/** The outlines of both parts. */
struct Pair {
    core::artwork::Shapes pocket, insert;
};
/** Rounds the corners to the radius of the bit and makes the insert smaller by `gap` (C2, C3); nothing for a shape that crosses itself. */
std::optional<Pair> pair_of(const kernel::Profile &shape, double bit, double gap);

} // namespace inlay
