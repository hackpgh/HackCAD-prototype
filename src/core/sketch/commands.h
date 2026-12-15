/**
 * @file
 * The commands that change what is in a sketch (R-SKT-003, R-SKT-008 to R-SKT-014), and reading what they name.
 */
#pragma once

#include "core/commands.h"
#include "core/sketch/edit.h"
#include "core/sketch/shapes.h"

#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::sketch_commands {

/** A command type by name. */
using Command = std::pair<const char *, std::variant<Applied, Refusal> (*)(const Model &, const json::Value &)>;

/** drag_sketch, draw_shape, edit_sketch and set_construction. */
std::vector<Command> commands();

/** The sketch with an ID; the refusal when there is none, or it cannot be read. */
std::variant<sketch::Sketch, Refusal> read(const Model &model, const std::string &id);

/** What `draw_shape` and the view `sketch_shape` are to draw, from their arguments, which follow the schema. */
std::variant<sketch::Request, Refusal> request_of(const json::Value &args);

/** What `edit_sketch` and the view `sketch_edit` are to change, likewise. */
std::variant<sketch::Ask, Refusal> ask_of(const json::Value &args);

} // namespace core::sketch_commands
