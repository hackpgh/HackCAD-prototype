/**
 * @file
 * The module `splits` (R-FEAT-021, R-FEAT-022): the commands `add_split`, `edit_split`, `add_lip`, `edit_lip` and
 * `add_enclosure`, which adds a shell, a split and a lip as one group and one step of undo.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::split_commands {

/** The commands of the module. */
std::vector<Command> commands();

} // namespace core::split_commands
