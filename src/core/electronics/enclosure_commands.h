/**
 * @file
 * The commands `add_board_enclosure` and `edit_board_enclosure`, and the view `board_enclosure_preview` (R-ELEC-026, R-ELEC-027).
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::electronics {

std::vector<Command> enclosure_commands();
std::vector<NamedView> enclosure_views();
std::vector<ApartView> enclosure_apart_views();

} // namespace core::electronics
