/**
 * @file
 * Splines: a smooth curve through points that are entities of their own (R-SKT-012). The solver moves the points; the curve
 * follows from them, so it has no numbers and no constraints beyond the ones at its points and its direction at the ends.
 */
#pragma once

#include "core/sketch/curves.h"

#include <string>
#include <variant>
#include <vector>

namespace sketch {

/**
 * The curves of an entity that is no point: one, or of a spline one from each point to the next. A spline is a cubic one over
 * the length from point to point, so that its curvature has no step; at an end it has none, unless a `tangent` constraint
 * gives its direction there. A closed one goes on smoothly where it ends.
 */
std::vector<Curve> curves_of(const Sketch &sketch, const Entity &entity);

} // namespace sketch
