/**
 * @file
 * What the commands that add or change steps and sketches have in common (#235): the names they take from
 * project_commands and sketch_args, the settings of a type of step, and the checks that a feature is a sketch or of a
 * type. A command file says `using namespace command_support;` in its unnamed namespace.
 */
#pragma once

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/commands.h"
#include "core/eval/steps.h"
#include "core/json.h"
#include "core/model.h"
#include "core/project_commands.h"
#include "core/sketch/args.h"

#include <optional>
#include <string>
#include <string_view>

namespace core::command_support {

using project_commands::append;
using project_commands::next_number;
using project_commands::take_params;
using project_commands::with_feature;
using project_commands::with_part;
using sketch_args::Changed;
using sketch_args::Outcome;
using sketch_args::problem;
using sketch_args::text;

/** The length settings of a type, which may be formulas, and those of them that may be below 0: as the type states them. */
inline const eval::StepType &step_type(const std::string &type) { return eval::registry().at(type); }

/** Whether a setting names a sketch of the model; false when there is no setting. */
inline bool is_sketch(const Model &model, const json::Value *id) {
    const auto *wanted = id ? id->as<std::string>() : nullptr;
    return wanted && sketch_args::find_sketch(model, *wanted).feature;
}

/** The ID of the part that has a feature; empty when none has it. */
inline std::string part_id_of(const Model &model, std::string_view feature) {
    const auto *part = attach::part_of(model, feature);
    return part ? part->id : std::string();
}

/**
 * Why `args.feature` cannot be edited as a step of a type: it is a feature of another type. `called` is how the
 * refusal names the type, such as "an extrude". Nothing when it is of the type, or when there is no such feature.
 */
inline std::optional<Refusal> not_of_type(const Model &model, const std::string &feature, std::string_view type,
                                          const std::string &called) {
    const auto found = attach::feature_of(model, feature);
    if (found && found->type != type)
        return Refusal{"`args.feature` is not " + called + ": " + found->id};
    return std::nullopt;
}

} // namespace core::command_support
