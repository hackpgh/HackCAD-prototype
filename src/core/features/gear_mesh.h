/**
 * @file
 * Whether the teeth of two gears run free over a full turn (R-MOT-004 C5): the true outlines at their real distance, turned together
 * step by step. Overlap and lost contact are measured, not worked out from the sizes. It knows no model.
 */
#pragma once

#include "core/features/gear.h"

#include <functional>
#include <optional>

namespace features::gear {

/** Teeth that go this far, in mm, into others touch only by the roundness of the numbers; contact may be this much more than the backlash away. */
inline constexpr double OVERLAP = 0.01, LOOSE = 0.05;

/** Two gears as they stand, seen along the axis of the large one, which is at the origin. Angles in degrees. */
struct Standing {
    Teeth pinion, gear;
    double distance = 0;
    double direction = 0;    ///< Of the pinion from the large gear.
    double pinion_turn = 0;  ///< Where the first tooth of each points.
    double gear_turn = 0;
    double per_turn = 0;     ///< How far the pinion turns for each degree of the large gear; below 0 the other way.
};

/** Where in the turn of the large gear something is, in degrees from how it stands, and how much in mm. */
struct Place {
    double angle = 0, size = 0;
};

struct Mesh {
    std::optional<Place> overlap; ///< The first deeper than OVERLAP, with its greatest depth there.
    std::optional<Place> apart;   ///< The first where the teeth are farther apart than the backlash and LOOSE.
    double deepest = 0;           ///< In the whole turn.
    double widest = 0;            ///< The most that the teeth are apart where they are nearest.
    int looked = 0;               ///< Positions in the turn.
};

/** Nothing when `stop` says so. */
std::optional<Mesh> check(const Standing &standing, const std::function<bool()> &stop);

} // namespace features::gear
