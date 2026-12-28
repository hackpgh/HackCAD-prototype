/**
 * @file
 * The lumber order (R-WOOD-017, A-WOOD-1 P4): what to buy for the pieces of a cut list, by stock. Rough lumber is bought in board feet
 * with a share for waste, thin rough stock by the piece, boards that are sold in one size by the length and sheets by the sheet.
 */
#pragma once

#include "core/stock/cut_list.h"
#include "core/stock/sheet_layout.h"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace stock {

/** What is bought of a stock. */
enum class Buy { feet, pieces, lengths, sheets };

/** A piece to buy as it is, larger than its part (R-WOOD-017 C5). */
struct Blank {
    std::size_t count = 0;
    double width = 0, length = 0; ///< In mm.
};

/** One line of the order. */
struct Bought {
    std::shared_ptr<const core::Source> stock;
    Buy buy = Buy::feet;
    std::size_t parts = 0;
    std::size_t count = 0; ///< Whole board feet, pieces, lengths or sheets.
    double net = 0;        ///< Board feet of the parts in rough size; of the lengths for boards; 0 for others.
    double exact = 0;      ///< Of rough lumber, `net` with its waste, before it is rounded.
    std::vector<Blank> blanks = {};
    std::vector<std::string> too_large = {}; ///< The names of parts that the stock cannot give.
};

/** The order; the sheets as sheet_layout() counts them. What it gives after it was stopped is not to be used. */
std::vector<Bought> lumber_order(const Pieces &pieces, const CutSettings &settings, const std::function<bool()> &stop = {});

/** The board feet of one rough board for a piece (C1, C2). */
double rough_feet(const Piece &piece);

/** How many boards of a length give all the parts, with a saw cut between two of them. The longest part is placed first. */
std::size_t lengths_for(std::vector<double> parts, double length, double kerf);

/** `view:lumber_order` in the schema. */
json::Value read_lumber_order(const core::Model &model, const json::Value &args, const std::function<bool()> &stop);

} // namespace stock
