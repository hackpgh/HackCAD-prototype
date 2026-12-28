/**
 * @file
 * The closed regions of a sketch, which are shaded and can be extruded (R-SKT-011).
 */
#pragma once

#include "core/artwork/outlines.h"
#include "core/sketch/curves.h"

#include <string>
#include <utility>
#include <vector>

namespace sketch {

/** A piece of an entity between two corners of a region, which the region runs along from `from` to `to`. */
struct Piece {
    std::string entity; ///< Its ID.
    Curve curve;        ///< The whole curve of the entity, or of the part of a spline that the piece is on.
    double from = 0, to = 0;
};

/** One smallest closed area. What lies inside it is a hole, and an area of its own. */
struct Region {
    /**
     * The entities around it, counter-clockwise, such as `line-1+line-2+~line-5`; `~` is before one that runs the other
     * way. Holes do not count, so the name stays when one is added. The same entities give the same name again.
     */
    std::string name;
    double area = 0; ///< In mm², without the holes.
    std::vector<std::string> entities; ///< IDs of the entities around it, and then of those around the holes.
    std::vector<std::vector<Vec>> outlines; ///< Corners to draw it with: the outline, and then the holes.
    std::vector<std::vector<Piece>> pieces = {}; ///< The same outlines piece by piece, as a solid is made from them.
    /**
     * Of a line of text: its letters where they lie, and no `pieces` (R-SKT-042 C1). A text is one region, named after its line, so that
     * what is made from it has all of its letters whatever they are (C6).
     */
    core::artwork::Shapes letters = {};
};

/** Where a closed outline crosses itself, so that it has no inside (R-SKT-011 C5). */
struct Crossing {
    Vec at;
    std::pair<std::string, std::string> entities;
};

/** What a sketch encloses. */
struct Regions {
    std::vector<Region> list;
    std::vector<Crossing> crossings;
};

/** Where the letters of a text lie; none when its line is gone or has no length. */
core::artwork::Shapes letters_of(const Sketch &sketch, const Text &text);

/** Finds the regions between the entities that are neither points nor construction geometry; projected edges count too (R-SKT-026 C6). Each text is one after them. */
Regions regions(const Sketch &sketch);

/**
 * The other regions with the same shape as one of them, turned or mirrored, to within 0.001 mm in their lengths and radii
 * (R-FEAT-004 C1), in the order of the list. Their holes must match too, wherever they lie.
 */
std::vector<std::string> matching(const Regions &regions, const std::string &name);

/** Whether a point is inside a region, and in none of its holes. */
bool contains(const Region &region, Vec point);

} // namespace sketch
