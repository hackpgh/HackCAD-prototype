/**
 * @file
 * A polygon keeps its number of sides and width (R-SKT-052): the polygon that entities belong to, kept by the sketch or found
 * from its shape, and the same polygon with another number of sides; the command `set_polygon_sides` and the view
 * `sketch_polygon`.
 */
#pragma once

#include "core/commands.h"
#include "core/session.h"
#include "core/sketch/sketch.h"

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace sketch {

/** What a number of sides outside 3 to 64, or not whole, is refused with (R-SKT-052 C7). */
inline constexpr const char *POLYGON_SIDES = "A polygon has 3 to 64 sides";

/** A polygon that entities belong to. */
struct FoundPolygon {
    Polygon polygon;
    bool kept = false; ///< Whether the sketch keeps it; false for one found from its shape (C9).
};

/**
 * The polygon that all these entities belong to, its sides or its construction circle: one the sketch keeps, or else a closed
 * chain of equal lines, each from the end of the one before, with every corner on one construction circle (C9). Nothing when
 * they are not all of one polygon.
 */
std::optional<FoundPolygon> polygon_of(const Sketch &sketch, const std::vector<std::string> &entities);

/** A polygon with another number of sides, and how many rules went with the sides that were removed. */
struct Resided {
    Sketch sketch;
    std::size_t removed = 0;
};

/**
 * The polygon redrawn with `sides` sides around its centre, with its circle and its first corner at the same angle (C4); rules on
 * the sides that are gone go too (C5), and the sketch keeps the polygon from now on. The reason when it cannot be made.
 */
std::variant<Resided, std::string> with_sides(const Sketch &sketch, const FoundPolygon &found, double sides);

} // namespace sketch

namespace core::sketch_commands {

/** The command `set_polygon_sides`: another number of sides for a polygon, one step to undo. */
std::variant<Applied, Refusal> set_polygon_sides(const Model &before, const json::Value &args);

} // namespace core::sketch_commands

namespace core::sketch_views {

/** The view `sketch_polygon`: the polygon that selected entities belong to, with its number of sides, its width and its angle. */
json::Value read_polygon(const Session &session, const json::Value &args);

} // namespace core::sketch_views
