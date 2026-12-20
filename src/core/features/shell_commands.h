/**
 * @file
 * The module `shells` (R-FEAT-013 to R-FEAT-015): the commands `add_shell`, `edit_shell`, `add_draft` and `edit_draft`.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::shell_commands {

/** The commands of the module. */
std::vector<Command> commands();

} // namespace core::shell_commands
