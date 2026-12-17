/**
 * @file
 * The commands of the extrude (A-DOC-1 P4): `add_extrude` and `edit_extrude`.
 */
#pragma once

#include "core/commands.h"

#include <vector>

namespace core::extrude_commands {

/** The table of the module `extrude`. */
std::vector<Command> commands();

} // namespace core::extrude_commands
