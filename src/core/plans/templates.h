/**
 * @file
 * Templates at full size of parts with a curved edge (R-WOOD-019 C4), over pages that overlap and are taped together as those of a
 * turned part (R-WOOD-014).
 */
#pragma once

#include "core/plans/page.h"
#include "core/plans/parts.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace plans {

/** The side of a part that shows its curved outline, `top` or else `front`; nothing when no edge around it is curved. Holes, pockets
 * and rounded corners of a few mm do not count. */
std::optional<std::string> curved_side(const Part &part);

/** The pages of a template: rows and columns of a grid, without those on which nothing would be drawn. */
struct Tiles {
    struct Tile {
        std::size_t column = 0, row = 0; ///< From the lower left.
    };
    std::string side;
    Point2 paper;
    Point2 size;              ///< Of the drawing (mm).
    std::vector<Tile> tiles; ///< The upper row first.
};

/** Nothing when the lines of the part could not be computed. */
std::optional<Tiles> tiles_of(const Part &part, const std::string &side, const std::string &paper);

/** A page of a template; `numbers` are the sheet numbers of all its tiles, `of` that of all sheets. */
Page tile_page(const Part &part, const Tiles &tiles, std::size_t which, const std::vector<std::size_t> &numbers, std::size_t of, core::Units units);

/** Where the drawing is on a page. */
Rect clip_of(const Tiles &tiles);

} // namespace plans
