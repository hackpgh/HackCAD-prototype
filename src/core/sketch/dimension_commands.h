/**
 * @file
 * The dimensions of a sketch for the shell: the commands that move a label and that measure the same in another way, and what the
 * Dimension tool would add (R-SKT-028 to R-SKT-031).
 */
#pragma once

#include "core/commands.h"
#include "core/session.h"
#include "core/sketch/sketch.h"

#include <variant>

namespace core::sketch_commands {

/** The command `place_label`: puts the label of a dimension in another place; nothing else changes. */
std::variant<Applied, Refusal> place_label(const Model &before, const json::Value &args);

/**
 * The command `restate_rule`: another angle at the same lines, or the radius instead of the diameter. The dimension keeps its ID,
 * the value is the one that the geometry has, and a formula is turned into the one that gives it, so that nothing moves.
 */
std::variant<Applied, Refusal> restate_rule(const Model &before, const json::Value &args);

} // namespace core::sketch_commands

namespace core::sketch_views {

/** The view `sketch_dimension`: what the tool would add for these picks, or the hint that says what to pick. */
json::Value read_dimension(const Session &session, const json::Value &args);

/** Where each dimension of a sketch measures and what its label says; the part `dimensions` of the view `sketch`. */
json::Value dimensions_of(const Model &model, const Feature &feature, const sketch::Sketch &sketch);

/** What else the value of an angle could be: the part `flips` of a row of the view `sketch_rules`. */
json::Value flips_of(const sketch::Sketch &sketch, const sketch::Constraint &rule);

} // namespace core::sketch_views
