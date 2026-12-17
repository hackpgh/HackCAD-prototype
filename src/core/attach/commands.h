/**
 * @file
 * The commands that put a sketch somewhere (R-SKT-005, R-SKT-006): `add_sketch` and `attach_sketch`, and the table of the
 * module `attach` with those that project edges (projection_commands.h).
 */
#pragma once

#include "core/commands.h"

#include <vector>

namespace core::attach {

/** The table of the module `attach`: `add_sketch`, `attach_sketch`, `project_edges`, `relink_edge` and `break_link`. */
std::vector<Command> commands();

} // namespace core::attach
