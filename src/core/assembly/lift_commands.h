/**
 * @file
 * The command `swap_mechanisms` (R-MOT-015 C8): another mechanism of the library in the place of those that lift something.
 */
#pragma once

#include "core/commands.h"

#include <vector>

namespace assembly {

/**
 * `swap_mechanisms` takes the instances and the file of the other part. Where the holes of both have the same pattern, the new ones stand
 * where the old ones were and keep their joints and constraints; else they lose those and wait to be put in their place.
 */
std::vector<core::Command> lift_commands();

} // namespace assembly
