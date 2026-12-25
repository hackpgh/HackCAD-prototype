/**
 * @file
 * The commands and the view of a sketch that is dropped on another one (R-SKT-040, R-SKT-041).
 */
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/session.h"

#include <vector>

namespace core::attach {

/** `add_from_sketch`, `show_overlay`, `place_overlay`, `hide_overlay`, `remove_overlay` and `copy_overlay`. */
std::vector<Command> overlay_commands();

/**
 * The view `sketch_overlay`: what a sketch looks like in the open one in either way, `add` as it would be copied and `reference` as
 * it would be shown, with the reason `refused` when it cannot be shown (R-SKT-040 C3).
 */
json::Value read_overlay(const Session &session, const json::Value &args);

} // namespace core::attach
