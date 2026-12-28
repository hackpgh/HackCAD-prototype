/**
 * @file
 * What the shell reads of a sketch besides its geometry: the shape that is being drawn, the closed regions, and how much
 * is still free.
 */
#pragma once

#include "core/queries.h"
#include "core/session.h"
#include "core/sketch/sketch.h"

#include <string>
#include <vector>

namespace core::sketch_views {

/**
 * The views of the module `sketch`: `sketch_shape`, `sketch_edit`, `sketch_state`, `sketch_rules`, `sketch_fits`, `sketch_rule`,
 * `sketch_clash`, `sketch_clash_ways`, `sketch_dimension` and `sketch_corners`.
 */
std::vector<NamedView> views();

/** The views that can be read beside the window, on a copy of the model: `sketch_clash` and `sketch_clash_ways` (#177). */
std::vector<ApartView> apart_views();

/** The view `sketch_shape`: what `draw_shape` would add with the same arguments, without adding it. */
json::Value read_shape(const Session &session, const json::Value &args);

/** The view `sketch_edit`: what `edit_sketch` would make with the same arguments, without doing it. */
json::Value read_edit(const Session &session, const json::Value &args);

/**
 * Entities as they are written in the document, and of every spline also `outline`, points to draw it with. `names` are the
 * ones that are wanted; all of them when it is null.
 */
json::Value drawn(const sketch::Sketch &sketch, const std::vector<std::string> *names);

/** The view `sketch_state`: whether something can still move. It takes long in a large sketch, so it is not in `sketch`. */
json::Value read_state(const Session &session, const json::Value &args);

/** The view `sketch_rules`: the rules in words, and the name and state of every entity. It takes as long. */
json::Value read_rules(const Session &session, const json::Value &args);

/** The view `sketch_fits`: the rules that some items can be given. */
json::Value read_fits(const Session &session, const json::Value &args);

/** The view `sketch_rule`: what `add_rule` would make with the same arguments, without doing it. */
json::Value read_rule(const Session &session, const json::Value &args);

/**
 * The view `sketch_clash`: which rules a new one or a new size fights with, and the first way out with what it would make (R-SKT-023,
 * R-SKT-024); `more` when there may be others.
 */
json::Value read_clash(const Session &session, const json::Value &args);

/** The view `sketch_clash_ways`: the same with all the ways out, which in a large sketch takes seconds; read it apart. */
json::Value read_clash_ways(const Session &session, const json::Value &args);

/** The facts about a sketch that are worked out from its geometry: `regions`, `crossings` and `dimensions` of the view `sketch`. */
json::Object facts_of(const Model &model, const Feature &feature, const sketch::Sketch &sketch);

/** The lines of text of a sketch as the view `sketch` gives them: what the member typed, without the outlines, which are regions. */
json::Array texts_of(const Model &model, const Feature &feature, const std::string &part, const sketch::Sketch &sketch);

} // namespace core::sketch_views
