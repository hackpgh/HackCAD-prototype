/**
 * @file
 * What a proto board connects as nets of the circuit, before its parts go onto another board (R-ELEC-017 C2, C3): holes that are joined
 * and wires that the circuit does not have yet, and the power rails, which get a name.
 */
#pragma once

#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/model.h"
#include "core/refusal.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** A rail whose net has no name, and nothing that gives it one: the member is asked (C3). */
struct NamelessRail {
    std::string rail; ///< One of rails_of().
    std::vector<std::string> pins;
};

/** The names that a member typed, by rail. */
using RailNames = std::map<std::string, std::string, std::less<>>;

/**
 * Joins in `netlist` what the layout joins. A rail with a ground pin becomes `GND`, one with supply pins of one voltage that voltage; for
 * any other without a name in `typed` the list `nameless` gets an entry. Refused when the board joins two nets that both have a name.
 */
std::optional<Refusal> take_connections(Model &model, Netlist &netlist, const Layout &layout, const RailNames &typed, std::vector<NamelessRail> &nameless);

} // namespace core::electronics
