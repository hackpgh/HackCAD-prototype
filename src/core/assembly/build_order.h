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
#include <string_view>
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

/** What holds two items together, and the ways one of them comes off the other. */
struct Tie {
    std::string id, first, second;
    std::function<std::vector<Vec3>(bool second)> ways; ///< Best first, for the first or the second one leaving; none when it cannot be told.
};

/** The six ways along the axes, first the one that leads farthest along `from`. */
std::vector<Vec3> ways_out(const Vec3 &from);

/**
 * The steps in which items are put together; nothing when it was stopped.
 * @param stored the order that a member gave: an item goes where its ID is, or that of what is around it or in it; the others follow
 * @param begin the item to begin with when a tie holds it; else, or when empty, the one with the most ties
 */
std::optional<std::vector<Added>> put_in_order(const std::vector<const Item *> &parts, const std::vector<Tie> &ties, const std::vector<std::string> &stored,
                                               const std::string &begin, const std::function<bool()> &stop);

/** Whether a path of instances is another one, or lies in it. */
bool is_in(std::string_view path, std::string_view around);

/** The steps of a project in the order of the document, or in the one that is worked out; nothing when it was stopped. */
std::optional<std::vector<Added>> order_of(const Scene &scene, const core::Model &model, const std::function<bool()> &stop);

/** Whether a member gave an order for the parts in Model, or for the instances of the assembly. */
bool has_order(const core::Model &model, const eval::Plan &plan, bool of_assembly);

/** The command `set_build_order` (C3). */
std::variant<core::Applied, core::Refusal> set_order(const core::Model &before, const json::Value &args);

} // namespace assembly
