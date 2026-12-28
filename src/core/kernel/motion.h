/**
 * @file
 * Copies of shapes at other places, turned or mirrored, for patterns and mirrors (R-FEAT-018, R-FEAT-019), with what their
 * faces were; the holes of a body by their axes (R-FEAT-020); shapes kept as text (R-FEAT-019 C5). No Open CASCADE here.
 */
#pragma once

#include "core/kernel/history.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace kernel {

/** A rigid motion, or a mirror: a point p goes to turn · p + shift. `turn` is by rows. */
struct Motion {
    std::array<double, 9> turn{1, 0, 0, 0, 1, 0, 0, 0, 1};
    Vec3 shift;
};

/** Moves by a distance. */
Motion shifted(const Vec3 &by);
/** Turns about an axis, counter-clockwise looking against its direction. */
Motion turned(const Axis &axis, double degrees);
/** Mirrors about the plane through a point with a normal. */
Motion mirrored(const Vec3 &origin, const Vec3 &normal);
/** First one motion, then another. */
Motion then(const Motion &first, const Motion &second);
/** Where a point goes. */
Vec3 applied(const Motion &motion, const Vec3 &point);
/** Where a direction goes. */
Vec3 turned_by(const Motion &motion, const Vec3 &direction);

/** A copy of a shape after a motion. Each face comes from the face of operand 0 that it is a copy of. */
Result<Made> placed(const Shape &shape, const Motion &motion);

/** Shapes side by side in one, as they are, none joined: face n of shape k comes from From{face, k, n}. None makes an empty shape. */
Result<Made> gathered(const std::vector<Shape> &shapes);

/** How many solids a shape has. */
std::size_t solid_count(const Shape &shape);
/** Each solid of a shape on its own, in their order. */
std::vector<Shape> solids(const Shape &shape);

/** A shape as text, to be kept in a file; its faces keep their numbers when it is read back. */
Result<std::string> shape_text(const Shape &shape);
/** A shape from shape_text(). */
Result<Shape> shape_from_text(const std::string &text);

/** A round hole of a body: its axis from where it starts to where it ends, and its diameter. */
struct Bore {
    Vec3 start;
    Vec3 direction; ///< Of length 1.
    double length = 0;
    double diameter = 0;
};
/** The round holes of a body: its cylindrical faces with the material outside, those of one axis and diameter as one. */
Result<std::vector<Bore>> bores(const Shape &shape);

/** A place on a path and the way it runs there. */
struct Spot {
    Vec3 point;
    Vec3 tangent; ///< Of length 1.
};
/**
 * Places evenly along a path from its start, the first at the start: an open path has the last at its end, a closed one
 * divides its length by the count.
 */
Result<std::vector<Spot>> spots_along(const Path &path, std::size_t count);

} // namespace kernel
