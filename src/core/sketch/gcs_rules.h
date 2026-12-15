/**
 * @file
 * Rules that PlaneGCS does not have in the form that solver.cpp needs. For solver.cpp only: PlaneGCS's types stay in these
 * two (A-SOLV-1 K4).
 */
#pragma once

#include <Sketcher/App/planegcs/GCS.h>

#include <array>
#include <optional>

namespace sketch::gcs {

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

/** The distance of the centres with both radii, which is the length of a slot. */
GCS::Constraint *overall_length(const GCS::Circle &a, const GCS::Circle &b, double *value);

/** The long axis of an ellipse, whose focus and short half axis are kept. */
GCS::Constraint *major_diameter(const GCS::Ellipse &ellipse, double *value);

} // namespace sketch::gcs
