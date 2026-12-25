/**
 * @file
 * Reference overlays in the model (R-SKT-041): where the sketch that an overlay shows lies, seen from the sketch that shows it, and
 * keeping the two together when either of them changes. What an overlay is made of is in sketch/overlay.h.
 */
#pragma once

#include "core/model.h"
#include "core/sketch/overlay.h"
#include "core/sketch/sketch.h"

#include <string>
#include <variant>

namespace core::attach {

/** Where the plane of a sketch is seen on the plane of another one, square to that. Both are in the model. */
sketch::Affine seen_from(const Model &model, const std::string &source, const std::string &open);

/** To be called after every command, in the place of follow_sources(): projected edges and overlays follow what they show. */
void follow_all(const Model &before, Model &after);

/** To be called with a project that was just opened: marks the overlays whose sketch is not there. */
void mark_lost_overlays(Model &model);

/** Fills in what the sketches of the overlays are called; lost ones keep what they have. */
void name_overlays(const Model &model, sketch::Sketch &sketch);

/**
 * A sketch that was moved as a whole, with its overlays back where they were before, since they lie where their sketches do; the
 * reason when the rules on them do not allow the move.
 */
std::variant<sketch::Sketch, std::string> with_overlays_held(const sketch::Sketch &was, const sketch::Sketch &moved, bool mirrored);

} // namespace core::attach
