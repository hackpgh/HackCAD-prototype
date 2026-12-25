/**
 * @file
 * How drawn shapes follow fixed geometry that moves: projected edges (projection.h) and reference overlays (overlays.h).
 */
#pragma once

#include "core/model.h"
#include "core/sketch/sketch.h"

#include <cstddef>
#include <memory>
#include <optional>

namespace core::attach {

/** Whether the rules name something that is projected or shown as a reference, so that they may have to move what is drawn. */
bool has_rules_on_projected(const sketch::Sketch &sketch);

/**
 * Lets what is drawn follow the projected geometry from where it was to where it is in `now`; nothing when the rules cannot.
 * A distance to a line has no side of its own, so the way there is gone in steps that are shorter than the distances: 5 mm
 * outside an edge stay outside it.
 */
std::optional<sketch::Sketch> follow(const sketch::Sketch &was, const sketch::Sketch &now);

/** Puts the sketch feature at place `i` of a part, with another drawing, in the place of the old one. */
void put_drawing(std::shared_ptr<const Part> &part, std::size_t i, const sketch::Sketch &drawing);

} // namespace core::attach
