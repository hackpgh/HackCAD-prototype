/**
 * @file
 * The module `patterns` (R-FEAT-018 to R-FEAT-020, R-FEAT-035): the commands `add_pattern`, `edit_pattern`, `add_mirror`,
 * `edit_mirror`, `add_combine`, `edit_combine` and `add_idler_end`, and the view `idler_offer`, which says whether a mirrored
 * copy can be made an idler end.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace core::pattern_commands {

/** The commands of the module. */
std::vector<Command> commands();

/** The views of the module: `idler_offer`. */
std::vector<NamedView> views();

} // namespace core::pattern_commands
