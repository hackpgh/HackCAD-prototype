/**
 * @file
 * Route assist (R-ELEC-012): finds traces for the open connections of one net, and draws the traces that nobody locked anew. It only
 * suggests: the command `apply_routes` puts the result on the board, and checks it once more.
 */
#pragma once

#include "core/electronics/board.h"
#include "core/electronics/layout.h"
#include "core/kernel/kernel.h"
#include "core/model.h"
#include "core/refusal.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::electronics {

/** An unlocked trace that makes room: its corners after that. Its ends stay. */
struct MovedTrace {
    std::string trace;
    std::vector<kernel::Point2> points;
};

/** What route assist would change on a board. New traces and vias are not locked and have no ID yet. */
struct RouteChange {
    std::vector<std::string> remove; ///< IDs of unlocked traces and vias.
    std::vector<Trace> traces;
    std::vector<Via> vias;
    std::vector<MovedTrace> moved;

    [[nodiscard]] bool empty() const { return remove.empty() && traces.empty() && vias.empty() && moved.empty(); }
};

/** A connection that stays open. */
struct NotRouted {
    std::string from, to; ///< Pins.
    std::string reason;   ///< `unplaced`: a part is not on the board, the others are made; `no_copper`: a pad has none; `in_the_way`: see below; `no_way`: the edge or an area is.
    std::vector<std::string> nets; ///< IDs of the nets in the way.
    std::vector<std::string> pins; ///< Pins in the way that are on no net.
};

/** A suggestion. */
struct RouteSuggestion {
    RouteChange change;            ///< Empty when a connection of the net has no way (C5).
    std::size_t routed = 0;        ///< Connections that it makes.
    std::vector<NotRouted> open = {};
    bool stopped = false;
};

/** Routes the open connections of a net; the board itself does not change. Refused when the board has no outline or is too large. */
std::variant<RouteSuggestion, Refusal> route_net(const Model &model, const Layout &layout, const std::string &net, const std::function<bool()> &stop);

/** Draws all traces that are not locked anew; nothing changes when that would not make them shorter in all. */
std::variant<RouteSuggestion, Refusal> tidy_routes(const Model &model, const Layout &layout, const std::function<bool()> &stop);

/** Why a board is worse than before: a new or greater fault, a connection that is open now, or nets that are joined now. */
std::optional<std::string> made_worse(const Model &model, const Layout &before, const Layout &after);

} // namespace core::electronics
