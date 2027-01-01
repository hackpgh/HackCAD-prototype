// Jumpers of a milled board: where a trace cannot pass, a wire on the side of the parts joins two pads (R-ELEC-018).
#pragma once

#include "core/electronics/board.h"
#include "core/electronics/copper.h"
#include "core/electronics/flat.h"
#include "core/electronics/netlist.h"
#include "core/json.h"
#include "core/library/part.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace core {
struct Model;
}

namespace core::electronics {

/** The hole and ring of copper of a new jumper pad, unless the machine says another (C1). */
inline constexpr double JUMPER_DRILL = 0.9, JUMPER_SIZE = 2;
/** The holes are a multiple of 0.1 in apart, so that a bent wire fits, and at most 2 in (C3, C4). */
inline constexpr double JUMPER_STEP = 2.54;
inline constexpr int MOST_JUMPER_STEPS = 20;
/** How far the wire stays above the board (C11). */
inline constexpr double JUMPER_ABOVE = 1;

double length_of(const Jumper &jumper);
/** Its length as the nearest step of 0.1 in. */
int steps_of(const Jumper &jumper);

/** The vias of a board and the two pads of each jumper (`J1.1`, `J1.2`): every hole with a ring of copper that is not of a part. */
std::vector<Via> rings_of(const Board &board);

/** The two pads of each jumper in a list of copper, which its wire joins. */
std::vector<std::pair<std::size_t, std::size_t>> wired_pads(const std::vector<Copper> &copper);

/** The jumper with a designator, also when asked for one of its pads; or nothing. */
const Jumper *jumper_named(const Board &board, const std::string &item);

/** The library part of a 0 ohm resistor, and whether its leads reach over a length (C6). */
const library::Electronic &resistor_part();
bool spans_resistor(double length);

/** What its wire or resistor covers of the board. */
Flat wire_of(const Jumper &jumper);
/** Whether the wires lie on the top: unless all parts are on the bottom. */
bool wires_on_top(const Layout &layout);

/** The jumpers of a board for the view `board`; the copper says the net of one that was made for a net that is gone. */
json::Value jumpers_json(const Model &model, const Layout &layout, const std::vector<Copper> &copper);

/** Gives each jumper of a changed board its body in the project, and takes away those of jumpers that are gone. */
void follow_jumpers(Model &model, const Layout &before, const Layout &after);

/** `J1`, `J2`: the first that neither a part of the circuit nor a jumper of any board has; `prefix` is `R` for a resistor. */
std::string free_jumper(const Model &model, const std::string &prefix);
/** As free_designator(), but past the jumpers of every board too. */
std::string free_for_part(const Model &model, const Netlist &netlist, const std::string &prefix);

} // namespace core::electronics
