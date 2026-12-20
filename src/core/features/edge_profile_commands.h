/**
 * @file
 * The module `edge_profiles` (R-FEAT-026): the commands `add_edge_profile` and `edit_edge_profile`.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::edge_profile_commands {

/** The commands of the module. */
std::vector<Command> commands();

} // namespace core::edge_profile_commands
