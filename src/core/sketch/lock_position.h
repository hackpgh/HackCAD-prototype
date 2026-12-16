/**
 * @file
 * Lock position (R-SKT-022): puts shapes in place where they are, and leaves their sizes free.
 */
#pragma once

#include "core/sketch/sketch.h"
#include "core/sketch/words.h"

#include <string>
#include <variant>
#include <vector>

namespace sketch {

/**
 * Adds the rules that hold the shapes of some items where they are: of each the place of its anchor, and the way it points
 * when it could still turn. Only what is missing is added, so that no rule repeats another. With a projected item among them
 * the shapes are held from that, and otherwise from the sketch's origin. Without any item of a shape it means every shape.
 * Nothing moves. The reason, for the member, when there is nothing to hold.
 */
std::variant<Sketch, std::string> lock_position(const Sketch &sketch, const std::vector<Ref> &items, const Words &words = english());

} // namespace sketch
