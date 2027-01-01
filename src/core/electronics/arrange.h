/**
 * @file
 * Parts of a breadboard on a board of another size, in the arrangement they had (R-ELEC-017 C6, C7): centred, drawn together along an
 * axis only as far as the board asks for it, and what was not on the breadboard beside them.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** How far the parts stay inside the edge of the board, in mm (C6). */
inline constexpr double EDGE_ROOM = 2;

/** A part as the rectangle around its outline. */
struct Block {
    std::string part;
    kernel::Point2 at;        ///< Its spot on the breadboard; of one that was not there, nothing that counts.
    double rotation = 0;
    kernel::Point2 low, high; ///< Its corners from its spot, when it is turned that way.
};

struct Size {
    double width = 0, height = 0;
};

/** The blocks of the breadboard, then those beside them, with their places from the middle of the board; nothing when a board is too small for them. */
std::optional<std::vector<Block>> arrange(const std::vector<Block> &arranged, const std::vector<Block> &beside, Size board);

/** The smallest board, in whole mm, that arrange() finds places on; `apart` asks that no two blocks overlap that did not on the breadboard. */
Size least_board(const std::vector<Block> &arranged, const std::vector<Block> &beside, bool apart);

/** The board on which the arrangement keeps its distances, in whole mm. */
Size whole_board(const std::vector<Block> &arranged, const std::vector<Block> &beside);

} // namespace core::electronics
