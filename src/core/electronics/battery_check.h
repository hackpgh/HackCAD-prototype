/**
 * @file
 * What the design check says of a battery (R-ELEC-036): how near a board comes, which edges and screws near it could damage it, and
 * which points of the list a member has confirmed. A program cannot see whether a cell is protected or a fuse is fitted, so it asks.
 */
#pragma once

#include "core/assembly/placed_parts.h"
#include "core/model.h"
#include "core/refusal.h"

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::electronics {

/** Nearer than this to a battery an edge or a screw is a warning, in mm (C3); an assumed value, no maker's. */
inline constexpr double NEAR_BATTERY = 5;

/** What is asked for each battery (C4): the cell has a protection circuit, a fuse is fitted, no sharp edges are near the pocket. */
inline constexpr std::array<std::string_view, 3> BATTERY_POINTS = {"protected", "fuse", "edges"};

/** One thing about a battery. */
struct BatteryFinding {
    enum class Kind {
        room,    ///< The nearest board or part of one; none in the project when `other` is empty.
        edge,    ///< A sharp edge near it.
        screw,   ///< A screw or an insert near it.
        points,  ///< How many points of the list are confirmed.
        unknown, ///< `other` could not be looked at for sharp edges.
    };
    std::string feature, name; ///< The battery.
    Kind kind = Kind::room;
    std::string other = {};    ///< A body.
    double distance = 0;       ///< In mm; 0 for a touch.
    double angle = 0;          ///< Of an edge, in degrees.
    std::vector<std::string> confirmed = {}; ///< Of BATTERY_POINTS.
    kernel::Vec3 at = {};
};

/** Nothing when it was stopped. */
std::optional<std::vector<BatteryFinding>> check_batteries(const Model &model, const assembly::PlacedParts &parts, const std::function<bool()> &stop);

/** The points that are confirmed for a battery as it is now: none after it was exchanged for another part or size (C5). */
std::vector<std::string> confirmed_points(const Feature &battery);

/** The command `confirm_battery`: which points of a battery are confirmed. */
std::variant<Applied, Refusal> confirm_battery(const Model &before, const json::Value &args);

} // namespace core::electronics
