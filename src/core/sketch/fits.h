/**
 * @file
 * The rules that a member can give to what is selected (R-SKT-019), and adding them. Every one is tried first: a rule that
 * the others say already is left out, and one that cannot hold beside the others changes nothing.
 */
#pragma once

#include "core/sketch/sketch.h"
#include "core/sketch/words.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace sketch {

/** The rules that a member can give, in the order of the menu. */
const std::vector<std::string_view> &member_rules();

/** What can be given to some items. */
struct Fits {
    std::vector<std::string> fitting; ///< The one that the geometry is nearest to first.
    std::vector<std::string> already; ///< In force, so that adding them says nothing new.
};

/**
 * The rules that fit some items. `construction` is among them: it is no rule but a property, and fits everything. With nothing
 * selected only `lock` does, which then means the whole sketch. The order of the items matters where a line is what the others
 * are mirrored about: it comes last.
 */
Fits fits(const Sketch &sketch, const std::vector<Ref> &items);

/** A sketch with a rule added. */
struct Ruled {
    Sketch sketch;
    std::vector<std::string> rules; ///< IDs of what was added; a set of equal lines takes more than one.
};

/** Why a rule was not added. */
struct Clash {
    std::string why;                ///< For the member.
    std::vector<std::string> rules; ///< IDs of the rules that it fights with; each one gone makes room for it. Empty for another reason.
};

/** Adds a rule to some items, and to the whole sketch when it is a `lock` without any. */
std::variant<Ruled, Clash> add_rule(const Sketch &sketch, const std::string &type, const std::vector<Ref> &items, const Length &length,
                                    const Words &words = english());

/** Takes rules out, with those that make no sense without them; the reason when an ID names no rule. */
std::optional<std::string> remove_rules(Sketch &sketch, const std::vector<std::string> &ids);

} // namespace sketch
