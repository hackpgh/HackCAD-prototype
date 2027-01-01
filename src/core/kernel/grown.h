/**
 * @file
 * A flat outline made larger or smaller all round, as the walls of a case follow the outline of a board (R-ELEC-026).
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstddef>
#include <vector>

namespace kernel {

/** Where a piece of a grown outline comes from. */
struct GrownFrom {
    std::size_t piece = 0; ///< Of the outline it was made from.
    bool corner = false;   ///< The arc around the corner at the end of that piece; otherwise the piece itself, moved.
};

/** An outline at a distance from another. */
struct Grown {
    Outline line;
    std::vector<GrownFrom> from; ///< One for each piece of `line`.
};

/**
 * The closed outline that runs `distance` mm outside another, or inside it when that is below 0; a sharp corner that goes outward becomes
 * an arc around it. Lines and arcs stay what they are; any other curve becomes short lines, within 0.01 mm of it for sizes of a case.
 * A failure when nothing is left, or when it falls apart into several outlines.
 */
Result<Grown> grown(const Outline &outline, double distance);

} // namespace kernel
