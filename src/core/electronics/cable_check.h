/**
 * @file
 * The cables in the design check (R-ELEC-037 C3): bends that are too tight, and bodies that a cable passes through.
 */
#pragma once

#include "core/assembly/placed_parts.h"
#include "core/electronics/cable_plan.h"
#include "core/model.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** One thing that was found about a cable. */
struct CableFinding {
    enum class Kind { ok, tight, through, asks, chain, no_chain, no_bend, unplaced, open_ended };
    Kind kind = Kind::ok;
    std::string cable, name; ///< Its ID and name.
    std::string other = {};  ///< The body in its way, as PlacedBody::id() has it; the joint without a limit; why there is no chain.
    std::string mover = {};  ///< As in CableReport.
    double radius = 0, bend = 0;
    CablePose pose = {};     ///< Where that is so.
    Chain chain = {};        ///< The cable chain that it travels in, and how far that goes.
    double travel = 0;
    kernel::Vec3 at = {};
};

/** `parts` is the model as it stands; nothing when it was stopped. */
std::optional<std::vector<CableFinding>> check_cables(const Model &model, const assembly::PlacedParts &parts, const std::function<bool()> &stop);

} // namespace core::electronics
