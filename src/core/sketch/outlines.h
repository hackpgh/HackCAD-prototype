/**
 * @file
 * The rectangles of a sketch: four edges in a square arrangement, with or without arcs between them. The names of the edges
 * (words.h) and the shapes of a sketch (figures.h) number them in the same order.
 */
#pragma once

#include "core/sketch/sketch.h"

#include <map>
#include <string>
#include <vector>

namespace sketch {

/** Sets of names that grow together. */
class Sets {
  public:
    /** The name that stands for the set of `one`. */
    std::string root(const std::string &one) const;
    /** Makes one set of two; the name of the second one's stays. */
    void join(const std::string &a, const std::string &b);

  private:
    std::map<std::string, std::string> above_;
};

/** An entity on a walk around an outline. */
struct Step {
    const Entity *entity;
    bool turned; ///< Walked from its end to its start.
};

/** Four edges in a square arrangement. The entities are those of the sketch that was asked. */
struct Rectangle {
    std::vector<Step> outline; ///< In the order of the walk; it begins with an edge.
    const Entity *top, *bottom, *left, *right;

    /** `top`, `bottom`, `left` or `right`. */
    const char *side_of(const Entity *edge) const { return edge == top ? "top" : edge == bottom ? "bottom" : edge == left ? "left" : "right"; }
    /** Whether a corner is rounded. */
    bool is_rounded() const { return outline.size() > 4; }
};

/** The rectangles of a sketch, in the order of their first edges. No edge is in two of them. */
std::vector<Rectangle> rectangles(const Sketch &sketch);

} // namespace sketch
