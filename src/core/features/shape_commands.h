/**
 * @file
 * The commands of revolve, sweep and loft (R-FEAT-005 to R-FEAT-007): `add_revolve`, `edit_revolve`, `add_sweep`,
 * `edit_sweep`, `add_loft` and `edit_loft`; and how a command adds or changes a step whose sizes may be formulas, which the
 * holes use too.
 */
#pragma once

#include "core/commands.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::shape_commands {

/** The table of the module `shapes`. */
std::vector<Command> commands();

/** Why the settings of a step of a type do not go together; nothing when they do. */
using Refused = std::optional<Refusal> (*)(const Model &model, const std::string &type, const json::Object &params);

/** Adds a step of a type, called `called` and a number, to the part `args.part`, with the other arguments as its settings. */
std::variant<Applied, Refusal> add_step(const Model &before, const json::Value &args, const std::string &type,
                                        const std::string &called, Refused refused);

/** Changes the settings given in `args` of the step `args.feature`, which must be of the type. */
std::variant<Applied, Refusal> edit_step(const Model &before, const json::Value &args, const std::string &type, Refused refused);

} // namespace core::shape_commands
