/**
 * @file
 * The commands for the joints of an assembly (R-ASM-004, R-ASM-005, R-ASM-006 C6), and the same work as a trial for the panel and
 * for a drag.
 */
#pragma once

#include "core/assembly/mates.h"
#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace assembly {

/** What a command would make of the model, or why it cannot be done, with the joints in the way. */
using Tried = std::variant<core::Applied, Clash>;

/** The clash for an ID in a field of the arguments that nothing has. */
Clash missing(const char *field, const std::string &id);

/** The outcome of a command; the joints in the way are only for a trial. */
std::variant<core::Applied, core::Refusal> plain(Tried tried);

/** `add_mate`, `edit_mate`, `add_placing`, `edit_placing` or `move_instances` with their arguments; for another type a clash says so. */
Tried try_command(const core::Model &model, const std::string &type, const json::Value &args);

/** Moves instances of one sub-assembly, as `move_instances` does. */
Tried move_tried(const core::Model &before, const json::Value &args);

/** Why these instances cannot be changed together: there are none, one is not there, or they are not side by side. */
std::optional<core::Refusal> not_together(const core::Model &model, const std::vector<std::string> &ids);

/** What the text of a command says that has several instances: `Side plate` or `3 parts`. */
std::string called(const core::Model &model, const std::vector<std::string> &ids);

std::vector<core::Command> mate_commands();

} // namespace assembly
