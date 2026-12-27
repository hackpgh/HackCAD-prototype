/**
 * @file
 * What a constraint becomes in PlaneGCS (add_rules), with the rules that PlaneGCS does not have in the form that a sketch
 * needs. For gcs_model.* only: PlaneGCS's types stay in these files and solver.cpp (A-SOLV-1 K4).
 */
#pragma once

#include "core/sketch/sketch.h"

#include <Sketcher/App/planegcs/GCS.h>

#include <array>
#include <optional>

namespace sketch::gcs {

class Model;

/**
 * Adds the rules of one driving constraint to `model`, all with `tag` (its place in the sketch plus 1, or below 0 for a
 * wish). The one place where a constraint type is translated: a type it does not know throws std::logic_error, since
 * problem() has refused such a sketch before a Model is built.
 */
void add_rules(Model &model, const Constraint &c, int tag);

/** Which side of a line a point is on: true on the left, seen from start to end. */
bool left_of(const GCS::Line &line, const GCS::Point &point);

/**
 * A circle or arc that touches a line. With `joined`, the place where the two are joined: there the distance from the line
 * to the centre is as large as it can be, so that a rule about the distance would not say which way to go; the direction
 * at the joint does.
 */
GCS::Constraint *tangent(GCS::Line &line, GCS::Circle &circle, std::optional<GCS::Point> joined);
/** Two circles or arcs that touch, likewise. */
GCS::Constraint *tangent(GCS::Circle &a, GCS::Circle &b, std::optional<GCS::Point> joined);

/** `middle` in the middle between two points: one rule along x and one along y. */
std::array<GCS::Constraint *, 2> halfway(const GCS::Point &a, const GCS::Point &b, const GCS::Point &middle);

/** The length along an arc, from its start to its end. */
GCS::Constraint *arc_length(const GCS::Arc &arc, double *value);

/** The distance of the centres with both radii, which is the length of a slot. */
GCS::Constraint *overall_length(const GCS::Circle &a, const GCS::Circle &b, double *value);

/** The long axis of an ellipse, whose focus and short half axis are kept. */
GCS::Constraint *major_diameter(const GCS::Ellipse &ellipse, double *value);

/** How far a point is to the left of a line that runs on at both ends; below 0 on its right. */
GCS::Constraint *to_left(const GCS::Line &line, const GCS::Point &point, double *value);

/** Twice the distance of a point from a centre line, on the side of it where the point was drawn (R-WOOD-013 C2). */
GCS::Constraint *across_the_axis(const GCS::Line &axis, const GCS::Point &point, double *value);

/**
 * Two points with nothing between them along a line: what joins them is square to it. They may be the same point, which
 * PlaneGCS's own rule cannot start from.
 */
GCS::Constraint *across(const GCS::Line &line, const GCS::Point &a, const GCS::Point &b);

/** Two angles that point the same way, whole turns apart or not. */
GCS::Constraint *same_way(double *a, double *b);

/** Two angles that a line mirrors into each other. */
GCS::Constraint *mirrored_way(double *a, double *b, const GCS::Line &line);

} // namespace sketch::gcs
