/**
 * @file
 * The closed regions of a sketch, which are shaded and can be extruded (R-SKT-011).
 */
#pragma once

#include "core/sketch/curves.h"

#include <string>
#include <utility>
#include <vector>

namespace sketch {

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

/** Finds the regions between the entities that are neither points nor construction geometry; projected edges count too (R-SKT-026 C6). */
Regions regions(const Sketch &sketch);

/** Whether a point is inside a region, and in none of its holes. */
bool contains(const Region &region, Vec point);

} // namespace sketch
