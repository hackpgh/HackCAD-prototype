/**
 * @file
 * The commands for the placings of an assembly (R-ASM-011): `add_placing`, `edit_placing` and `delete_placings`, and the same work as a
 * trial for the panel.
 */
#pragma once

#include "core/assembly/mate_commands.h"
#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"

#include <vector>

namespace assembly {

Tried add_placing(const core::Model &before, const json::Value &args);
Tried edit_placing(const core::Model &before, const json::Value &args);

std::vector<core::Command> placing_commands();

} // namespace assembly
