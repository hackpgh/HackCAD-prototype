/**
 * Standoffs under a module (R-ELEC-023, R-ELEC-024): what screw goes through a hole of its board, how thick the standoff is
 * around it, and where supports go under a board without holes. The mounts of the library parts and the mounting plate share
 * these rules.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::electronics {

/** How high a standoff is unless people type another height, in mm (R-ELEC-023 C3). */
inline constexpr double STANDOFF = 5;
/** How far a corner support reaches under the board, in mm (R-ELEC-023 C4). */
inline constexpr double UNDER_CORNER = 2;
/** How wide a corner support is, in mm: as much of it stands beside the board as under it. */
inline constexpr double SUPPORT = 2 * UNDER_CORNER;
/** The room between a board and the edge of a corner support that holds it, in mm. */
inline constexpr double SUPPORT_GAP = 0.2;

/** What holds a board on a standoff through one of its holes. */
struct Fixing {
    std::string size;         ///< Of the screw, such as `M2.5`.
    double nominal = 0;       ///< How wide its thread is.
    double insert = 0;        ///< The hole that its heat-set insert is pressed into.
    double insert_length = 0;
    double pilot = 0;         ///< The hole that the screw cuts its thread into.
    double outside = 0;       ///< Of the standoff: room for the insert and a wall around it.
};

/** The largest metric screw that passes a hole and has an insert; nothing for a hole that is too small for all of them. */
std::optional<Fixing> fixing_for(double hole);

/** All of them, the smallest first. */
std::vector<Fixing> fixings();
/** That of a screw by its name, such as `M3`; nothing when there is none. */
std::optional<Fixing> fixing_named(std::string_view size);
/** Whether its screw goes through a hole. */
bool passes(const Fixing &fixing, double hole);

/** The four corners of the smallest rectangle around an outline, from the lower left on around. */
std::vector<kernel::Point2> corners_around(const std::vector<kernel::Point2> &outline);

} // namespace core::electronics
