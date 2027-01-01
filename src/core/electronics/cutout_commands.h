/**
 * @file
 * The commands `add_board_cutouts` and `edit_board_cutouts`, and the view `board_cutouts_preview` (R-ELEC-027 C2, R-ELEC-028).
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::electronics {

std::vector<Command> cutout_commands();
std::vector<NamedView> cutout_views();
std::vector<ApartView> cutout_apart_views();

} // namespace core::electronics
