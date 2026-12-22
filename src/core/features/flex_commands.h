/**
 * @file
 * The module `flex` (R-FEAT-030 to R-FEAT-032): the commands `add_snap_fit`, `edit_snap_fit`, `add_living_hinge`,
 * `edit_living_hinge`, `add_spring` and `edit_spring`, and the view `print_feature_sizes`. They check only what is named; sizes are checked when the step is computed,
 * where a failure can say what would fit.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::flex_commands {

/** The commands of the module. */
std::vector<Command> commands();
/** The view `print_feature_sizes`: the printer's sizes that snap fits, hinges and springs take unless they are given. */
std::vector<NamedView> views();

} // namespace core::flex_commands
