#include "core/electronics/breadboard_wires.h"

#include "core/electronics/wiring.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace core::electronics::maker {
namespace {

// What a flat wire costs on its way, so that it is short, bends seldom and leaves holes free.
constexpr int STEP = 10, BEND = 8, CROSSING = 40, OVER_NEEDED = 60;
constexpr int SPLIT_AFTER = 25;   ///< The rails of many full breadboards are parted after this hole.
constexpr int SPARE_HOLES = 4;    ///< The fewest open holes of a group that a net is led over.

/** Groups of holes on one net that are joined already. */
struct Cluster {
    std::vector<std::size_t> groups;
    int board = 1;
    bool stuck = false; ///< No flat wire goes from here.
    bool only_hub = false; ///< Just empty groups for wires to meet on, so nothing is missing when no wire comes.
};

class Wirer {
public:
    Wirer(Ground &ground, const Standings &standings, const Netlist &netlist)
        : m_ground(ground), m_standings(standings), m_netlist(netlist), m_best(ground.places.size() * WAYS), m_from(ground.places.size() * WAYS), m_wanted(ground.nets.size(), -1),
          m_spared(ground.nets.size(), false), m_unfinished(netlist.nets.size(), true) {}

    Wired run(const WiringOrder &order, const std::function<bool()> &stop) {
        rails(m_standings.ground, "-", order.bottom_rails);
        rails(m_standings.supply, "+", order.bottom_rails);
        for (const int net : in_order(order.rails_first)) {
            if (stop && stop())
                return m_result;
            join(net);
        }
        return m_result;
    }

private:
    [[nodiscard]] bool is_on_rails(int net) const { return net >= 0 && (net == m_standings.supply || net == m_standings.ground); }

    [[nodiscard]] const std::string &name(int hole) const { return m_ground.holes.all[std::size_t(hole)].name; }

    /** Gives a net the rails at the top, and those at the bottom where two groups or more of the lower half use them (C3). */
    void rails(int net, const char *rail, bool bottom) {
        if (net < 0 || m_standings.pins[std::size_t(net)] == 0)
            return;
        for (int board = 1; board <= m_ground.layout.boards; ++board) {
            int all = 0, below = 0;
            for (std::size_t group = 0; group < m_ground.nets.size(); ++group)
                if (const auto &place = m_ground.places[m_ground.holes.joined[group].holes.front()]; m_ground.nets[group] == net && !place.rail && place.board == board) {
                    ++all;
                    below += place.row < ROWS_BELOW_GAP ? 1 : 0;
                }
            if (all > 0 || board == 1)
                carry(net, on_board_number(board, rail));
            if (bottom && below > 1)
                carry(net, on_board_number(board, std::string("bottom") + rail));
        }
    }

    void carry(int net, const std::string &rail) {
        m_ground.layout.rails[rail] = m_netlist.nets[std::size_t(net)].id;
        m_ground.nets[m_ground.holes.named(rail + "1")->group] = net;
        // On a board with parted rails this wire joins the two halves; on any other it does no harm.
        if (m_ground.layout.type == "breadboard-full")
            add(net, {number(rail + std::to_string(SPLIT_AFTER)), number(rail + std::to_string(SPLIT_AFTER + 1))}, "flat");
    }

    [[nodiscard]] int number(const std::string &hole) const { return int(m_ground.holes.places.find(hole)->second); }

    /** The nets from the one with the fewest groups, the shorter first; those on the rails before or after the others. */
    [[nodiscard]] std::vector<int> in_order(bool rails_first) const {
        std::vector<std::tuple<bool, std::size_t, int, int>> all;
        for (int net = 0; net < int(m_netlist.nets.size()); ++net) {
            std::size_t groups = 0;
            int first = std::numeric_limits<int>::max(), last = 0;
            for (std::size_t group = 0; group < m_ground.nets.size(); ++group)
                if (m_ground.nets[group] == net) {
                    const int column = m_ground.places[m_ground.holes.joined[group].holes.front()].column;
                    ++groups;
                    first = std::min(first, column);
                    last = std::max(last, column);
                }
            if (groups > 1)
                all.emplace_back(is_on_rails(net) != rails_first, groups, last - first, net);
        }
        std::ranges::sort(all);
        std::vector<int> result;
        for (const auto &one : all)
            result.push_back(std::get<3>(one));
        return result;
    }

    [[nodiscard]] int open_in(const Cluster &cluster) const {
        int result = 0;
        for (const auto group : cluster.groups)
            result += m_ground.open_in(group);
        return result;
    }

    /** Joins all groups of a net: flat wires on each board, then flexible ones. */
    void join(int net) {
        std::vector<Cluster> clusters;
        for (std::size_t group = 0; group < m_ground.nets.size(); ++group)
            if (m_ground.nets[group] == net)
                clusters.push_back({.groups = {group}, .board = m_ground.places[m_ground.holes.joined[group].holes.front()].board});
        if (!is_on_rails(net))
            for (int board = 1; board <= m_ground.layout.boards; ++board)
                add_hubs(net, board, clusters);
        while (const auto from = next_flat(clusters)) {
            // Somewhere a hole has to stay open for what is still to come.
            const bool last = clusters.size() == 2;
            const int open = open_in(clusters[*from]);
            std::ranges::fill(m_wanted, -1);
            for (std::size_t at = 0; at < clusters.size(); ++at)
                if (at != *from && clusters[at].board == clusters[*from].board && (last || open + open_in(clusters[at]) > 2))
                    for (const auto group : clusters[at].groups)
                        m_wanted[group] = int(at);
            const auto path = sparing_way(clusters[*from]);
            if (path.empty()) {
                clusters[*from].stuck = true;
                continue;
            }
            const int to = m_wanted[m_ground.group(path.back())];
            add(net, path, "flat");
            unite(clusters, *from, std::size_t(to));
        }
        // Where the holes run out, an empty group anywhere takes the wires together; it has to bring the next wire, or there is no more to do.
        while (clusters.size() > 1 && (flexible(net, clusters) || (add_far_hub(net, clusters) && flexible(net, clusters)))) {
        }
        std::erase_if(clusters, [&](const Cluster &one) { return one.only_hub; });
        m_result.open += clusters.size() - 1;
        m_unfinished[std::size_t(net)] = false;
    }

    static void unite(std::vector<Cluster> &clusters, std::size_t from, std::size_t to) {
        clusters[to].groups.insert(clusters[to].groups.end(), clusters[from].groups.begin(), clusters[from].groups.end());
        clusters[to].stuck = false;
        clusters[to].only_hub = clusters[to].only_hub && clusters[from].only_hub;
        clusters.erase(clusters.begin() + std::ptrdiff_t(from));
    }

    /** The cluster that the next flat wire starts from: the one with the fewest open holes of those that share their board with another. */
    [[nodiscard]] std::optional<std::size_t> next_flat(const std::vector<Cluster> &clusters) const {
        std::optional<std::size_t> best;
        int fewest = 0;
        for (std::size_t at = 0; at < clusters.size(); ++at) {
            if (clusters[at].stuck || std::ranges::count(clusters, clusters[at].board, &Cluster::board) < 2)
                continue;
            if (const int open = open_in(clusters[at]); !best || open < fewest) {
                best = at;
                fewest = open;
            }
        }
        return best;
    }

    /** Leads a net over empty groups when its own have too few holes for all its wires. */
    void add_hubs(int net, int board, std::vector<Cluster> &clusters) {
        int count = 0, open = 0, columns = 0;
        for (const auto &cluster : clusters)
            if (cluster.board == board) {
                ++count;
                open += open_in(cluster);
                columns += m_ground.places[m_ground.holes.joined[cluster.groups.front()].holes.front()].column;
            }
        if (count < 2)
            return;
        const int middle = columns / count, more = std::ranges::any_of(clusters, [&](const Cluster &one) { return one.board != board; }) ? 1 : 0;
        while (open < (2 * (count - 1)) + more) {
            std::optional<std::size_t> best;
            int nearest = 0;
            for (std::size_t group = 0; group < m_ground.nets.size(); ++group) {
                const auto &place = m_ground.places[m_ground.holes.joined[group].holes.front()];
                if (place.rail || place.board != board || m_ground.nets[group] != NO_NET || m_ground.open_in(group) < SPARE_HOLES)
                    continue;
                if (const int away = std::abs(place.column - middle); !best || away < nearest) {
                    best = group;
                    nearest = away;
                }
            }
            if (!best)
                return;
            m_ground.nets[*best] = net;
            clusters.push_back({.groups = {*best}, .board = board, .only_hub = true});
            open += m_ground.open_in(*best);
            ++count;
        }
    }

    /** Adds the empty group with the most open holes, on any board, for flexible wires to meet on; false when there is none. */
    bool add_far_hub(int net, std::vector<Cluster> &clusters) {
        std::optional<std::size_t> best;
        for (std::size_t group = 0; group < m_ground.nets.size(); ++group)
            if (!m_ground.places[m_ground.holes.joined[group].holes.front()].rail && m_ground.nets[group] == NO_NET && m_ground.open_in(group) >= SPARE_HOLES &&
                (!best || m_ground.open_in(group) > m_ground.open_in(*best)))
                best = group;
        if (!best)
            return false;
        m_ground.nets[*best] = net;
        clusters.push_back({.groups = {*best}, .board = m_ground.places[m_ground.holes.joined[*best].holes.front()].board, .only_hub = true});
        return true;
    }

    /** Whether a wire may still have to go into a group. */
    [[nodiscard]] bool is_needed(std::size_t group) const { return m_ground.nets[group] >= 0 && m_unfinished[std::size_t(m_ground.nets[group])]; }

    /** The cheapest way that leaves a hole open in every group that still needs one: a wire along a column can take several at once. */
    std::vector<int> sparing_way(const Cluster &from) {
        m_spared.assign(m_spared.size(), false);
        while (true) {
            auto path = way(from);
            std::map<std::size_t, int> taken;
            for (std::size_t at = 1; at + 1 < path.size(); ++at)
                if (m_ground.states[std::size_t(path[at])].is_open())
                    ++taken[m_ground.group(path[at])];
            bool spares = true;
            for (const auto &[group, holes] : taken)
                if (is_needed(group) && holes >= m_ground.open_in(group)) {
                    m_spared[group] = true;
                    spares = false;
                }
            if (spares)
                return path;
        }
    }

    /** What it costs to lie over a hole; nothing when a wire cannot. */
    [[nodiscard]] std::optional<int> over(int hole, bool along, bool bend) const {
        const auto &state = m_ground.states[std::size_t(hole)];
        if (state.taken || state.covered || (along ? state.passed_along : state.passed_across) || (bend && (state.passed_along || state.passed_across)))
            return std::nullopt;
        int cost = state.passed_along || state.passed_across ? CROSSING : 0;
        if (const auto group = m_ground.group(hole); state.is_open() && is_needed(group)) {
            if (m_spared[group])
                return std::nullopt;
            const int open = m_ground.open_in(group);
            if (open < 2)
                return std::nullopt; // it is the last hole for a wire of that net
            cost += open < 4 ? OVER_NEEDED : STEP;
        }
        return cost;
    }

    /** The cheapest way for a flat wire to one of the wanted groups, hole by hole; empty when there is none. */
    std::vector<int> way(const Cluster &from) {
        std::ranges::fill(m_best, std::numeric_limits<int>::max());
        using Next = std::pair<int, int>; // the cost and the state: a hole and the way that leads to it
        std::priority_queue<Next, std::vector<Next>, std::greater<>> queue;
        const auto reach = [&](int hole, int way, int cost, int before) {
            const int next = m_ground.beside[std::size_t(hole)][std::size_t(way)];
            if (next < 0)
                return;
            const auto state = (std::size_t(next) * WAYS) + std::size_t(way);
            if (cost + STEP >= m_best[state])
                return;
            m_best[state] = cost + STEP;
            m_from[state] = before;
            queue.emplace(cost + STEP, int(state));
        };
        for (const auto group : from.groups)
            for (const auto hole : m_ground.holes.joined[group].holes)
                if (m_ground.states[hole].is_open())
                    for (int way = 0; way < WAYS; ++way)
                        reach(int(hole), way, 0, -1 - int(hole));
        while (!queue.empty()) {
            const auto [cost, state] = queue.top();
            queue.pop();
            if (cost > m_best[std::size_t(state)])
                continue;
            const int hole = state / WAYS, came = state % WAYS;
            if (m_ground.states[std::size_t(hole)].is_open() && m_wanted[m_ground.group(hole)] >= 0)
                return back(state);
            for (int way = 0; way < WAYS; ++way) {
                if (way != came && along_row(way) == along_row(came))
                    continue; // straight back
                if (const auto more = over(hole, along_row(came), way != came))
                    reach(hole, way, cost + *more + (way != came ? BEND : 0), state);
            }
        }
        return {};
    }

    [[nodiscard]] std::vector<int> back(int state) const {
        std::vector<int> result;
        while (state >= 0) {
            result.push_back(state / WAYS);
            state = m_from[std::size_t(state)];
        }
        result.push_back(-1 - state);
        std::ranges::reverse(result);
        return result;
    }

    /** Whether a wire changes its direction at a hole; a step to a rail may lean a little. */
    [[nodiscard]] bool bends(int before, int at, int after) const {
        const auto &a = m_ground.places[std::size_t(before)], &b = m_ground.places[std::size_t(at)], &c = m_ground.places[std::size_t(after)];
        return (long(b.x - a.x) * (c.y - b.y)) != (long(c.x - b.x) * (b.y - a.y));
    }

    void add(int net, const std::vector<int> &path, const char *style) {
        const auto &one = m_netlist.nets[std::size_t(net)];
        Wire wire{.from = name(path.front()), .to = name(path.back()), .bends = {}, .style = style, .colour = wire_colour(&one), .net = one.id};
        m_ground.states[std::size_t(path.front())].taken = m_ground.states[std::size_t(path.back())].taken = true;
        for (std::size_t at = 1; at + 1 < path.size(); ++at) {
            auto &state = m_ground.states[std::size_t(path[at])];
            for (const auto &[a, b] : {std::pair(path[at - 1], path[at]), std::pair(path[at], path[at + 1])}) {
                const bool along = m_ground.places[std::size_t(a)].y == m_ground.places[std::size_t(b)].y;
                (along ? state.passed_along : state.passed_across) = true;
            }
            if (bends(path[at - 1], path[at], path[at + 1]))
                wire.bends.push_back(name(path[at]));
        }
        m_ground.layout.wires.push_back(std::move(wire));
    }

    /** Joins the two clusters with the nearest open holes by a flexible wire; false when no two have one. */
    bool flexible(int net, std::vector<Cluster> &clusters) {
        std::optional<std::tuple<long, int, int, std::size_t, std::size_t>> best;
        const auto open_holes = [&](const Cluster &cluster) {
            std::vector<int> result;
            for (const auto group : cluster.groups)
                for (const auto hole : m_ground.holes.joined[group].holes)
                    if (m_ground.states[hole].is_open())
                        result.push_back(int(hole));
            return result;
        };
        std::vector<std::vector<int>> open;
        for (const auto &cluster : clusters)
            open.push_back(open_holes(cluster));
        for (std::size_t a = 0; a < clusters.size(); ++a)
            for (std::size_t b = a + 1; b < clusters.size(); ++b) {
                if (clusters.size() > 2 && open[a].size() + open[b].size() < 3)
                    continue;
                for (const int from : open[a])
                    for (const int to : open[b]) {
                        const auto &one = m_ground.places[std::size_t(from)], &other = m_ground.places[std::size_t(to)];
                        const long right = one.x - other.x, up = one.y - other.y;
                        if (const std::tuple next{(right * right) + (up * up), from, to, a, b}; !best || next < *best)
                            best = next;
                    }
            }
        if (!best)
            return false;
        const auto [away, from, to, a, b] = *best;
        add(net, {from, to}, "flexible");
        m_result.flexible += m_ground.places[std::size_t(from)].board == m_ground.places[std::size_t(to)].board ? 1 : 0;
        unite(clusters, b, a);
        return true;
    }

    Ground &m_ground;
    const Standings &m_standings;
    const Netlist &m_netlist;
    std::vector<int> m_best, m_from; ///< By hole and way, what it costs to come there, and from where.
    std::vector<int> m_wanted;       ///< By group, the cluster it belongs to when the wire may end there.
    std::vector<bool> m_spared;      ///< By group, whether no wire may lie over its holes.
    std::vector<bool> m_unfinished;  ///< By net, whether it may still need holes.
    Wired m_result;
};

} // namespace

Wired wire_all(Ground &ground, const Standings &standings, const Netlist &netlist, const WiringOrder &order, const std::function<bool()> &stop) {
    return Wirer(ground, standings, netlist).run(order, stop);
}

} // namespace core::electronics::maker
