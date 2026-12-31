/**
 * @file
 * Where a bit goes to make holes (R-CAM-013): straight down with a drill or a tap, round and round with a flat bit, and a cone at the
 * top. Plain geometry, without the kernel.
 */
#pragma once

#include "core/cam/path.h"
#include "core/cam/v_cut.h"
#include "core/cutting/profile.h"

#include <cmath>
#include <functional>
#include <numbers>
#include <optional>
#include <vector>

namespace core::cam {

/** How far above the blank a drill comes out after each peck, in mm (R-CAM-013 C3). */
inline constexpr double WITHDRAW = 2;
/** What the last way round of a bored hole takes off its wall, in mm (R-CAM-013 C4). */
inline constexpr double SPRING = 0.1;

/** A place to go straight down, and how deep the tip of the bit goes there. */
struct Down {
    cutting::Point at = {};
    double tip = 0;
};

/** The same places, each one next to the one before: from the left one on, always to the nearest that is left. */
std::vector<Down> in_turn(std::vector<Down> places);

/** Drills from the top of the blank. A hole deeper than `peck` is drilled in steps, and the drill comes out after each. */
Path drill(const std::vector<Down> &places, double top, double peck, const std::function<bool()> &stop);

/** Taps: down at the feed, and up at the feed, for a tap that is pulled out faster than it turns strips the thread. */
Path tap(const std::vector<Down> &places, double top, const std::function<bool()> &stop);

/**
 * Bores round holes with a flat bit: the hole is cleared first as a pocket would be, then the bit goes round once more at its full depth and takes
 * the last SPRING off the wall.
 */
Path bore(const std::vector<Down> &places, double radius, const Cutter &cutter, double top, double per_pass, double stepover, const std::function<bool()> &stop);

/** How wide a cone is at the surface, and where. */
struct Sink {
    cutting::Point at = {};
    double radius = 0;
    double surface = 0; ///< Where it is so wide.
    double tip = 0;     ///< How deep the bit goes; less than the whole cone where a hole takes its middle away.
};
/** Cuts cones: countersinks, and the small ones that a drill starts in. */
Path sink(const std::vector<Sink> &places, const Cone &cone, double top, const std::function<bool()> &stop);

/** How long the point of a drill is, in mm. */
inline double point_length(double diameter, double angle) { return diameter / 2 / std::tan(angle / 2 * std::numbers::pi / 180); }

} // namespace core::cam
