/**
 * @file
 * The commands of the Text tool in a sketch (R-SKT-042).
 */
#pragma once

#include "core/commands.h"

#include <variant>

namespace core::sketch_commands {

/** Writes a line of text: its line with the rules for its height and the way it runs, and its outlines. */
std::variant<Applied, Refusal> add_sketch_text(const Model &before, const json::Value &args);

/** Changes the words, the font, the height, the side or the turn of a text; what is not given stays. */
std::variant<Applied, Refusal> edit_sketch_text(const Model &before, const json::Value &args);

/** Takes a text out, with its line and the rules on it. */
std::variant<Applied, Refusal> delete_sketch_text(const Model &before, const json::Value &args);

} // namespace core::sketch_commands
