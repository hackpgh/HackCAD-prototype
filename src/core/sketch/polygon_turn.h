/**
 * @file
 * The angle of a polygon (R-SKT-058): the direction from its centre to its first corner, what holds it, and the polygon turned
 * about its centre; the command `turn_polygon`.
 */
#pragma once

#include "core/commands.h"
#include "core/sketch/polygons.h"
#include "core/sketch/sketch.h"
#include "core/sketch/words.h"

#include <optional>
#include <string>
#include <variant>

namespace sketch {

/** The angle of the first corner of a polygon about its centre, counter-clockwise from the x axis: from 0 to less than a full turn (C1). */
double angle_of(const Sketch &sketch, const Polygon &polygon);

/** The size that holds the angle of a polygon (C3); null when there is none. */
const Constraint *angle_rule(const Sketch &sketch, const Polygon &polygon);

/**
 * What sets the direction of a polygon besides that size, in the words of the list of rules (C5): the rule without which it could
 * turn, or those rules together when no single one does it. Empty when it can turn.
 */
std::string held_by(const Sketch &sketch, const Polygon &polygon, const Length &length);

/** A polygon at another angle. */
struct Turned {
    Sketch sketch;
    std::string rule; ///< The ID of the size that holds the angle; empty when it is free.
};

/**
 * The polygon turned about its centre, with its centre, width and number of sides as they are: to an angle, which a size of the
 * sketch holds from now on (C2, C3); or without one by half the angle between two corners, where a free angle stays free (C4).
 * The reason when its rules do not allow it (C6).
 */
std::variant<Turned, std::string> turned(const Sketch &sketch, const FoundPolygon &found, std::optional<double> angle, const Length &length);

/**
 * Turns a polygon to what the size of its angle is to become, before the sketch is solved for that size, so that the polygon keeps
 * its place and shape. Does nothing for any other rule.
 */
void lead(Sketch &sketch, const Constraint &rule);

} // namespace sketch

namespace core::sketch_commands {

/** The command `turn_polygon`: another angle for a polygon, one step to undo. */
std::variant<Applied, Refusal> turn_polygon(const Model &before, const json::Value &args);

} // namespace core::sketch_commands
