/**
 * @file
 * The commands that put a sketch somewhere (R-SKT-005, R-SKT-006): `add_sketch` and `attach_sketch`, and the table of the
 * module `attach` with those that project edges (projection_commands.h).
 */
#pragma once

#include "core/commands.h"

#include <optional>
#include <vector>

namespace core::attach {

/** What is wrong with what a sketch is to be attached to, in the arguments of a command: `attachment` and `onto`. */
std::optional<Refusal> attachment_problem(const Model &model, const json::Value &args);

/** Whether a sketch is to be attached to a face of a body by these arguments: `attachment` with a `face`. */
bool attached_to_a_face(const json::Value &args);

/**
 * The table of the module `attach`: `add_sketch`, `attach_sketch`, `project_edges`, `relink_edge`, `break_link`, those of named
 * features and those of copies (copies.h).
 */
std::vector<Command> commands();

} // namespace core::attach
