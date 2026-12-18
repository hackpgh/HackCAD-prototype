/**
 * @file
 * The commands of revolve, sweep and loft (R-FEAT-005 to R-FEAT-007): `add_revolve`, `edit_revolve`, `add_sweep`,
 * `edit_sweep`, `add_loft` and `edit_loft`.
 */
#pragma once

#include "core/commands.h"

#include <vector>

namespace core::shape_commands {

/** The table of the module `shapes`. */
std::vector<Command> commands();

} // namespace core::shape_commands
