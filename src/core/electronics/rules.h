/**
 * @file
 * The width of traces and the clearance between copper that a bit can mill (R-ELEC-009).
 */
#pragma once

#include "core/electronics/board.h"

#include <optional>
#include <string>

namespace core::electronics {

/** The rules of a board, in mm. */
struct Rules {
    double cut = 0; ///< How wide the bit cuts at its depth (C1); 0 without a bit.
    double least_width = 0, least_clearance = 0; ///< What the bit can still make (C2, C3).
    double width = 0;     ///< Of a new trace: typed, or as the bit gives it.
    double clearance = 0; ///< Between copper of different nets.
    bool checked = false; ///< Whether they stand on a bit (C6).
};

/** How wide a bit cuts at its depth: its tip and its slopes, or its diameter (C1). */
double cut_width(const Bit &bit);

/** The rules of a board now; a typed value that the bit can no longer make gives way to the smallest one (C4). */
Rules rules_of(const Board &board);

/** Why a bit cannot be used; nothing when it can. */
std::optional<std::string> bit_problem(const Bit &bit);

} // namespace core::electronics
