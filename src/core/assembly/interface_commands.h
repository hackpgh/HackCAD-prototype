/**
 * @file
 * The commands of the interface sketch of a joint (R-SKT-045): `add_interface_sketch`, `add_interface` and `edit_interface`.
 */
#pragma once

#include "core/commands.h"

#include <vector>

namespace assembly {

std::vector<core::Command> interface_commands();

} // namespace assembly
