/**
 * @file
 * A layout of the circuit as the document keeps it (M-ELEC-2): a breadboard, perfboard, stripboard, bus-pattern board or milled
 * board with where parts sit and the wires, bridges and cuts on it. It names the project's netlist and holds no connections of its
 * own (M-ELEC-2 I1). Where the holes of a proto board are is in holes.h, how parts go into them in legs.h; what only a milled board has
 * is in board.h, and what the wires make of the holes in wiring.h.
 */
#pragma once

#include "core/electronics/case_link.h"
#include "core/electronics/board.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/refusal.h"

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {

/** The most layouts, and things on one layout, a file may have. */
inline constexpr std::size_t MOST_LAYOUTS = 100, MOST_ON_LAYOUT = 100000, MOST_HOLES = 1000;

/** Where a part sits on a milled board (R-ELEC-008 C3, C5): the middle of its footprint, from the middle of the board. */
struct Spot {
    kernel::Point2 at;
    bool top = true;              ///< On the side it is seen on; else on the other, mirrored left to right.
    std::optional<double> height; ///< Above the board, as the member typed it (R-ELEC-011 C6).
};

/** A part on a layout: the hole of each of its pins, or its spot on a milled board. */
struct Placement {
    std::string part; ///< Its designator.
    std::vector<std::pair<std::string, std::string>> holes; ///< Pin number and hole, such as `a12`, in the order of its pins.
    double rotation = 0; ///< In degrees, counter-clockwise seen from above.
    json::Object unknown = {};
    std::optional<Spot> spot = {}; ///< On a milled board only.
    std::vector<CaseLink> case_links = {}; ///< The openings in the case that it is tied to; on a milled board only.
};

/** A wire from hole to hole (M-ELEC-2 F7). */
struct Wire {
    std::string from, to;           ///< Holes.
    std::vector<std::string> bends; ///< The holes it bends over, in order.
    std::string style;              ///< `flat` or `flexible`.
    std::string colour;             ///< Such as `red`.
    std::string net;                ///< The ID of the net it was drawn on; empty for none. What it is on now is in wiring.h.
    bool below = false;             ///< On the underside of the board (R-ELEC-006 C9).
    json::Object unknown = {};
};

/** A solder bridge between two holes of a perfboard (M-ELEC-2 F8). */
struct Bridge {
    std::string from, to;
    json::Object unknown = {};
};

/** One layout (M-ELEC-2). */
struct Layout {
    std::string id;      ///< Such as `layout-1`.
    std::string type;    ///< `breadboard-full`, `breadboard-half`, `breadboard-mini`, `perfboard`, `stripboard`, `buspattern` or `milled`.
    std::string netlist; ///< The ID of the project's netlist (A-ELEC-1 K1).
    int columns = 0, rows = 0;       ///< Holes of a proto board; 0 for a milled board.
    double width = 0, height = 0;    ///< Of a milled board, in mm; 0 for a proto board.
    std::vector<Placement> placements;
    std::vector<Wire> wires;
    std::vector<Bridge> bridges;
    std::vector<std::string> cuts; ///< Holes where a strip of a stripboard is cut (M-ELEC-2 F9).
    std::map<std::string, std::string, std::less<>> rails = {}; ///< The ID of the net on each power rail that has one, by its name (holes.h).
    json::Object unknown = {};
    Board board = {}; ///< Of a milled board only.
    int boards = 1;   ///< Full breadboards beside one another that this layout is made of (R-ELEC-045 C2).
};

/** The size of a proto board of a type whose size is fixed, as columns and rows of its main field; nothing for other types. */
std::optional<std::pair<int, int>> fixed_size(std::string_view type);

/** The most full breadboards one layout is made of. */
inline constexpr int MOST_BOARDS = 4;

/** What people call a layout of a type, such as `Half breadboard`. */
std::string type_name(std::string_view type);

/** The same for one layout; of several boards, `2 full breadboards`. */
std::string layout_name(const Layout &layout);

/** Whether a type is a proto board, which counts holes, rather than a milled board, which has a size in mm. */
bool is_proto_board(std::string_view type);

/** The layout as the document writes it: `layout` in the schema. */
json::Value to_json(const Layout &layout);

/** Reads what to_json() gave, which the schema has checked already; refuses more than the limits above. */
std::variant<Layout, Refusal> layout_of(const json::Value &value);

} // namespace core::electronics
