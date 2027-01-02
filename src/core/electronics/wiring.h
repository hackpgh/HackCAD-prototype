/**
 * @file
 * What the wires, solder bridges and cuts of a proto board make of the holes, beside the circuit that it should be (R-ELEC-006,
 * R-ELEC-007): which groups are one conductor, the connections that are made and those still open, and what is joined on the board but
 * not in the circuit. The circuit is the truth (A-ELEC-1 K1): nothing here changes it.
 */
#pragma once

#include "core/electronics/holes.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/kernel/kernel.h"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::electronics {

/** A pin in a hole, or a hole of a power rail that carries a net. */
struct Terminal {
    std::string pin;  ///< Such as `U1.D2`; empty for a rail.
    std::string rail; ///< One of rails_of(); empty for a pin.
    std::string hole;
    kernel::Point2 at;
    std::size_t group = 0; ///< In Wiring::bare.
    std::string net;       ///< The ID; empty for a pin on none.

    [[nodiscard]] const std::string &what() const { return pin.empty() ? rail : pin; }
};

/** A connection that the circuit has and the board needs a wire for. */
struct Connection {
    std::string net;
    Terminal from, to;
    bool made = false;
};

/** Something that joins what the circuit does not (SCR-ELEC-01 S4). */
struct Extra {
    enum class Kind { wire, bridge, holes } kind = Kind::wire;
    std::size_t place = 0; ///< In the list of wires or bridges.
    std::string hole;      ///< Where to show it.
    std::string one, other; ///< What it joins: the names of two nets, or a pin that is on no net.
    bool nets = false;     ///< Whether both are nets.
};

struct Wiring {
    Holes bare;                         ///< The holes with the cuts but without the bridges.
    std::vector<std::size_t> island;    ///< By group of `bare`: groups with the same number are one conductor.
    std::vector<Terminal> terminals;
    std::vector<std::string> nets;      ///< By wire, the ID of the net on it now; empty for none.
    std::vector<Connection> connections; ///< In the order of the nets; in a net those made, then the open ones from the shortest (R-ELEC-007 C3).
    std::vector<Extra> extras;

    /** The conductor a hole is on; none for a hole the board does not have. */
    [[nodiscard]] std::optional<std::size_t> island_of(std::string_view hole) const;
    /** What is on a conductor. */
    [[nodiscard]] Side side_of(std::size_t conductor) const;
};

Wiring wiring_of(const Netlist *netlist, const Layout &layout);

/** What is in the holes, such as `a leg of R1` or `a wire`, so that nothing else can go in; without a part, and without wires below. */
std::map<std::string, std::string, std::less<>> taken_holes(const Layout &layout, std::string_view but_part = {});

/** The length of a flat wire in inches, in steps of a tenth, rounded up (R-ELEC-006 C2); nothing when a hole is not there. */
std::optional<double> flat_length(const Wire &wire, const Holes &holes);

/** The colour of the wires on a net (R-ELEC-006 C5): `red`, `black`, one that stays with the net, or `grey` without a net. */
std::string wire_colour(const Net *net);

} // namespace core::electronics
