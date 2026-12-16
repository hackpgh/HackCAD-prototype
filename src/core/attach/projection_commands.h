/**
 * @file
 * The commands that project edges into a sketch and mend their links (R-SKT-026, R-SKT-027).
 */
#pragma once

#include "core/sketch/commands.h"

#include <vector>

namespace core::attach {

/** `project_edges`, `relink_edge` and `break_link`. */
std::vector<sketch_commands::Command> projection_commands();

} // namespace core::attach
