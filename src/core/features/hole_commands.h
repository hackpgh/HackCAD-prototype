/**
 * @file
 * The module `holes` (R-FEAT-016, R-FEAT-017): the commands `add_hole` and `edit_hole`, and the views `hole_sizes`, the
 * library of screws and inserts, and `threads`, the threads that the holes of a part record.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::hole_commands {

/** The commands of the module: `add_hole` and `edit_hole`. */
std::vector<Command> commands();

/** The views of the module: `hole_sizes`, `threads` and `hole_place`, where a click on a face puts a hole. */
std::vector<NamedView> views();

} // namespace core::hole_commands
