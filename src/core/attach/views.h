/**
 * @file
 * Sketches and what they lie on: the views `sketch` and `sketch_face` of hc_query() (R-SKT-005 to R-SKT-007).
 */
#pragma once

#include "core/queries.h"
#include "core/session.h"

#include <vector>

namespace core::attach {

/** The views of the module `attach`: `sketch`, `sketch_face`, `sketch_projection`, `repair`, `named_features`, `feature_edges` and `sketch_faces`. */
std::vector<NamedView> views();

/** The view `sketch`: one sketch, with the plane it lies on now. */
json::Value read_sketch(const Session &session, const json::Value &args);

/** The view `sketch_face`: whether a sketch can start on a face, and what to offer instead. */
json::Value read_sketch_face(const Session &session, const json::Value &args);

/** The view `sketch_projection`: what an edge or a face of a body becomes in a sketch, or why it cannot (R-SKT-026). */
json::Value read_projection(const Session &session, const json::Value &args);

} // namespace core::attach
