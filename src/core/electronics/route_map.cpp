#include "core/electronics/route_map.h"

#include "core/electronics/jumper.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

constexpr double ROUNDING = 0.0002; ///< Less than the design check forgives.
constexpr double APART = 0.01;      ///< From what copper only must not touch.
constexpr double CROSS = 500;       ///< A point of the copper of another net, when all can be crossed.
constexpr double ACROSS = 3000;     ///< A point on the middle of a trace that can be pushed aside.
constexpr double NEAR = 5;          ///< A point that is allowed but close to an edge, an area or a hole: a little detour is better.

class Costs {
public:
    Costs(const RouteGround &ground, const Layout &layout, const std::vector<Copper> &copper, const RouteWish &wish)
        : m_ground(ground), m_layout(layout), m_copper(copper), m_wish(wish),
          m_map{.grid = RouteGrid(box_of({ground.shape.outer.corners, 0}), wish.through), .layers = {}, .vias = {}} {}

    RouteMap all() {
        for (const bool top : {false, true})
            if (top ? m_wish.top : m_wish.bottom) {
                auto &costs = m_map.layers[top].emplace(m_map.grid.count());
                bare(costs, m_wish.width / 2, m_wish.width / 2);
                for (const auto &one : m_copper)
                    if (top ? one.top : one.bottom)
                        other(costs, one, m_wish.width / 2);
            }
        if (m_wish.vias)
            vias(m_map.vias.emplace(m_map.grid.count()));
        return std::move(m_map);
    }

private:
    void block(RouteCosts &costs, const Flat &flat, double reach) const {
        m_map.grid.each_near(flat, reach - ROUNDING + m_wish.margin, [&](std::size_t cell, double) { costs.block(cell); });
    }

    /** What copper must not touch, and a little cost round it. */
    void keep_off(RouteCosts &costs, const Flat &flat, double reach) const {
        block(costs, flat, reach);
        m_map.grid.each_near(flat, reach + m_ground.rules.clearance, [&](std::size_t cell, double) { costs.add(cell, NEAR); });
    }

    /** The board without its copper: `half` of the width of the copper, and how far its middle stays from an edge. */
    void bare(RouteCosts &costs, double half, double from_edge) const {
        const auto &outer = m_ground.shape.outer.corners;
        m_map.grid.each_outside(outer, [&](std::size_t cell) { costs.block(cell); });
        for (std::size_t i = 0; i < outer.size(); ++i)
            keep_off(costs, {{outer[i], outer[(i + 1) % outer.size()]}, 0}, from_edge);
        for (const auto &cut : m_ground.shape.cut_outs)
            keep_off(costs, {cut.corners, 0}, from_edge + APART);
        for (const auto &area : m_layout.board.keep_outs)
            keep_off(costs, {area.points, 0}, half + APART);
        for (const auto &part : m_ground.parts)
            for (const auto &hole : part.holes)
                keep_off(costs, hole, half + APART);
        for (const auto &hole : m_layout.board.holes)
            keep_off(costs, {{hole.at}, hole.diameter / 2}, half + APART);
    }

    /** The copper of another net, which stays as far as the rules say. */
    void other(RouteCosts &costs, const Copper &one, double half) const {
        if (!one.net.empty() && one.net == m_wish.net)
            return;
        const double reach = half + m_ground.rules.clearance;
        const bool push = pushable(m_layout.board, m_wish, one.item);
        const auto burden = m_wish.burdens.find(one.item);
        const double weight = burden == m_wish.burdens.end() ? 1 : 1 + 7 * burden->second;
        for (const auto &shape : one.shapes)
            if (m_wish.others == RouteWish::Others::cross)
                m_map.grid.each_near(shape, reach, [&](std::size_t cell, double) { costs.add(cell, push ? CROSS / 10 : CROSS); });
            else if (push)
                // The deeper in, the more: two traces that give way a little are better than one that gives way a lot. Its middle costs
                // much more still: a way to the other side of a trace needs a new way for all of it.
                m_map.grid.each_near({shape.core, 0}, reach + shape.radius - ROUNDING, [&](std::size_t cell, double off) {
                    const double deep = (reach + shape.radius - off) / RouteGrid::STEP;
                    if (deep > 0)
                        costs.add(cell, weight * (5 + deep * deep / 2 + (off < RouteGrid::STEP ? ACROSS : 0)));
                });
            else
                block(costs, shape, reach);
    }

    void vias(RouteCosts &costs) const {
        const double hole = m_wish.drill / 2, ring = m_wish.size / 2;
        bare(costs, ring, std::max(ring, hole + HOLE_TO_EDGE));
        for (const auto &one : m_copper)
            other(costs, one, ring);
        for (const auto &part : m_ground.parts) {
            for (const auto &pad : part.pads)
                if (pad.hole)
                    block(costs, *pad.hole, hole + HOLE_TO_HOLE);
            for (const auto &bare_hole : part.holes)
                block(costs, bare_hole, hole + HOLE_TO_HOLE);
        }
        for (const auto &ring : rings_of(m_layout.board))
            block(costs, {{ring.at}, ring.drill / 2}, hole + HOLE_TO_HOLE);
        for (const auto &one : m_layout.board.holes)
            block(costs, {{one.at}, one.diameter / 2}, hole + HOLE_TO_HOLE);
    }

    const RouteGround &m_ground;
    const Layout &m_layout;
    const std::vector<Copper> &m_copper;
    const RouteWish &m_wish;
    RouteMap m_map;
};

} // namespace

bool pushable(const Board &board, const RouteWish &wish, const std::string &item) {
    if (wish.others == RouteWish::Others::block || wish.settled.contains(item))
        return false;
    if (const auto burden = wish.burdens.find(item); burden != wish.burdens.end() && burden->second >= MOST_BURDEN)
        return false;
    return std::any_of(board.traces.begin(), board.traces.end(), [&](const Trace &one) { return one.id == item && !one.locked; });
}

RouteMap map_of(const RouteGround &ground, const Layout &layout, const std::vector<Copper> &copper, const RouteWish &wish) {
    return Costs(ground, layout, copper, wish).all();
}

} // namespace core::electronics
