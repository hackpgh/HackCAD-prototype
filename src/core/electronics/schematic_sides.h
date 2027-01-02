/**
 * @file
 * How a schematic is laid out round its controller (R-ELEC-046 C1, C2): which part that is, which parts are left of it because they
 * drive it and which right because it drives them, and on which side of its box each pin is.
 */
#pragma once

#include "core/electronics/schematic_place.h"
#include "core/electronics/schematic_symbols.h"
#include "core/library/electronic.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace core::electronics::schematic {

/** A circuit as places in lists, for what asks often. */
struct Circuit {
    const Netlist *netlist = nullptr;
    std::vector<std::vector<std::size_t>> net_of;                 ///< By part and pin; NO_NET for a pin on none.
    std::vector<std::vector<PinPlace>> pins;                      ///< By net.
    std::vector<std::shared_ptr<const library::Electronic>> looks; ///< By part; null for one that the library does not know.
};

struct Sides {
    std::size_t controller = NO_PART; ///< The first of the netlist.
    std::vector<int> side;            ///< By part: -1 left of the controller, 1 right of it, 0 anywhere.
    std::vector<BoxSides> boxes;      ///< By part.
};

/** What a part is to the circuit, by its symbol or else by what its pins want of a controller. */
Sides sides_of(const Circuit &circuit);

/** The parts so that each follows one that it is connected to, from the controller outward. */
std::vector<std::size_t> outward(const Circuit &circuit, std::size_t controller);

} // namespace core::electronics::schematic
