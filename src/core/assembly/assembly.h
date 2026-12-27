/**
 * @file
 * The module `assembly` (R-WOOD-011, R-WOOD-012): the views `test_fit`, with the gaps and overlaps between the parts of a project, and
 * `build_order`, with the order in which they go together and how far each moves away in the exploded view; and the commands `fix_fit`,
 * which resizes the part in a joint until it fits, and `set_build_order`. Nothing here moves a body of the model.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace assembly {

/** The table of the module. */
std::vector<core::Command> commands();
std::vector<core::NamedView> views();
std::vector<core::ApartView> apart_views();

} // namespace assembly
