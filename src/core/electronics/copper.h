/**
 * @file
 * The copper of a milled board and what it joins (R-ELEC-010 C1, C3): pads, vias and traces of one net that touch are connected.
 * What the netlist connects and the copper does not is an airwire.
 */
#pragma once

#include "core/electronics/flat.h"
#include "core/electronics/layout.h"
#include "core/electronics/placed.h"
#include "core/model.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** One piece of copper: a pad, a via or a trace. */
struct Copper {
    enum class Kind { pad, via, trace };
    Kind kind = Kind::pad;
    std::string item;  ///< `trace-4`, `via-2`, or the pin, such as `U1.D9`; `J1.1` is a pad of a jumper, of the kind via.
    std::string part;  ///< Of a pad: the designator; of a pad of a jumper: the jumper.
    std::string net;   ///< The ID of its net; empty for the pad of a pin that is on none.
    bool top = false, bottom = false; ///< The layers it is on.
    std::vector<Flat> shapes; ///< One; for a trace, one for each straight piece.
};

/** The straight pieces of a trace, as wide as it is. */
std::vector<Flat> pieces_of(const Trace &trace);

/** All copper of a board, parts first. A surface pad on the top of a board with copper on the bottom only has none. */
std::vector<Copper> copper_of(const Layout &layout, const std::vector<PlacedPart> &parts);

/** What copper an end of a trace lies on. */
struct Under {
    bool any = false;
    std::string net = {}; ///< Empty for a pin that is on no net.
    std::string pin = {}; ///< Of a pad.
};
/** The copper under a point on one layer; where several nets meet, that of the wanted net. */
Under under(const std::vector<Copper> &copper, kernel::Point2 at, bool top, const std::string &wanted);

/** Whether two pieces of copper are of one net; a pin that is on none is a net of its own. */
bool same_net(const Copper &a, const Copper &b);
/** Whether they share a layer. */
bool same_layer(const Copper &a, const Copper &b);
/** How far they are apart, 0 when they touch, and where. */
struct Gap {
    double distance = 0;
    kernel::Point2 at;
};
Gap gap_between(const Copper &a, const Copper &b);

/** The places of two pieces of copper in a list. */
struct Couple {
    std::size_t first = 0, second = 0;
};
/** Those that share a layer and whose boxes are less than `by` apart; found by a sweep, so that a large board stays quick. */
std::vector<Couple> couples_within(const std::vector<Copper> &copper, double by);

/** A connection of the netlist that the board does not make yet. */
struct Airwire {
    std::string net, from, to; ///< The ID of the net and two of its pins.
    std::optional<kernel::Point2> start, end; ///< Nothing when a part is not on the board.
};
/** Copper that joins what the circuit keeps apart (R-ELEC-014 C5); `one` and `other` are the names of nets, or of a pin that is on none. */
struct ExtraCopper {
    std::string item; ///< The trace that joins them, else the via, else a pad.
    kernel::Point2 at;
    std::string one, other;
    bool nets = false; ///< Both are nets, which makes it a short.
};
/** What a board does not make and what it makes too much. */
struct Differences {
    std::vector<Airwire> open;
    std::vector<ExtraCopper> extras;
};
/** By what touches, whatever net the copper was drawn for. */
Differences differences(const Model &model, const std::vector<PlacedPart> &parts, const std::vector<Copper> &copper);

} // namespace core::electronics
