/**
 * @file
 * The cables of a netlist (R-ELEC-037 C1) in the project file, and the commands that make and change them.
 */
#pragma once

#include "core/document.h"
#include "core/electronics/netlist.h"
#include "core/json.h"

#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

json::Value cables_json(const std::vector<Cable> &cables);
/** What cannot be read is left empty; cables_problem() finds it. */
std::vector<Cable> cables_of(const json::Value *list);
/** Why cables cannot be, as a sentence; nothing when they can. */
std::optional<std::string> cables_problem(const std::vector<Cable> &cables);

/** `add_cable`, `edit_cable` and `delete_cable`. */
std::vector<Command> cable_commands();

} // namespace core::electronics
