/**
 * @file
 * The wires of the breadboards that HackCAD makes (R-ELEC-045 C1 to C3): flat ones along the rows and across them, which bend over
 * holes, pass no part and use no hole twice, and flexible ones from one board to the next.
 */
#pragma once

#include "core/electronics/breadboard_ground.h"
#include "core/electronics/breadboard_place.h"
#include "core/electronics/netlist.h"

#include <functional>

namespace core::electronics::maker {

/** How a try goes about the wires. */
struct WiringOrder {
    bool bottom_rails = true; ///< The rails at the bottom carry the supply and the ground too, where that saves long wires.
    bool rails_first = false; ///< The wires to the rails come before those between parts.
};

/** What a try came to. */
struct Wired {
    std::size_t flexible = 0; ///< Connections on one board that no flat wire could make, so that a flexible one does.
    std::size_t open = 0;     ///< Connections that nothing makes.
};

/** Adds to `ground.layout` the nets on its rails and the wires that join every net. */
Wired wire_all(Ground &ground, const Standings &standings, const Netlist &netlist, const WiringOrder &order, const std::function<bool()> &stop);

} // namespace core::electronics::maker
