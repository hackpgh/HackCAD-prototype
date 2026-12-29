/**
 * @file
 * What a circuit board needs of a library part (R-ELEC-008 C4): its pins and ratings for the netlist, and its footprint on the
 * board, which is not the `footprint` that a part cuts into its host.
 *
 * In a file it is the member `electronic`: `prefix` (such as `R`), `pins` (`number`, `name`, `role`), `ratings` as the netlist
 * keeps them, `pads`, `outline` (the corners of the body seen from above, drawn on the silkscreen), `marks` (lines that show which
 * way round it goes), `holes` (drilled without copper: `at` and `size`), `height` above the board, `ports` (`name`, `at`,
 * `direction` outward, `width`, `height`), `edge` true for a connector whose first port belongs on the edge of a board, and `warm`
 * true for a part that gets warm; `leads` with the `shortest` and `longest` way between the holes of a part whose two leads are bent
 * by hand (R-ELEC-004 C4). A pad has the `pin` it belongs to, `at`, `size` along x and y, `shape` round, oval or rect, and
 * `hole`, two numbers, the same for a round hole and different for a slot; a surface pad has none. All in mm in the frame of the
 * part: seen from the side it is on, x to the right, y up.
 */
#pragma once

#include "core/electronics/netlist.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/refusal.h"

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace library {

/** The most pads, holes, marks or corners that a part may have on a board. */
inline constexpr std::size_t MOST_PADS = 1000;

/** A place of copper to which a pin is soldered. */
struct Pad {
    std::string pin; ///< The number of its pin; several pads may belong to one.
    kernel::Point2 at;
    double width = 0, height = 0;           ///< Along x and y.
    std::string shape = "round";            ///< `round`, `oval` (its ends half circles) or `rect`.
    double hole_width = 0, hole_height = 0; ///< The hole through it, the same for a round one; 0 for a surface pad.
};

/** A round hole without copper, as for a peg. */
struct Bore {
    kernel::Point2 at;
    double size = 0;
};

/** Where something plugs in: the middle of the opening on the outline of the part, and the way out. */
struct Port {
    std::string name;
    kernel::Point2 at, direction{0, -1};
    double width = 0, height = 0; ///< Of the opening.
};

/** How far apart the holes can be that the two leads of a part reach, in mm. */
struct Leads {
    double shortest = 0, longest = 0;
};

/** What the file says of a part as an electronic one. */
struct Electronic {
    std::string prefix;
    std::vector<core::electronics::Pin> pins;
    core::electronics::Ratings ratings;
    std::vector<Pad> pads;
    std::vector<Bore> holes;
    std::vector<kernel::Point2> outline;
    std::vector<std::vector<kernel::Point2>> marks;
    std::optional<double> height; ///< Nothing when nobody stated it (R-ELEC-011 C4).
    std::vector<Port> ports;
    bool at_edge = false; ///< A connector: near the edge of a board it turns outward and sits on it (R-ELEC-008 C6).
    bool warm = false;
    std::optional<Leads> leads; ///< Nothing for a part whose legs are stiff.
};

/** Reads the member `electronic` of a library file; refused with the fault named. */
std::variant<Electronic, core::Refusal> read_electronic(const json::Value &value);

} // namespace library
