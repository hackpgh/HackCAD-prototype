/**
 * @file
 * Pushing unlocked traces aside for new copper (R-ELEC-012 C2): each keeps its ends, its layer, its width and what joins it on its way.
 */
#pragma once

#include "core/electronics/layout.h"
#include "core/electronics/route_map.h"

#include <functional>
#include <optional>
#include <string>

namespace core::electronics {

/**
 * Moves the unlocked traces of other nets that are too close to the items in `wish.settled`, and those that are then too close to a moved one.
 * Returns the trace that found no other way, or nothing when all is well.
 */
std::optional<std::string> make_room(const RouteGround &ground, Layout &layout, RouteWish wish, const std::function<bool()> &stop);

/** A straight way from one point to the next, as traces have them: the corners of a way through the grid on one layer. */
std::vector<kernel::Point2> corners_on(const RouteMap &map, const std::vector<RouteSpot> &corners);

} // namespace core::electronics
