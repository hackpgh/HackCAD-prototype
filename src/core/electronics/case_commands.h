/**
 * @file
 * Place from case (R-ELEC-029): the commands that tie a part on a board to an opening in the case, turn that round and end it, the
 * command that lets both follow after a rebuild, and the views `board_case` and `case_upkeep`.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::electronics {

std::vector<Command> case_commands();
/** In case_views.cpp. */
std::vector<NamedView> case_views();
std::vector<ApartView> case_apart_views();

} // namespace core::electronics
