/**
 * @file
 * The commands of the Pattern tool in a sketch, and what the panel and the view show of a pattern (R-SKT-014).
 */
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"
#include "core/sketch/sketch.h"

#include <string>
#include <variant>

namespace core::sketch_commands {

/** Repeats shapes in a line, in a grid or around a centre. What is not given has a value to start with. */
std::variant<Applied, Refusal> add_sketch_pattern(const Model &before, const json::Value &args);

/** Changes how a pattern repeats; what is not given stays. */
std::variant<Applied, Refusal> change_sketch_pattern(const Model &before, const json::Value &args);

/** Makes the copies in one place of a pattern, or all of them, ordinary shapes. */
std::variant<Applied, Refusal> break_pattern_link(const Model &before, const json::Value &args);

/** Takes a pattern with its copies away; the originals stay. */
std::variant<Applied, Refusal> delete_sketch_pattern(const Model &before, const json::Value &args);

} // namespace core::sketch_commands

namespace core::sketch_views {

/** The patterns of a sketch for the view `sketch`: their fields as typed, their copies and the label with its place. */
json::Array patterns_of(const Model &model, const Feature &feature, const std::string &part, const sketch::Sketch &sketch);

} // namespace core::sketch_views
