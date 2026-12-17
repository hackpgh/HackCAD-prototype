/**
 * @file
 * The corners of a closed shape for the shell (R-SKT-034 to R-SKT-036): the command `set_corners`, the view `sketch_corners`,
 * and the corners kept in shape while other changes are made.
 */
#pragma once

#include "core/commands.h"
#include "core/session.h"
#include "core/sketch/sketch.h"
#include "core/units.h"

#include <functional>
#include <optional>
#include <variant>

namespace core {

/** Rounds a size in mm down to the smallest step that a project shows. */
std::function<double(double)> corner_step(const Display &display);

} // namespace core

namespace core::sketch_commands {

/** The command `set_corners`: one change of the corners of a shape, which is one step to undo. */
std::variant<Applied, Refusal> set_corners(const Model &before, const json::Value &args);

/**
 * What a change makes of a sketch with corners set (R-SKT-036 C5): when the corners are in the way, the change is made to the
 * sketch with sharp corners, and they are built again, each group as large as asked where that fits and else as large as fits.
 */
std::variant<sketch::Sketch, Refusal> with_corners(const sketch::Sketch &was,
                                                   const std::function<std::variant<sketch::Sketch, Refusal>(const sketch::Sketch &)> &change,
                                                   std::variant<sketch::Sketch, Refusal> made, const std::function<double(double)> &step);

/**
 * A sketch whose dimensions have new values from their formulas: the groups of corners whose dimension changed take the new
 * size, and the corners are built again. Nothing when the sketch has no corners set or they cannot be built.
 */
std::optional<sketch::Sketch> resized_corners(const sketch::Sketch &sketch, const std::function<double(double)> &step);

} // namespace core::sketch_commands

namespace core::sketch_views {

/** The view `sketch_corners`: the corners and groups of the shape of an entity, and whether a size would fit. */
json::Value read_corners(const Session &session, const json::Value &args);

} // namespace core::sketch_views
