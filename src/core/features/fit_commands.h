/**
 * @file
 * The module `fits` (R-FEAT-023 to R-FEAT-025): the commands `add_socket` and `edit_socket`, a pocket shaped by a part;
 * `add_fit_test`, a part of five test pieces around a gap; `save_fit`, which keeps the gap that fitted; `set_machine`, the
 * machine of a machining project; and the view `fit`, which the Fit panel shows.
 */
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/queries.h"

#include <vector>

namespace core {
class Session;
}

namespace core::fit_commands {

/** The commands of the module. */
std::vector<Command> commands();

/** The views of the module: `fit`. */
std::vector<NamedView> views();

/**
 * The view `fit` (SCR-MODEL-09): for the body `holds` and the fit `fit` in the part `part`, the size of the part, the gap and
 * where it comes from, the size of the opening and how it is worked out, the four fits with theirs, and how many places use
 * the fit; `problem` says why there is none.
 */
json::Value read_fit(const Session &session, const json::Value &args);

} // namespace core::fit_commands
