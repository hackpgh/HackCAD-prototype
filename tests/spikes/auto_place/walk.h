// Follows the finished copper from pad to pad and compares what it joins with the netlist (R-ELEC-019). It works out the places of the
// pads and all distances here, and asks neither the router nor the design check.
#pragma once

#include "core/model.h"

#include <cstddef>

namespace auto_place {

struct Walked {
    std::size_t joined = 0;  // Connections that the copper and the jumpers make: of each net its pins, less the groups they are in.
    std::size_t shorts = 0;  // Groups of copper that hold pins of two nets.
    std::size_t close = 0;   // Pairs of copper of two nets that are nearer than the clearance.
    std::size_t outside = 0; // Traces that leave the board.
};
// Of the last layout of a model; `clearance` in mm.
Walked walk(const core::Model &model, double clearance);

} // namespace auto_place
