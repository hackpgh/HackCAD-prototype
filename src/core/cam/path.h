/**
 * @file
 * Where a flat bit goes to clear a pocket or to cut along a contour (R-CAM-010, R-CAM-011), as moves in the coordinates of the setup.
 * Every move below the blank's top keeps the bit off the edge of the room it was given; the way down is a ramp.
 */
#pragma once

#include "core/cam/space.h"
#include "core/cam/tabs.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** What a move is: through the air as fast as the machine can, straight down into free or uncut material, down along a way, or level. */
enum class Motion { rapid, plunge, ramp, cut };

/** One move of the tip of the bit, from where the last one ended. */
struct Move {
    Motion motion = Motion::rapid;
    cutting::Point to;
    double z = 0;
    double sweep = 0;            ///< Of an arc, in radians, above 0 counter-clockwise; 0 when it is straight.
    cutting::Point centre = {};  ///< Of an arc.
};

/** Material that stays because the bit does not get to it (R-CAM-010 C7). */
struct Unreached {
    cutting::Point at;
    double width = 0;    ///< Of the narrowest place, or twice the radius of an inside corner; in mm. 0 for a sharp corner.
    bool corner = false; ///< An inside corner; otherwise a slot or a neck.
};

/** The bit of a path. */
struct Cutter {
    double radius = 0;
    bool centre_cutting = false; ///< Marked as one that cuts straight down.
    std::optional<double> across = {}; ///< How long a ring has to be across to go down along it, when that is not the usual for a flat end.
};

/** How deep, in the coordinates of the setup. */
struct Depths {
    double top = 0;      ///< Of the blank.
    double floor = 0;
    double per_pass = 0;
    std::optional<double> from = {}; ///< How far down the room is empty already, when it is.
};

/** A path, or in `problem` why there is none. */
struct Path {
    std::vector<Move> moves = {};
    std::string problem = {};
    std::vector<cutting::Point> no_way_down = {}; ///< Rooms that this bit can be in and cannot get down into.
    int layers = 0;
    bool stopped = false;
    bool flat = false;                 ///< Of a carved shape: a part of it got a flat floor (R-CAM-014 C7).
    std::vector<Unreached> thin = {};  ///< Of a carved shape: places narrower than the tip of the bit (R-CAM-014 C8).
};

/** How far the bit is lifted over the blank between two cuts, in mm. */
inline constexpr double CLEARANCE = 5;
/** The steepest way down, in degrees (R-CAM-010 C4, R-CAM-011 C7). */
inline constexpr double RAMP = 3;
/** A bit may be this much farther into the wall of a pocket than its edge, so that a slot of its own width can be cut: a tenth of what is allowed. */
inline constexpr double GRAZE = 0.002;

/** How long a ring has to be across so that the bit gets down along it: without that a bit that does not cut at its middle stands on a stub. */
inline double needed_across(const Cutter &cutter) { return cutter.across.value_or(cutter.radius * (cutter.centre_cutting ? 0.2 : 1)); }

/** The depths of the layers from the first to the floor: equal ones, none deeper than a pass (C3). */
std::vector<double> layers(double top, double floor, double per_pass);

/**
 * Clears all of a room that the bit can get to, from the inside out (R-CAM-010).
 * @param stepover how far the ways lie apart, in mm
 * @param air      whether all of the bit is beside the blank when its middle is at a point; where a way passes such a point the bit goes
 *                 down there and clears from the outside in (R-CAM-015 C4)
 */
Path clear(const Space &room, const Cutter &cutter, const Depths &depths, double stepover, const std::function<bool()> &stop, const std::function<bool(cutting::Point)> &air = {});

/**
 * Cuts along contours that keep the radius of the bit from the part, and leaves tabs (R-CAM-011).
 * @param tabs of each contour
 */
Path follow(const std::vector<Ring> &contours, const std::vector<Tabs> &tabs, const Cutter &cutter, const Depths &depths);

/** What a bit leaves of a room: narrow places and inside corners, each once, a narrow place by where it is narrowest (R-CAM-010 C7). */
std::vector<Unreached> unreached(const Space &room, double radius);

} // namespace core::cam
