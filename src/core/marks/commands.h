/**
 * @file
 * The module `marks` (R-MACH-006, R-DRW-011 C1): the commands `mark_machined` and `unmark_machined` for the faces that will be
 * machined, `set_datum` and `remove_datum` for the faces that are datums, and the view `machined_faces`, which lists all of them.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::marks {

std::vector<Command> commands();
std::vector<NamedView> views();
std::vector<ApartView> apart_views();

} // namespace core::marks
