/**
 * @file
 * The build order (R-WOOD-012): which part comes after which, the way each goes in, and how far away it lies in the exploded view.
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

/** A part that is added. */
struct Added {
    std::string body;
    std::string onto;  ///< The part before it that it is joined to; empty for the first one and one that no joint holds.
    std::string joint; ///< The joint between them.
    Vec3 way;          ///< The way it comes apart, of length 1; 0 for the first one.
    Vec3 own;          ///< How far it lies from the part it is joined to, more than when they are together.
    Vec3 offset;       ///< How far it lies from its place: that of the part it is joined to and its own.
    std::vector<std::string> blocked; ///< The parts before it that are in the way, whichever way it goes (C4).
};

/** The steps of a project in the order of the document, or in the one that is worked out; nothing when it was stopped. */
std::optional<std::vector<Added>> order_of(const Scene &scene, const core::Model &model, const std::function<bool()> &stop);

/** The command `set_build_order` (C3). */
std::variant<core::Applied, core::Refusal> set_order(const core::Model &before, const json::Value &args);

} // namespace assembly
