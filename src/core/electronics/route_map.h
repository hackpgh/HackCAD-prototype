/**
 * @file
 * What route assist may use of a board (R-ELEC-012 C1, C3): the costs of the grid for the traces of one net, from the outline, the areas,
 * the holes and the copper of other nets.
 */
#pragma once

#include "core/electronics/board_shape.h"
#include "core/electronics/copper.h"
#include "core/electronics/layout.h"
#include "core/electronics/placed.h"
#include "core/electronics/route_grid.h"
#include "core/electronics/rules.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace core::electronics {

/** What does not change while traces are found. */
struct RouteGround {
    BoardShape shape;
    std::vector<PlacedPart> parts;
    Rules rules;
};

/** Whose way is looked for, and what may give way to it. */
struct RouteWish {
    std::string net;
    double width = 0;
    bool bottom = true, top = false, vias = false;
    /** How the copper of other nets counts: all of it blocks; unlocked traces can be pushed at a cost; or all can be crossed, to see what is in the way. */
    enum class Others { block, push, cross } others = Others::block;
    double margin = 0;                       ///< More distance than the rules ask, for steps across.
    std::set<std::string> settled = {};      ///< Unlocked traces that must not be pushed any more.
    double drill = VIA_DRILL, size = VIA_SIZE; ///< Of its vias, or of the pads of its jumper.
    std::map<std::string, int> burdens = {}; ///< How often a trace found no other way: it costs more to push, and then blocks.
    kernel::Point2 through = {};             ///< A place that lies on the grid exactly.
};

constexpr int MOST_BURDEN = 2; ///< A trace that failed so often is not pushed again.

/** Whether an item is a trace that can be pushed aside. */
bool pushable(const Board &board, const RouteWish &wish, const std::string &item);

/** The costs of a board for a wish. */
RouteMap map_of(const RouteGround &ground, const Layout &layout, const std::vector<Copper> &copper, const RouteWish &wish);

} // namespace core::electronics
