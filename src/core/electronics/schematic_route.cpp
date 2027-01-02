#include "core/electronics/schematic_route.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

namespace core::electronics::schematic {
namespace {

constexpr int MARGIN = 6;                       ///< Steps round all parts where lines may go.
constexpr int BEND = 4, CROSSING = 8;           ///< In steps.
constexpr int LONGEST = 80;                     ///< What a line from one pin to the net may cost; beyond it names are easier to follow.
constexpr std::size_t MOST_NODES = 1500000;
constexpr std::size_t MOST_WORK = 60000000;     ///< Looks at places in all, a fixed number and no time, so that the drawing is the same everywhere.
constexpr std::int32_t NOBODY = -1;

using Node = std::size_t;

/** A place on the grid and the direction it was reached in. */
struct State {
    Node node = 0;
    int way = 0;
};

class Router {
  public:
    Router(const std::vector<Shape> &parts, const std::vector<std::vector<PinPlace>> &lines) : m_parts(parts), m_lines(lines) {}

    std::vector<std::optional<Route>> all(const std::function<bool()> &stop) {
        std::vector<std::optional<Route>> routes(m_lines.size());
        if (!lay_out())
            return routes;
        std::vector<std::size_t> order(m_lines.size());
        std::iota(order.begin(), order.end(), std::size_t{0});
        std::vector<int> reach;
        for (const auto &net : m_lines)
            reach.push_back(reach_of(net));
        std::ranges::stable_sort(order, {}, [&](std::size_t net) { return reach[net]; }); // the short ones first: they have the least choice
        for (const auto net : order)
            for (const auto &pin : m_lines[net])
                lead_out(net, pin);
        for (const auto net : order) {
            if (stop && stop())
                break;
            const bool found = connect(net);
            if (found)
                routes[net] = drawn(net);
            else
                take_up(net);
        }
        return routes;
    }

  private:
    [[nodiscard]] Node node_at(At at) const { return Node((at.y - m_top) / STEP) * m_width + Node((at.x - m_left) / STEP); }
    [[nodiscard]] At at_node(Node node) const { return {m_left + int(node % m_width) * STEP, m_top + int(node / m_width) * STEP}; }
    [[nodiscard]] Node next(Node node, int way) const { return way == 0 ? node + 1 : way == 1 ? node + m_width : way == 2 ? node - 1 : node - m_width; }
    /** The net on the piece from a node to its neighbour. */
    [[nodiscard]] std::int32_t &edge(Node node, int way) { return way == 0 ? m_across[node] : way == 1 ? m_down[node] : way == 2 ? m_across[node - 1] : m_down[node - m_width]; }

    bool lay_out() {
        if (m_parts.empty())
            return false;
        auto box = m_parts.front().area;
        for (const auto &part : m_parts)
            box = around(box, part.area);
        m_left = box.left - MARGIN * STEP;
        m_top = box.top - MARGIN * STEP;
        m_width = Node((box.right - m_left) / STEP + MARGIN + 1);
        m_height = Node((box.bottom - m_top) / STEP + MARGIN + 1);
        const auto count = m_width * m_height;
        if (count > MOST_NODES)
            return false;
        m_across.assign(count, NOBODY);
        m_down.assign(count, NOBODY);
        m_closed.assign(count, false);
        m_goal.assign(count, false);
        m_cost.assign(count * 4, 0);
        m_from.assign(count * 4, -1);
        m_seen.assign(count * 4, 0);
        for (Node x = 0; x < m_width; ++x)
            m_closed[x] = m_closed[(m_height - 1) * m_width + x] = true;
        for (Node y = 0; y < m_height; ++y)
            m_closed[y * m_width] = m_closed[y * m_width + m_width - 1] = true;
        for (const auto &part : m_parts)
            for (int y = part.area.top; y <= part.area.bottom; y += STEP)
                for (int x = part.area.left; x <= part.area.right; x += STEP)
                    m_closed[node_at({x, y})] = true;
        m_pieces.resize(m_lines.size());
        return true;
    }

    [[nodiscard]] const DrawnPin &pin_of(const PinPlace &one) const { return m_parts[one.part].pins[one.pin]; }
    [[nodiscard]] Node exit(const PinPlace &one) const { return node_at(exit_of(m_parts[one.part].area, pin_of(one))); }

    [[nodiscard]] int reach_of(const std::vector<PinPlace> &net) const {
        const auto first = pin_of(net.front()).at;
        Box box{first.x, first.y, first.x, first.y};
        for (const auto &one : net) {
            const auto at = pin_of(one).at;
            box = around(box, {at.x, at.y, at.x, at.y});
        }
        return box.right - box.left + box.bottom - box.top;
    }

    void lay(std::size_t net, Node node, int way) {
        edge(node, way) = std::int32_t(net);
        m_pieces[net].push_back({node, way});
    }

    /** From a pin straight out of the area of its part, which is its own way alone. */
    void lead_out(std::size_t net, const PinPlace &one) {
        const auto &pin = pin_of(one);
        const auto end = exit(one);
        for (auto node = node_at(pin.at); node != end; node = next(node, int(pin.way)))
            lay(net, node, int(pin.way));
    }

    void take_up(std::size_t net) {
        for (const auto &piece : m_pieces[net])
            edge(piece.node, piece.way) = NOBODY;
        m_pieces[net].clear();
    }

    [[nodiscard]] int ends_at(Node node, std::int32_t net) {
        int count = 0;
        for (int way = 0; way < 4; ++way)
            count += edge(node, way) == net ? 1 : 0;
        return count;
    }

    /** Whether a line of `net` can go through a node that has another one: only straight over one that goes straight. Nothing when it is free. */
    std::optional<bool> crosses(Node node, int way, std::int32_t net) {
        std::optional<bool> result;
        for (int side = 0; side < 4; ++side) {
            const auto other = edge(node, side);
            if (other == NOBODY || other == net)
                continue;
            if (side % 2 == way % 2)
                return false;
            result = edge(node, (side + 2) % 4) == other;
            if (!*result)
                return false;
        }
        return result;
    }

    void reach_state(Node node, int way, int cost, std::int32_t from) {
        if (cost > LONGEST)
            return;
        const auto state = node * 4 + std::size_t(way);
        if (m_seen[state] == m_round && m_cost[state] <= cost)
            return;
        m_seen[state] = m_round;
        m_cost[state] = cost;
        m_from[state] = from;
        m_buckets[std::size_t(cost)].push_back({node, way});
    }

    /** One step on from a node. A line of the net itself is not entered: every way to go on from it is begun already. */
    void step(std::int32_t net, Node node, int way, int cost, std::int32_t from) {
        if (edge(node, way) != NOBODY)
            return;
        const auto there = next(node, way);
        if (m_closed[there])
            return;
        if (m_goal[there]) {
            reach_state(there, way, cost + 1, from);
            return;
        }
        if (ends_at(there, net) > 0)
            return;
        const auto crossing = crosses(there, way, net);
        if (crossing && !*crossing)
            return;
        reach_state(there, way, cost + 1 + (crossing ? CROSSING : 0), from);
    }

    /** The cheapest way from the lines there are to a pin that has none, laid. */
    bool to_next_pin(std::int32_t net, std::vector<Node> &tree) {
        ++m_round;
        for (auto &bucket : m_buckets)
            bucket.clear();
        for (const auto node : tree)
            if (ends_at(node, net) < 3 && !crosses(node, 0, net))
                for (int way = 0; way < 4; ++way)
                    step(net, node, way, 0, -1);
        for (std::size_t cost = 0; cost < m_buckets.size(); ++cost)
            for (std::size_t i = 0; i < m_buckets[cost].size(); ++i) {
                const auto [node, way] = m_buckets[cost][i];
                const auto state = node * 4 + std::size_t(way);
                if (m_cost[state] != int(cost))
                    continue;
                if (++m_work > MOST_WORK)
                    return false;
                if (m_goal[node]) {
                    finish(net, state, tree);
                    return true;
                }
                const bool straight_only = crosses(node, way, net).has_value();
                for (int on = 0; on < 4; ++on)
                    if (on == way || (!straight_only && on % 2 != way % 2))
                        step(net, node, on, int(cost) + (on == way ? 0 : BEND), std::int32_t(state));
            }
        return false;
    }

    void finish(std::int32_t net, std::size_t state, std::vector<Node> &tree) {
        m_goal[state / 4] = false;
        for (auto now = std::int32_t(state); now >= 0; now = m_from[std::size_t(now)]) {
            const auto node = Node(now) / 4;
            const int way = now % 4;
            lay(std::size_t(net), next(node, (way + 2) % 4), way);
            tree.push_back(node);
        }
    }

    bool connect(std::size_t net) {
        const auto &pins = m_lines[net];
        std::vector<Node> tree{exit(pins.front())};
        for (std::size_t i = 1; i < pins.size(); ++i)
            m_goal[exit(pins[i])] = true;
        bool good = true;
        for (std::size_t i = 1; i < pins.size() && good; ++i)
            good = to_next_pin(std::int32_t(net), tree);
        for (const auto &pin : pins)
            m_goal[exit(pin)] = false;
        return good;
    }

    /** The pin that is the furthest from one along the lines of a net, and how far that is. */
    std::pair<Node, int> furthest_from(std::size_t net, Node start, const std::vector<Node> &pins) {
        std::vector<State> open{{start, -1}}; // the way it was reached: in a net of lines no way leads back
        std::vector<int> away{0};
        std::pair<Node, int> result{start, 0};
        for (std::size_t i = 0; i < open.size(); ++i)
            for (int way = 0; way < 4; ++way) {
                const auto [node, from] = open[i];
                if ((from >= 0 && way == (from + 2) % 4) || edge(node, way) != std::int32_t(net))
                    continue;
                const auto there = next(node, way);
                open.push_back({there, way});
                away.push_back(away[i] + STEP);
                if (away.back() > result.second && std::ranges::find(pins, there) != pins.end())
                    result = {there, away.back()};
            }
        return result;
    }

    [[nodiscard]] int longest_of(std::size_t net) {
        std::vector<Node> pins;
        for (const auto &pin : m_lines[net])
            pins.push_back(node_at(pin_of(pin).at));
        return furthest_from(net, furthest_from(net, pins.front(), pins).first, pins).second;
    }

    /** The pieces of a net put together to lines as long as they go, and its dots. */
    Route drawn(std::size_t net) {
        Route result;
        const auto one = std::int32_t(net);
        std::vector<Node> nodes;
        for (const auto &piece : m_pieces[net]) {
            nodes.push_back(piece.node);
            nodes.push_back(next(piece.node, piece.way));
        }
        std::ranges::sort(nodes);
        nodes.erase(std::ranges::unique(nodes).begin(), nodes.end());
        for (const int way : {0, 1})
            for (const auto node : nodes) {
                if (edge(node, way) != one || edge(node, way + 2) == one)
                    continue;
                auto end = node;
                while (edge(end, way) == one)
                    end = next(end, way);
                result.lines.push_back({.kind = Stroke::Kind::line, .points = {at_node(node), at_node(end)}, .radius = 0, .dashed = false});
            }
        for (const auto node : nodes)
            if (ends_at(node, one) > 2)
                result.dots.push_back(at_node(node));
        result.longest = longest_of(net);
        return result;
    }

    const std::vector<Shape> &m_parts;
    const std::vector<std::vector<PinPlace>> &m_lines;
    int m_left = 0, m_top = 0;
    Node m_width = 0, m_height = 0;
    std::vector<std::int32_t> m_across, m_down; ///< By node: the net of the piece to the right, and of the one below.
    std::vector<bool> m_closed;                 ///< In the area of a part, or at the edge of the grid.
    std::vector<bool> m_goal;                   ///< Where a pin of the net comes out that has no line yet.
    std::vector<std::int32_t> m_cost, m_from;   ///< By node and direction.
    std::vector<std::uint32_t> m_seen;          ///< The round that wrote them.
    std::uint32_t m_round = 0;
    std::array<std::vector<State>, LONGEST + 1> m_buckets;
    std::vector<std::vector<State>> m_pieces; ///< By net: its pieces, each from a node in a direction.
    std::size_t m_work = 0;
};

} // namespace

std::vector<std::vector<int>> crossings_of(const std::vector<std::optional<Route>> &routes) {
    struct Line {
        std::size_t net;
        At from, to;
    };
    std::vector<Line> level, upright;
    for (std::size_t net = 0; net < routes.size(); ++net)
        if (routes[net])
            for (const auto &line : routes[net]->lines)
                (line.points.front().y == line.points.back().y ? level : upright).push_back({net, line.points.front(), line.points.back()});
    std::vector<std::vector<int>> counts(routes.size(), std::vector<int>(routes.size(), 0));
    for (const auto &a : level)
        for (const auto &b : upright)
            if (a.net != b.net && a.from.x < b.from.x && b.from.x < a.to.x && b.from.y < a.from.y && a.from.y < b.to.y) {
                ++counts[a.net][b.net];
                ++counts[b.net][a.net];
            }
    return counts;
}

std::vector<std::optional<Route>> route(const std::vector<Shape> &parts, const std::vector<std::vector<PinPlace>> &lines, const std::function<bool()> &stop) {
    return Router(parts, lines).all(stop);
}

} // namespace core::electronics::schematic
