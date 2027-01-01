/**
 * @file
 * Closed lines from loose pieces, as a drawing in another program has them: in any order and direction, and with ends that do not
 * quite meet (R-ELEC-020 C1). In mm.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** One piece of a drawing. */
struct LoosePiece {
    kernel::Curve curve;
    std::string key; ///< Its identifier there; empty for none.
    int line = 0;    ///< Of the file; 0 for none.
};

/** Pieces that were put in order, each starting where the one before ends. */
struct Chain {
    kernel::Outline line;
    std::vector<std::string> keys; ///< Of each piece.
    int from = 0;                  ///< The line of the file of its first piece.
};

struct Chains {
    std::vector<Chain> closed;
    std::vector<Chain> open; ///< Those whose two ends meet nothing.
};

/** Joins pieces whose ends are at most `apart` from each other. A piece that is there twice counts once; one shorter than that is left out. */
Chains chains_of(const std::vector<LoosePiece> &pieces, double apart = 0.01);

/** Where two rings of points cross or touch, or one does itself; then both are the same. */
struct RingCrossing {
    std::size_t a = 0, b = 0;
    kernel::Point2 at;
};

/** The first crossing of each two rings. Nothing when there is too much to compare in a reasonable time. */
std::optional<std::vector<RingCrossing>> crossings_of(const std::vector<std::vector<kernel::Point2>> &rings);

} // namespace core::electronics
