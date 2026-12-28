/**
 * @file
 * The module `plans` (R-WOOD-019, DLG-WOOD-03): a set of printed plans, worked out from the model each time and never kept. The project
 * keeps only the paper, the order of the sheets and those left out, which the command `set_plan_set` changes; the view `plan_set`
 * gives the choice and the pages, drawn in mm on paper.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace plans {

/** The table of the module. */
std::vector<core::Command> commands();
std::vector<core::NamedView> views();
std::vector<core::ApartView> apart_views();

} // namespace plans
