// Connects a placed board with what HackCAD has (R-ELEC-019 C3): Route assist net by net, then jumpers for what is left.
#pragma once

#include "spikes/auto_place/bench.h"

#include "core/model.h"

#include <cstddef>

namespace auto_place {

struct Connected {
    std::size_t connections = 0;
    std::size_t first = 0;   // Made while no jumper was there. Route assist makes all of a net or nothing of it.
    std::size_t jumpers = 0; // Put in for the nets that were left, which Route assist then tried again.
    std::size_t open = 0;    // Left in the end.
    std::size_t faults = 0;  // Of the design check.
    core::Model model;       // With the traces and jumpers.

    std::size_t without() const { return connections - jumpers - open; } // Connections that are made in copper alone.
};

// Nets in the order of R-ELEC-041 C2: supply and ground, then the others from the shortest airwire to the longest.
Connected connect(const core::Model &model, const Bench &bench, const Places &places);

} // namespace auto_place
