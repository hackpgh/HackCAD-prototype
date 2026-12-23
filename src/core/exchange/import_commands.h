/**
 * @file
 * The commands that bring in what a file has and that move a reference (R-XCH-006 C3, R-XCH-008 C5), and the view `imports`.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <optional>
#include <vector>

namespace core::exchange {

/** Why twelve numbers are not a turn and a shift that keep sizes (`import_place`); nothing when they are. */
std::optional<Refusal> not_a_place(const json::Value &at);

/** The table of the module `exchange`: `import` and `move_reference`. */
std::vector<Command> commands();

/** The view `imports`: the bodies that came from files. */
json::Value read_imports(const Session &session, const json::Value &args);

} // namespace core::exchange
