/**
 * @file
 * Makes a breadboard layout of the circuit (R-ELEC-045): the smallest breadboards on which the parts find room, the parts in holes
 * and the wires that the circuit needs. What a breadboard cannot hold is named with the reason. The result is an ordinary layout: it
 * is kept, it can be changed like any other, and it does not follow the board.
 */
#pragma once

#include "core/electronics/breadboard_place.h"
#include "core/electronics/layout.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace core::electronics {

struct MadeBreadboard {
    std::string problem; ///< Why there is none; empty when there is one.
    Layout layout;       ///< Without an ID.
    std::vector<maker::LeftOut> left_out; ///< In the order of the circuit (C4).
    std::size_t unmade = 0;   ///< Connections that found no way.
    std::size_t flexible = 0; ///< Connections on one board that only a flexible wire makes.
};

/**
 * Makes it from the netlist alone; `stop` is asked now and then whether nobody waits any more. The last one is remembered, so that the
 * command that keeps it takes no time after the view has shown what it will be.
 */
MadeBreadboard make_breadboard(const Model &model, const std::function<bool()> &stop);

/** The newest breadboard of a project; null when it has none (C6). */
const Layout *breadboard_of(const Model &model);

} // namespace core::electronics
