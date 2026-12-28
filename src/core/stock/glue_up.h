/**
 * @file
 * A panel glued up from boards (R-WOOD-010): the commands `add_glue_up` and `edit_glue_up`, the view `glue_ups` with the boards of
 * every panel, which a cut list reads, and `glue_up_preview`, which works a command out before it is done. The panel is one body;
 * its boards are only numbers. How many there are and how wide is in core/eval/model_stock.h.
 */
#pragma once

#include "core/commands.h"
#include "core/eval/plan.h"
#include "core/queries.h"

#include <vector>

namespace stock {

/** add_glue_up and edit_glue_up. */
std::vector<core::Command> glue_up_commands();

/** The type of its step. */
inline constexpr const char *GLUE_UP = "glue_up";
/** The widths of the boards of a body so wide: those of its step, or, for a piece that was made narrower, as few of one width as the piece needs (C5). */
std::vector<double> boards_in(const eval::Body &body, const eval::Step &step, double width);

/** The views `glue_ups` and `glue_up_preview`. */
std::vector<core::NamedView> glue_up_views();
std::vector<core::ApartView> glue_up_apart_views();

} // namespace stock
