/**
 * @file
 * The shapes that a member sees in a sketch: a rectangle is one thing, and not four lines. What is free is said of them
 * (R-SKT-021), the arrows show how they move as a whole (R-SKT-020) and Lock position holds them (R-SKT-022).
 */
#pragma once

#include "core/sketch/sketch.h"
#include "core/sketch/words.h"

#include <string>
#include <vector>

namespace sketch {

/** One shape with what helps to draw it, such as the centre point of a rectangle. */
struct Figure {
    enum class Form { rectangle, outline, single };
    Form form = Form::single;
    std::string name;                  ///< Such as `Rectangle 1`, `Circle 2` or `Shape 1`.
    std::vector<std::string> entities; ///< All of it, in the order of the sketch.
    std::vector<std::string> edges;    ///< What is seen of it: without helpers, unless it has nothing else.
    std::vector<std::string> sides;    ///< Of a rectangle: the top, bottom, left and right edge.
    Ref anchor;                        ///< The point that stands for its place: its centre, or its lowest point and of those the left one.
    bool is_centred = false;           ///< Whether the anchor is a centre.
};

/**
 * The shapes of a sketch, in the order of their first entities: rectangles; lines, arcs and splines that are joined end to end;
 * and each other entity by itself. Every entity is in one, but projected geometry, which is in none.
 */
std::vector<Figure> figures(const Sketch &sketch, const Words &words = english());

} // namespace sketch
