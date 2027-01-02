/**
 * @file
 * Where the parts of a circuit stand on the breadboards that HackCAD makes (R-ELEC-045 C1 to C4). The ways in which a part can stand
 * come from legs.h, the same that decides when a member puts a part down; of them each part takes the cheapest place, in a fixed
 * order, so that the same circuit always stands the same way.
 */
#pragma once

#include "core/electronics/breadboard_ground.h"
#include "core/electronics/netlist.h"
#include "core/model.h"

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace core::electronics::maker {

/** A part that the breadboard does not show, and why (C4). */
struct LeftOut {
    std::string part;
    std::string reason; ///< `no_legs`, `unknown`, `surface`, `off_grid`, `too_close`, `too_wide` or `no_room`.
    std::string text;
};

/** One way in which a part stands, for the column of its first leg. */
struct Stand {
    struct Leg {
        std::string pin;
        int row = 0, column = 0; ///< The column from that of the first leg.
    };
    std::vector<Leg> legs;
    double rotation = 0;
    std::vector<Square> bodies;               ///< From the hole of the first leg along the row, and from the middle of the board up.
    std::vector<std::pair<int, int>> covered; ///< Rows and columns of holes under them.
    bool ports_left = true;                   ///< Where something plugs in, if it does, is at the left.
};

/** A part that the breadboard is to show. */
struct Standing {
    const Part *part = nullptr;
    std::shared_ptr<const std::vector<Stand>> stands;
    std::map<std::string, int, std::less<>> nets; ///< By pin, the number of its net.
    bool two_rows = false, controller = false;
    bool bent = false; ///< Its two leads are bent to where the holes are.
};

/** The parts of the circuit that can stand on a breadboard. */
struct Standings {
    std::vector<Standing> parts;   ///< In the order of the circuit.
    std::vector<LeftOut> left_out;
    std::vector<int> pins;         ///< By net, how many of its pins are on those parts.
    int supply = NO_NET, ground = NO_NET; ///< The nets of the power rails (R-ELEC-003 C7).
};

Standings standings_of(const Model &model, const std::function<bool()> &stop);

/** Where one part went. */
struct Seat {
    std::size_t part = 0; ///< In Standings::parts.
    std::size_t stand = 0;
    int board = 1, column = 0;
};

/** Seats for all parts that find room; those that do not are added to `no_room` by number, or end the search when that is null. */
std::vector<Seat> seat_all(Ground &ground, const Standings &standings, std::vector<std::size_t> *no_room, const std::function<bool()> &stop);

} // namespace core::electronics::maker
