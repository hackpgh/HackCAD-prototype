/**
 * @file
 * The layout of parts on sheets (R-WOOD-018, A-WOOD-1 P3): rectangles on as few sheets as it finds, so that a table saw can cut them
 * free, each cut from one side of what is left to the other. It tries many orders and keeps the best; the same parts always give
 * the same layout. X runs along the length of the sheet, which is the way of its grain, Y across it, both in mm from one corner.
 */
#pragma once

#include "core/stock/cut_list.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace stock {

/** A rectangle to place. */
struct Panel {
    double length = 0, width = 0; ///< In mm; the length runs along the sheet unless it is turned.
    bool may_turn = false;        ///< By 90 degrees (C2).
};
/** Where a panel lies. */
struct Placed {
    std::size_t panel = 0; ///< Its place in the list.
    double x = 0, y = 0;
    double along = 0, across = 0; ///< Its size as it lies.
    bool turned = false;
};
/** A saw cut, through the middle of its kerf. */
struct SawCut {
    double x1 = 0, y1 = 0, x2 = 0, y2 = 0;
};
struct Sheet {
    std::vector<Placed> panels;
    std::vector<SawCut> cuts; ///< In an order in which they can be made.
};
struct Packed {
    std::vector<Sheet> sheets;
    std::vector<std::size_t> too_large; ///< Panels that do not fit an empty sheet (C6).
};
/** Places panels on sheets of one size; nothing when `stop` said so. */
std::optional<Packed> packed(const std::vector<Panel> &panels, double length, double width, double kerf, const std::function<bool()> &stop = {});

/** The sheets of one stock. */
struct StockSheets {
    std::shared_ptr<const core::Source> stock;
    std::vector<Piece> pieces;
    Packed layout;
};
/** The layout of all pieces that are made from sheets; nothing when it was stopped. */
std::optional<std::vector<StockSheets>> sheet_layout(const Pieces &pieces, const CutSettings &settings, const std::function<bool()> &stop = {});

/** `view:sheet_layout` in the schema. */
json::Value read_sheet_layout(const core::Model &model, const json::Value &args, const std::function<bool()> &stop);

} // namespace stock
