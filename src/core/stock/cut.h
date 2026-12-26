/**
 * @file
 * Parts cut from a stock (R-WOOD-003, R-WOOD-004): the commands `add_stock_cut`, which makes a part with its stock and its first
 * step, the rectangle, in one, and `edit_stock_cut`, and the view `stock_cuts` with the finished size of each part and the way its
 * grain runs. A cut list, a sheet layout and plans read that view. The step itself is in core/eval/model_stock.h.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace stock {

/** add_stock_cut and edit_stock_cut. */
std::vector<core::Command> cut_commands();

/** The view `stock_cuts`. */
std::vector<core::NamedView> cut_views();

/** `view:stock_cuts` in the schema: the bodies that start with a stock_cut, in history order. */
json::Value read_cuts(const core::Session &session, const json::Value &args);

} // namespace stock
