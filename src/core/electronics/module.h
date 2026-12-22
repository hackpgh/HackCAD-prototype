/**
 * @file
 * The module `electronics` (A-ELEC-1, M-ELEC-1, M-ELEC-2): its commands, which keep the project's one netlist and its layouts
 * (commands.cpp), and its view `netlist` (views.cpp). Every change of the netlist is one command, which undo takes back whole
 * (R-ELEC-001 C8).
 */
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <vector>

namespace core::electronics {

/** The commands `add_layout`, `add_electronic_part`, `delete_electronic_part`, `add_net`, `add_to_net` and `connect_pins`. */
std::vector<Command> commands();

/** The view `netlist`. */
std::vector<NamedView> views();

/** The netlist as the view `netlist` gives it. */
json::Value read_netlist(const Model &model);

/** Whether the project is an electronics project: by its type, by a tool set added to it, or because it has a netlist. */
bool is_electronics(const Model &model);

} // namespace core::electronics
