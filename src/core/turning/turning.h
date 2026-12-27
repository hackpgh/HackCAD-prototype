/**
 * @file
 * The module `turning` (R-WOOD-013, R-WOOD-014): the commands `start_turning`, which adds the sketch of a half profile on a plane
 * through the axis of a square blank, and `add_turning` and `edit_turning`, which turn the blank to it; the view `turning` with what is
 * wrong with a profile and where its diameters are; and the view `turning_template`, a drawing of the part at full size in pages.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace turning {

/** The table of the module. */
std::vector<core::Command> commands();
std::vector<core::NamedView> views();
std::vector<core::ApartView> apart_views();

} // namespace turning
