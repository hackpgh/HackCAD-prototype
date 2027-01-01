/**
 * @file
 * The outline of a board of KiCad (R-ELEC-020 C1): which of the closed lines on the layer Edge.Cuts is the board, which are cut-outs and
 * which are holes. In mm, y up, in any frame.
 */
#pragma once

#include "core/electronics/linked.h"
#include "core/electronics/loops.h"
#include "core/refusal.h"

#include <variant>
#include <vector>

namespace core::electronics {

struct OutlineFound {
    LinkedRim outer; ///< All run counter-clockwise; the names of their pieces are empty.
    std::vector<LinkedRim> cut_outs;
    std::vector<LinkedHole> holes; ///< Circles inside the outline.
    std::vector<LeftOut> left_out; ///< Lines that are not closed, or lie where they mean nothing.
};

/** Refused when nothing closed is there that can be the board; the reason names the place of the gap. */
std::variant<OutlineFound, Refusal> outline_of(const std::vector<LoosePiece> &pieces);

} // namespace core::electronics
