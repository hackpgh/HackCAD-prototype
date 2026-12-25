/**
 * @file
 * The outline of what a view sees of a body, and the edges inside it (R-LIB-018 C2, C3): from the pieces that the kernel gives to
 * one stroke for each line, circle, arc, ellipse or other curve.
 */
#pragma once

#include "core/kernel/hidden_lines.h"
#include "core/sketch/curves.h"
#include "core/sketch/sketch.h"

#include <optional>
#include <string>
#include <vector>

namespace library {

/** A line, circle, arc, ellipse or spline of an outline, with the numbers of a sketch entity of its kind; a spline has points. */
struct Stroke {
    sketch::Kind kind = sketch::Kind::line;
    std::vector<double> numbers;
    std::vector<sketch::Vec> through = {}; ///< Of a spline; the first again at the end when it is closed.
};

/** What a side shows. */
struct Strokes {
    std::vector<Stroke> outer; ///< Closed: nothing outside it belongs to the body, and holes do not count.
    std::vector<Stroke> inner; ///< The visible edges inside, each once; without those where faces meet smoothly.
};

/** The outline of seen edges, which must include the smooth ones; nothing when they enclose nothing, or no more than a hair. */
std::optional<Strokes> strokes_of(const std::vector<kernel::SeenEdge> &edges);

/** A sketch with a stroke in it as an entity, and the ID it got; the points of a spline are entities of their own. */
std::string add_stroke(sketch::Sketch &sketch, const Stroke &stroke);

} // namespace library
