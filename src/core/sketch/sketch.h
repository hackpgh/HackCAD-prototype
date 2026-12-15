/**
 * @file
 * A sketch as the document keeps it: entities with permanent IDs and the constraints between them (M-SKT-1, R-SKT-001).
 * Plain data, without the solver; `solver.h` solves it.
 */
#pragma once

#include "core/json.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {

/** The sorts of entity. */
enum class Kind { point, line, circle, arc, ellipse };

/**
 * How many numbers an entity of a kind has, in this order: a point x, y; a line x1, y1, x2, y2; a circle centre x, y and
 * radius; an arc centre x, y, radius, start and end angle, counter-clockwise from start to end; an ellipse centre x, y,
 * one focus x, y and the minor radius. Lengths in mm, angles in radians.
 */
std::size_t size_of(Kind kind);

/** `point`, `line`, `circle`, `arc` or `ellipse`. */
const char *name_of(Kind kind);

/** One piece of geometry. */
struct Entity {
    std::string id; ///< Given once and never changed, such as `line-3`.
    Kind kind = Kind::point;
    std::vector<double> numbers; ///< As size_of() says.
    bool construction = false;   ///< Helps to draw, but makes no edge.
    bool reference = false;      ///< Projected from elsewhere: it is never moved, and has no freedom.
};

/** Which part of an entity a constraint or a drag means. */
enum class Spot { whole, start, end, center };

/** An entity, or one of its points. */
struct Ref {
    std::string entity;
    Spot spot = Spot::whole;

    bool operator==(const Ref &) const = default;
};

/**
 * A rule. Types: `coincident`, `horizontal`, `vertical`, `parallel`, `perpendicular`, `tangent`, `equal`, `symmetric`,
 * `midpoint`, `concentric`, `collinear`, `on`, `lock`, and with a value `length`, `horizontal_distance`,
 * `vertical_distance`, `distance`, `radius`, `diameter`, `angle`, `overall_length`, `major_diameter` and
 * `minor_diameter`. The distances along an axis are signed: the second point less the first, or the end of a line less
 * its start. An angle is from the first line to the second, counter-clockwise. `symmetric` is about its line, or else
 * about the last of its three points. `overall_length` is from the far side of one arc to that of the other, the length
 * of a slot; the two diameters are the full axes of an ellipse.
 */
struct Constraint {
    std::string id;
    std::string type;
    std::vector<Ref> refs;
    std::optional<double> value; ///< Of the types with a value.
    std::vector<double> locked;  ///< Of `lock`: the numbers of what it holds, as they were when it was locked.
    bool driving = true;         ///< False for a dimension that only measures.
};

/** Entities and constraints. */
struct Sketch {
    std::vector<Entity> entities;
    std::vector<Constraint> constraints;

    /** The entity with an ID; null when there is none. */
    const Entity *find(std::string_view id) const;
};

/** What a reference stands for, as the constraint types accept it. */
enum class Shape { point, line, circle, arc, ellipse };

/** What a reference stands for; nothing when it names no entity, or a spot that the entity does not have. */
std::optional<Shape> shape_of(const Sketch &sketch, const Ref &ref);

/** Where a point is; nothing when the reference is no point. */
std::optional<std::array<double, 2>> position(const Sketch &sketch, const Ref &ref);

/** The numbers that a lock of a reference holds; nothing when the reference names nothing. */
std::optional<std::vector<double>> lockable(const Sketch &sketch, const Ref &ref);

/**
 * The ends at which two entities that have some are joined, also through a third one: an end of the first and an end of the
 * second. Nothing when they are not.
 */
std::optional<std::pair<Spot, Spot>> joint(const Sketch &sketch, const std::string &first, const std::string &second);

/** A lock of a reference where it is now. */
Constraint lock(const Sketch &sketch, std::string id, const Ref &ref);

/**
 * What makes a sketch impossible to solve: entities with a doubled ID or wrong numbers, or a constraint whose entity
 * types its type does not accept, such as `concentric: needs arcs or circles, got line, line` (R-SKT-001 C6).
 */
std::optional<std::string> problem(const Sketch &sketch);

/** The same for one constraint in a sketch. */
std::optional<std::string> problem(const Sketch &sketch, const Constraint &constraint);

/** As feature settings: `entities` and `constraints`. */
json::Object to_json(const Sketch &sketch);

/** Reads what to_json() gave; the reason when it cannot. */
std::variant<Sketch, std::string> from_json(const json::Object &params);

} // namespace sketch
