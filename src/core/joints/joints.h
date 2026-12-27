/**
 * @file
 * The module `joints` (R-WOOD-005 to R-WOOD-007): the commands `add_joint` and `edit_joint`, which join one pair of parts or every
 * pair like it in one step, the view `joints` with the parts that got longer and the hardware, which a cut list and a parts
 * list read, and `joint_preview`, which works a joint out before it is made. Where a joint goes and how large it is, is in
 * core/features/joint.h; the step in core/eval/model_joints.h.
 */
#pragma once

#include "core/commands.h"
#include "core/features/joint.h"
#include "core/model.h"
#include "core/queries.h"

#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace joints {

inline constexpr const char *TYPE = "joint";

/** The table of the module. */
std::vector<core::Command> commands();
std::vector<core::NamedView> views();
std::vector<core::ApartView> apart_views();

/** A joint of the model, laid out on its parts as they were before it. */
struct Worked {
    std::string id, name;
    features::joint::Kind kind = features::joint::Kind::dado;
    std::string first, second;
    std::optional<features::joint::Layout> layout = {}; ///< Nothing when it cannot be made.
    std::string problem = {};                           ///< Why it cannot be made.
    std::string check = {};                             ///< What somebody should look at, such as mortises that meet.
};

/** The joints that are on, in history order. */
std::vector<Worked> worked(const core::Model &model);

/** What a part gains by its joints, as the row of a cut list says it (R-WOOD-007 C3); empty for a part that gains nothing. */
struct Longer {
    std::string note;   ///< Such as `+1 in tenon, 2 ends`.
    double length = 0;  ///< The whole part along the joint, in mm: what to cut (C4).
};
/** By the ID of the body. */
std::map<std::string, Longer> longer_parts(const core::Model &model, const std::vector<Worked> &all);

/** Two parts that meet as another pair does (R-WOOD-006 C7). */
struct Pair {
    std::string first, second;
};
/** Every pair of the model like this one, itself first; those that are joined already are left out. */
std::vector<Pair> like(const core::Model &model, const Pair &pair);

/** The model with a joint added or changed as add_joint and edit_joint do it, not yet built; and the features of the joints. */
struct Draft {
    core::Applied applied;
    std::vector<std::string> joints;
};
std::variant<Draft, core::Refusal> added(const core::Model &before, const json::Value &args);
/** The same for pairs of any place that the caller knows, with the settings it gives: one group, such as the joints of a cabinet, unless
 * the settings name a `group` that they go into. */
std::variant<Draft, core::Refusal> of_kind(const core::Model &before, features::joint::Kind kind, const std::vector<Pair> &pairs, json::Object settings);
std::variant<Draft, core::Refusal> edited(const core::Model &before, const json::Value &args);
/** Why one of the joints cannot be made; nothing when all can. */
std::optional<core::Refusal> unbuilt(const core::Model &model, const std::vector<std::string> &joints);

} // namespace joints
