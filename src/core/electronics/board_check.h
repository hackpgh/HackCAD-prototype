/**
 * @file
 * The design check of a milled board (R-ELEC-010 C4 to C6): what is too close, too thin, outside or on top of each other, with what
 * was measured and what is needed, and the connections that are still open.
 */
#pragma once

#include "core/electronics/copper.h"
#include "core/electronics/layout.h"
#include "core/model.h"

#include <functional>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::electronics {

/** One fault. */
struct Finding {
    /**
     * `clearance`, `trace_width`, `hole_to_edge`, `hole_to_hole`, `beyond_outline`, `parts_overlap`, `keep_out`, `hole_in_copper` (a
     * hole without copper through a trace, a via or a pad) or `no_copper` (surface pads on a side that has no copper).
     */
    std::string kind;
    kernel::Point2 at;
    std::vector<std::string> items; ///< IDs of traces, vias, holes and areas, pins such as `U1.D9`, or designators.
    std::vector<std::string> nets;  ///< IDs of the nets that meet, for a clearance.
    std::optional<double> measured, required; ///< In mm, where there is something to measure.
};

/** What the check found. */
struct Checked {
    std::vector<Finding> errors;
    std::vector<Airwire> unrouted; ///< Counted on their own (C6).
};

/** Checks a board; refused when it has no outline. `stop` ends it early, with what was found until then. */
std::variant<Checked, Refusal> check_board(const Model &model, const Layout &layout, const std::function<bool()> &stop = {});

} // namespace core::electronics
