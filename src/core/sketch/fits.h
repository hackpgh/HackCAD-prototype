/**
 * @file
 * The rules that a member can give to what is selected (R-SKT-019), and adding them. Every one is tried first: a rule that
 * the others say already is left out, and one that cannot hold beside the others changes nothing.
 */
#pragma once

#include "core/sketch/clash.h"
#include "core/sketch/sketch.h"
#include "core/sketch/words.h"

#include <array>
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

/** A rule that is asked for. */
struct Wish {
    std::string type;       ///< One of member_rules(), or a dimension.
    std::vector<Ref> items; ///< What it is for.
    /** Of a dimension, in mm or radians; what it measures now without one. A size above 0 stays on the side on which it is. */
    std::optional<double> value = {};
    std::string rule = {};                ///< Instead of the type and the items: the dimension whose size changes.
    std::vector<std::string> remove = {}; ///< IDs of rules that go for it.
    bool measure = false;                 ///< The dimension only measures and holds nothing.
    int turned = 0;                       ///< Of a new angle: as Constraint has it.
    std::optional<std::array<double, 2>> label = {}; ///< Of a new dimension: where its label stands.
    bool single = false;                  ///< Only whether it can be; a clash is not explained.
    bool patient = false;                 ///< With `single`: a large part that the quick solver leaves is solved patiently too.
    bool ways = true;                     ///< Whether a clash says what makes room for it, which takes the longest.
    Looking looking = {};                 ///< How far those ways are looked for.
};

/**
 * Adds a rule to some items, and to the whole sketch when it is a `lock` without any. A dimension that the others say already
 * only measures (R-SKT-025.C4).
 */
std::variant<Ruled, Clash> add_rule(const Sketch &sketch, const Wish &wish, const Length &length, const Words &words = english());
std::variant<Ruled, Clash> add_rule(const Sketch &sketch, const std::string &type, const std::vector<Ref> &items, const Length &length,
                                    const Words &words = english());

/**
 * Whether the others say a rule already: it is true now and takes no freedom. Of a dimension: whether the other sizes and rules
 * decide its value, so that it can only measure (R-SKT-049 C3). The sketch is not changed.
 */
bool in_force(const Sketch &sketch, Constraint rule);

/** Takes rules out, with those that make no sense without them; the reason when an ID names no rule. */
std::optional<std::string> remove_rules(Sketch &sketch, const std::vector<std::string> &ids);

} // namespace sketch
