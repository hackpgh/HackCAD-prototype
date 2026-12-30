/**
 * @file
 * The holes of a proto board and what joins them (R-ELEC-003 C1 to C4, R-ELEC-005): where each hole is, and the groups of holes that
 * the board itself makes one conductor, with solder bridges added and cut strips taken apart. Wires join nothing here (R-ELEC-005
 * C1): what they connect is worked out from the groups by whoever asks.
 *
 * Seen from above with column 1 at the left. On breadboards row `a` is at the bottom and `j` at the top, as on the boards that are
 * sold; the other way round the board would be a mirror image, and a chip put in by its hole names would be the wrong way over. The
 * rows of a perfboard and a stripboard carry no print, so `a` is at the top there. A hole is named by its row and column, `a18`; a
 * hole of a power rail by its rail and its number along it: `+3` and `-3` at the top, `bottom+3` and `bottom-3` at the bottom.
 */
#pragma once

#include "core/electronics/layout.h"
#include "core/kernel/kernel.h"

#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::electronics {

/** Between two holes next to each other, in mm: 0.1 in. */
inline constexpr double PITCH = 2.54;

/** The most columns or rows a member can give a proto board (R-ELEC-003 C5). */
inline constexpr int MOST_PROTO = 100;

/** The power rails, as a layout and a hole name them, from the top of the board to the bottom. */
inline constexpr std::array<std::string_view, 4> RAILS{"-", "+", "bottom-", "bottom+"};

/** The name of a row, from 0: `a` to `z`, then `aa`. */
std::string row_name(int row);

/** Holes in a line that the board makes one conductor: half a column, a rail, a strip or a single pad. */
struct Run {
    std::string kind; ///< `column`, `rail`, `strip` or `pad`.
    std::string rail; ///< Of a rail: one of RAILS.
    int column = 0, last_column = 0;
    std::string row, last_row;
};

struct Hole {
    std::string name;
    kernel::Point2 at; ///< In mm from the middle of the board, y up.
    std::size_t group = 0;
};

/** The holes that are joined (R-ELEC-005 C1): one run, or several with solder bridges between them. */
struct Joined {
    std::vector<Run> runs;
    std::vector<std::size_t> holes; ///< Places in Holes::all.
};

/** A proto board as holes. */
struct Holes {
    double width = 0, height = 0; ///< Of the board, in mm.
    std::vector<Hole> all;
    std::vector<Joined> joined;
    std::map<std::string, std::size_t, std::less<>> places; ///< By name.

    [[nodiscard]] const Hole *named(std::string_view name) const;
    /** The hole nearest to a point, when it is within `reach`. */
    [[nodiscard]] const Hole *nearest(kernel::Point2 at, double reach) const;
};

/** Whether boards of a type have a gap in the middle and power rails. */
bool has_gap(std::string_view type);
bool has_rails(std::string_view type);

/** Whether boards of a type have pads below that are soldered: all but breadboards (R-ELEC-006 C9). */
bool has_underside(std::string_view type);

/** The holes of a proto board; none for a milled board, or one from a file with more columns or rows than MOST_PROTO. */
Holes holes_of(const Layout &layout);

/** The rail a hole is on, one of RAILS; empty for any other hole. */
std::string rail_of(std::string_view hole);

} // namespace core::electronics
