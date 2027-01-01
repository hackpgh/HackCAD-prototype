#include "core/electronics/route_grid.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace core::electronics {

using kernel::Point2;

RouteGrid::RouteGrid(const FlatBox &box, Point2 through) {
    const auto steps = [](double length) { return std::floor(length / STEP) + 1; };
    m_low = {through.x - steps(through.x - box.low.x) * STEP, through.y - steps(through.y - box.low.y) * STEP};
    m_wide = std::size_t(std::max(2.0, steps(box.high.x - m_low.x) + 1));
    m_high = std::size_t(std::max(2.0, steps(box.high.y - m_low.y) + 1));
}

Point2 RouteGrid::at(std::size_t cell) const {
    const auto even = [](double value) { return std::round(value * 1e9) / 1e9 + 0.0; }; // 0 instead of what the arithmetic leaves of it
    return {even(m_low.x + double(cell % m_wide) * STEP), even(m_low.y + double(cell / m_wide) * STEP)};
}

std::size_t RouteGrid::nearest(Point2 place) const {
    const auto x = std::clamp(std::round((place.x - m_low.x) / STEP), 0.0, double(m_wide - 1));
    const auto y = std::clamp(std::round((place.y - m_low.y) / STEP), 0.0, double(m_high - 1));
    return std::size_t(y) * m_wide + std::size_t(x);
}

void RouteGrid::each_near_line(Point2 from, Point2 to, double reach, const std::function<void(std::size_t, double)> &put) const {
    if (from.y > to.y)
        std::swap(from, to);
    const double along_x = to.x - from.x, along_y = to.y - from.y, square = along_x * along_x + along_y * along_y;
    const double first = std::max(0.0, std::ceil((from.y - reach - m_low.y) / STEP));
    const double last = std::min(double(m_high - 1), std::floor((to.y + reach - m_low.y) / STEP));
    for (double row = first; row <= last; ++row) {
        const double y = m_low.y + row * STEP;
        // Only the piece of the line that is within reach of this row counts.
        double a = 0, b = 1;
        if (along_y > 1e-9) {
            a = std::clamp((y - reach - from.y) / along_y, 0.0, 1.0);
            b = std::clamp((y + reach - from.y) / along_y, 0.0, 1.0);
        }
        const auto [left, right] = std::minmax({from.x + a * along_x, from.x + b * along_x});
        const double start = std::max(0.0, std::ceil((left - reach - m_low.x) / STEP));
        const double end = std::min(double(m_wide - 1), std::floor((right + reach - m_low.x) / STEP));
        for (double column = start; column <= end; ++column) {
            const double x = m_low.x + column * STEP;
            const double part = square > 0 ? std::clamp(((x - from.x) * along_x + (y - from.y) * along_y) / square, 0.0, 1.0) : 0;
            const double off = std::hypot(from.x + part * along_x - x, from.y + part * along_y - y);
            if (off < reach)
                put(std::size_t(row) * m_wide + std::size_t(column), off);
        }
    }
}

void RouteGrid::each_inside(const std::vector<Point2> &polygon, const std::function<void(std::size_t)> &put) const {
    std::vector<double> crossings;
    for (std::size_t row = 0; row < m_high; ++row) {
        const double y = m_low.y + double(row) * STEP;
        crossings.clear();
        for (std::size_t i = 0; i < polygon.size(); ++i) {
            const auto &a = polygon[i], &b = polygon[(i + 1) % polygon.size()];
            if ((a.y > y) != (b.y > y))
                crossings.push_back(a.x + (y - a.y) / (b.y - a.y) * (b.x - a.x));
        }
        std::sort(crossings.begin(), crossings.end());
        for (std::size_t i = 0; i + 1 < crossings.size(); i += 2) {
            const double start = std::max(0.0, std::ceil((crossings[i] - m_low.x) / STEP));
            const double end = std::min(double(m_wide - 1), std::floor((crossings[i + 1] - m_low.x) / STEP));
            for (double column = start; column <= end; ++column)
                put(row * m_wide + std::size_t(column));
        }
    }
}

void RouteGrid::each_near(const Flat &flat, double reach, const std::function<void(std::size_t, double)> &put) const {
    const auto &core = flat.core;
    if (core.empty())
        return;
    const auto rim = [&](std::size_t cell, double off) { put(cell, std::max(0.0, off - flat.radius)); };
    if (core.size() < 3) {
        each_near_line(core.front(), core.back(), flat.radius + reach, rim);
        return;
    }
    each_inside(core, [&](std::size_t cell) { put(cell, 0); });
    for (std::size_t i = 0; i < core.size(); ++i)
        each_near_line(core[i], core[(i + 1) % core.size()], flat.radius + reach, rim);
}

void RouteGrid::each_outside(const std::vector<Point2> &polygon, const std::function<void(std::size_t)> &put) const {
    std::vector<char> within(count(), 0);
    each_inside(polygon, [&](std::size_t cell) { within[cell] = 1; });
    for (std::size_t cell = 0; cell < within.size(); ++cell)
        if (!within[cell])
            put(cell);
}

void RouteCosts::add(std::size_t cell, double cost) {
    if (m_costs[cell] != BLOCKED)
        m_costs[cell] = std::uint16_t(std::min(double(MOST), double(m_costs[cell]) + cost));
}

namespace {

constexpr int STRAIGHT = 10, SLANTED = 14; ///< The cost of a step of 0.1 mm, and of one across.
constexpr int VIA = 100;                   ///< As much as 1 mm of trace.
constexpr std::uint32_t FAR = NO_WAY;
constexpr std::uint8_t START = 9, THROUGH = 8;
constexpr std::size_t LISTS = 8192; ///< More than any one step can cost.
constexpr int ASK_EVERY = 4096;     ///< How many points are looked at before `stop` is asked again.

struct Direction {
    int x, y;
};
constexpr std::array<Direction, 8> DIRECTIONS{{{1, 0}, {0, 1}, {-1, 0}, {0, -1}, {1, 1}, {-1, 1}, {-1, -1}, {1, -1}}};

int cost_of(const Direction &way) { return way.x != 0 && way.y != 0 ? SLANTED : STRAIGHT; }

class Search {
public:
    Search(const RouteMap &map, const RouteLimits &limits, const std::function<bool()> &stop)
        : m_map(map), m_limits(limits), m_stop(stop), m_cells(map.grid.count()), m_wide(int(map.grid.wide())), m_high(int(m_cells / map.grid.wide())),
          m_cost(m_cells * 2, FAR), m_from(m_cells * 2, START), m_end(m_cells * 2, 0), m_lists(LISTS) {}

    std::optional<RouteWay> run(const std::vector<RouteSpot> &starts, const std::vector<RouteSpot> &ends) {
        for (const auto &end : ends)
            if (open(end)) {
                m_end[place(end)] = 1;
                const int x = int(end.cell) % m_wide, y = int(end.cell) / m_wide;
                m_left = std::min(m_left, x);
                m_right = std::max(m_right, x);
                m_low = std::min(m_low, y);
                m_top = std::max(m_top, y);
            }
        return m_right < 0 ? std::nullopt : search(starts);
    }

    std::vector<std::uint32_t> all_from(const std::vector<RouteSpot> &starts) {
        m_left = m_low = 0;
        m_right = m_wide - 1;
        m_top = m_high - 1;
        search(starts);
        return std::move(m_cost);
    }

private:
    std::optional<RouteWay> search(const std::vector<RouteSpot> &starts) {
        std::uint32_t now = FAR;
        for (const auto &start : starts)
            if (open(start) && m_cost[place(start)] == FAR) {
                m_cost[place(start)] = 0;
                now = std::min(now, left_from(start.cell));
            }
        for (const auto &start : starts)
            if (open(start))
                wait(place(start), left_from(start.cell));
        const double most = m_limits.longest / RouteGrid::STEP * STRAIGHT;
        for (int looked = 0; m_waiting > 0 && now <= most; ++now) {
            auto &list = m_lists[now % LISTS];
            while (!list.empty()) {
                const auto here = list.back();
                list.pop_back();
                --m_waiting;
                if (m_cost[here] + left_from(here % m_cells) != now)
                    continue; // a cheaper way here was found meanwhile
                if (m_end[here])
                    return way_to(here);
                if (++looked % ASK_EVERY == 0 && m_stop && m_stop())
                    return std::nullopt;
                go_on(here);
            }
        }
        return std::nullopt;
    }

    [[nodiscard]] const std::optional<RouteCosts> &layer(std::size_t place) const { return m_map.layers[place / m_cells]; }
    [[nodiscard]] std::size_t place(const RouteSpot &spot) const { return spot.cell + (spot.top ? m_cells : 0); }
    [[nodiscard]] bool open(const RouteSpot &spot) const { return m_map.layers[spot.top] && !m_map.layers[spot.top]->blocked(spot.cell); }

    /** No way from a point to the ends costs less: to the box round them. */
    [[nodiscard]] std::uint32_t left_from(std::size_t cell) const {
        const int x = int(cell) % m_wide, y = int(cell) / m_wide;
        const int across = std::max({m_left - x, x - m_right, 0}), up = std::max({m_low - y, y - m_top, 0});
        return std::uint32_t(std::min(across, up) * SLANTED + std::abs(across - up) * STRAIGHT);
    }

    void wait(std::size_t place, std::uint32_t cost) {
        m_lists[cost % LISTS].push_back(std::uint32_t(place));
        ++m_waiting;
    }

    void reach(std::size_t place, std::uint32_t cost, std::uint8_t from) {
        if (cost >= m_cost[place])
            return;
        m_cost[place] = cost;
        m_from[place] = from;
        wait(place, cost + left_from(place % m_cells));
    }

    void go_on(std::size_t here) {
        const auto cell = here % m_cells;
        const int x = int(cell) % m_wide, y = int(cell) / m_wide;
        const auto &costs = *layer(here);
        for (std::size_t i = 0; i < DIRECTIONS.size(); ++i) {
            const auto &way = DIRECTIONS[i];
            if (x + way.x < 0 || x + way.x >= m_wide || y + way.y < 0 || y + way.y >= m_high)
                continue;
            const auto next = std::size_t((y + way.y) * m_wide + x + way.x);
            if (!costs.blocked(next))
                reach(here - cell + next, m_cost[here] + std::uint32_t(cost_of(way) + costs.of(next)), std::uint8_t(i));
        }
        if (!m_limits.vias || !m_map.vias || m_map.vias->blocked(cell))
            return;
        const auto other = here < m_cells ? here + m_cells : here - m_cells;
        if (layer(other) && !layer(other)->blocked(cell))
            reach(other, m_cost[here] + std::uint32_t(VIA + m_map.vias->of(cell)), THROUGH);
    }

    [[nodiscard]] RouteWay way_to(std::size_t here) const {
        std::vector<RouteSpot> all{{here % m_cells, here >= m_cells}};
        for (auto from = m_from[here]; from != START; from = m_from[here]) {
            if (from == THROUGH)
                here = here < m_cells ? here + m_cells : here - m_cells;
            else
                here = std::size_t(std::ptrdiff_t(here) - DIRECTIONS[from].y * m_wide - DIRECTIONS[from].x);
            all.push_back({here % m_cells, here >= m_cells});
        }
        std::reverse(all.begin(), all.end());
        RouteWay way{.corners = straightened(corners_of(all))};
        for (std::size_t i = 1; i < way.corners.size(); ++i) {
            const auto a = m_map.grid.at(way.corners[i - 1].cell), b = m_map.grid.at(way.corners[i].cell);
            way.length += std::hypot(a.x - b.x, a.y - b.y);
        }
        return way;
    }

    static std::vector<RouteSpot> corners_of(const std::vector<RouteSpot> &all) {
        std::vector<RouteSpot> result;
        for (std::size_t i = 0; i < all.size(); ++i) {
            const bool straight = i > 0 && i + 1 < all.size() && all[i - 1].top == all[i].top && all[i].top == all[i + 1].top &&
                                  all[i].cell - all[i - 1].cell == all[i + 1].cell - all[i].cell;
            if (!straight)
                result.push_back(all[i]);
        }
        return result;
    }

    /** The cost of a way with one turn at most between two points of a layer, slanted first or last, and its turn; nothing when it is blocked. */
    [[nodiscard]] std::optional<std::pair<std::uint32_t, std::size_t>> bent(const RouteSpot &from, const RouteSpot &to, bool slanted_first) const {
        int x = int(from.cell) % m_wide, y = int(from.cell) / m_wide;
        const int over_x = int(to.cell) % m_wide - x, over_y = int(to.cell) / m_wide - y;
        const int slanted = std::min(std::abs(over_x), std::abs(over_y)), straight = std::max(std::abs(over_x), std::abs(over_y)) - slanted;
        const Direction across{(over_x > 0) - (over_x < 0), (over_y > 0) - (over_y < 0)};
        const Direction along = std::abs(over_x) > std::abs(over_y) ? Direction{across.x, 0} : Direction{0, across.y};
        const auto &costs = *m_map.layers[from.top];
        std::uint32_t sum = 0;
        std::size_t turn = from.cell;
        for (const bool first : {true, false}) {
            const bool now_slanted = first == slanted_first;
            const auto &way = now_slanted ? across : along;
            for (int i = 0; i < (now_slanted ? slanted : straight); ++i) {
                x += way.x;
                y += way.y;
                const auto cell = std::size_t(y * m_wide + x);
                if (costs.blocked(cell))
                    return std::nullopt;
                sum += std::uint32_t(cost_of(way) + costs.of(cell));
            }
            if (first)
                turn = std::size_t(y * m_wide + x);
        }
        return std::pair(sum, turn);
    }

    /** The same way with as few turns as cost no more: a search on a grid turns more often than it must. */
    [[nodiscard]] std::vector<RouteSpot> straightened(const std::vector<RouteSpot> &corners) const {
        constexpr std::size_t AHEAD = 60; // corners that one turn may replace at once
        std::vector<RouteSpot> result{corners.front()};
        for (std::size_t here = 0; here + 1 < corners.size();) {
            std::size_t next = here + 1;
            std::optional<std::size_t> turn;
            for (std::size_t later = std::min(corners.size() - 1, here + AHEAD); later > here + 1; --later) {
                if (corners[later].top != corners[here].top || m_cost[place(corners[later])] - m_cost[place(corners[here])] >= FAR / 2)
                    continue;
                if (std::any_of(corners.begin() + std::ptrdiff_t(here), corners.begin() + std::ptrdiff_t(later), [&](const RouteSpot &one) { return one.top != corners[here].top; }))
                    continue;
                const auto now = m_cost[place(corners[later])] - m_cost[place(corners[here])];
                std::optional<std::pair<std::uint32_t, std::size_t>> best;
                for (const bool slanted_first : {true, false})
                    if (const auto one = bent(corners[here], corners[later], slanted_first); one && one->first <= now && (!best || one->first < best->first))
                        best = one;
                if (best) {
                    next = later;
                    turn = best->second;
                    break;
                }
            }
            if (turn && *turn != corners[here].cell && *turn != corners[next].cell)
                result.push_back({*turn, corners[here].top});
            result.push_back(corners[next]);
            here = next;
        }
        return result;
    }

    const RouteMap &m_map;
    const RouteLimits &m_limits;
    const std::function<bool()> &m_stop;
    std::size_t m_cells;
    int m_wide, m_high;
    std::vector<std::uint32_t> m_cost;
    std::vector<std::uint8_t> m_from, m_end;
    std::vector<std::vector<std::uint32_t>> m_lists;
    std::size_t m_waiting = 0;
    int m_left = std::numeric_limits<int>::max(), m_right = -1, m_low = std::numeric_limits<int>::max(), m_top = -1; ///< The box round the ends.
};

} // namespace

std::optional<RouteWay> find_way(const RouteMap &map, const std::vector<RouteSpot> &starts, const std::vector<RouteSpot> &ends, const RouteLimits &limits,
                                 const std::function<bool()> &stop) {
    return Search(map, limits, stop).run(starts, ends);
}

std::vector<std::uint32_t> costs_from(const RouteMap &map, const std::vector<RouteSpot> &starts, const std::function<bool()> &stop) {
    return Search(map, {}, stop).all_from(starts);
}

} // namespace core::electronics
