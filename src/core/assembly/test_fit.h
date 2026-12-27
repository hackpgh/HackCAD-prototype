/**
 * @file
 * The test fit (R-WOOD-011): every place where parts that a joint brings together stay apart, and where two parts are in each other.
 */
#pragma once

#include "core/assembly/scene.h"
#include "core/commands.h"

#include <functional>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace assembly {

inline constexpr double LEAST_GAP = 0.010 * features::joint::INCH;     ///< C1: what is less is no gap.
inline constexpr double LEAST_OVERLAP = 0.001 * features::joint::INCH; ///< C2

/** The room between two faces, or what two parts have in common, as a box for the picture. */
struct Block {
    Vec3 from, to, u, v;
    double wide = 0, high = 0;
};

/** A place to look at. */
struct Place {
    bool overlap = false;
    std::string first{}, second{};     ///< Bodies; of a joint as it names them.
    std::string joint{}, joint_name{}; ///< Empty when no joint is between them.
    double size = 0;               ///< mm
    Block block{};
    Vec3 way{};           ///< Of a place that a length mends: along the second part, away from the first.
    double longer = 0;    ///< How much longer the second part must be at this end, shorter below 0; 0 when that does not mend it.
    std::string reason{}; ///< Why it does not.
};

/** All places, the largest first (C3); nothing when it was stopped. */
std::optional<std::vector<Place>> places_of(const Scene &scene, core::Units units, const std::function<bool()> &stop);

/** The gap of a joint, or how far its parts are in each other; nothing when it fits. */
std::optional<Place> place_of(const Scene &scene, const joints::Worked &joint, core::Units units);

/** The command `fix_fit` (C5): another length for the second part of `args.joint`, at the end that is in the joint. */
std::variant<core::Applied, core::Refusal> fix_fit(const core::Model &before, const json::Value &args);

} // namespace assembly
