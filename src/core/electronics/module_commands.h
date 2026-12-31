/**
 * @file
 * The commands `add_mounting_plate`, `edit_mounting_plate` (R-ELEC-024), `add_reference_board` and `edit_reference_board`
 * (R-ELEC-025), and the views `modules`, `mounting_plate_preview` and `reference_board_preview`.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::electronics {

std::vector<Command> module_commands();
std::vector<NamedView> module_views();
std::vector<ApartView> module_apart_views();

} // namespace core::electronics
