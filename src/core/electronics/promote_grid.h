/**
 * @file
 * Parts of a proto board on the holes of a perfboard, in the arrangement they had (R-ELEC-017 C10): every leg keeps its distance in
 * holes from every other, and what was not on the board goes beside them.
 */
#pragma once

#include "core/electronics/layout.h"
#include "core/kernel/kernel.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {

/** A part with its legs in holes, counted from one that all parts share, and the corners of the rectangle around it, in holes too. */
struct OnGrid {
    struct Leg {
        std::string pin;
        int column = 0, row = 0;
    };
    std::string part;
    double rotation = 0;
    std::vector<Leg> legs;
    kernel::Point2 low, high;
};

/** Columns and rows. */
using GridSize = std::pair<int, int>;

/** The parts of a layout; the text names two legs that would share a hole, as a power rail does not lie on the grid of the other holes. */
std::variant<std::vector<OnGrid>, std::string> on_grid(const Model &model, const Layout &layout);

/** A part that is not on the board, with the legs it takes by itself; nothing when no perfboard holds it. */
std::optional<OnGrid> alone_on_grid(const Model &model, const std::string &part);

/** Where the parts go on a perfboard, the arranged ones in the middle and the others beside them; nothing when it is too small. */
std::optional<std::vector<Placement>> arrange_on_grid(const std::vector<OnGrid> &arranged, const std::vector<OnGrid> &beside, GridSize size);

/** The smallest perfboard that holds them; nothing when the largest does not. */
std::optional<GridSize> least_grid(const std::vector<OnGrid> &arranged, const std::vector<OnGrid> &beside);

} // namespace core::electronics
