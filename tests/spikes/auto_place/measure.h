// What the spike counts on a placement (R-ELEC-019 C3), worked out here and not by the board or its design check.
#pragma once

#include "spikes/auto_place/bench.h"

#include <cstddef>
#include <vector>

namespace auto_place {

// How close copper of two nets may come, and how far parts stay from the edge (R-ELEC-040 C5), in mm.
inline constexpr double CLEARANCE = 0.4, EDGE = 2;

struct Wire {
    int net = 0;
    Point2 from, to;
};

// The shortest set of straight lines that joins the pads of each net: one less than its pads.
std::vector<Wire> airwires(const Bench &bench, const Places &places);
double length(const std::vector<Wire> &wires);
// Pairs of lines of two nets that cross inside both, not only touch.
std::size_t crossings(const std::vector<Wire> &wires);

struct Count {
    double length = 0;
    std::size_t crossings = 0;
    std::size_t overlaps = 0; // Pairs of parts whose outlines share an area.
    std::size_t clashes = 0;  // Pairs of which a pad is under the other part, or too close to a pad of it.
    std::size_t outside = 0;  // Free parts less than 2 mm inside the edge.
    std::size_t moved = 0;    // Fixed parts that are not where they were.
    double inside = 0;        // How far the free connector or switch that is farthest from the edge is from where it could be, in mm.
};
Count count(const Bench &bench, const Places &places);

} // namespace auto_place
