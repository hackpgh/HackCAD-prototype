/**
 * @file
 * What the shell reads of a sketch besides its geometry: the shape that is being drawn, the closed regions, and how much
 * is still free.
 */
#pragma once

#include "core/session.h"
#include "core/sketch/sketch.h"

namespace core::sketch_views {

/** The view `sketch_shape`: what `draw_shape` would add with the same arguments, without adding it. */
json::Value read_shape(const Session &session, const json::Value &args);

/** The view `sketch_state`: whether something can still move. It takes long in a large sketch, so it is not in `sketch`. */
json::Value read_state(const Session &session, const json::Value &args);

/** The facts about a sketch that are worked out from its geometry: `regions` and `crossings` of the view `sketch`. */
json::Object facts_of(const sketch::Sketch &sketch);

} // namespace core::sketch_views
