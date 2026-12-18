/**
 * @file
 * The module `rounds` (R-FEAT-010 to R-FEAT-012): the commands `add_fillet`, `edit_fillet`, `add_chamfer` and `edit_chamfer`,
 * and the views `edge_pick`, the edges that a click on one takes, and `inside_edges`.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::round_commands {

/** The commands of the module. */
std::vector<Command> commands();

/** The views of the module: `edge_pick` and `inside_edges`. */
std::vector<NamedView> views();

} // namespace core::round_commands
