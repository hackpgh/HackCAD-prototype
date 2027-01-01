#include "core/electronics/route_assist.h"

#include "core/electronics/board_check.h"
#include "core/electronics/copper.h"
#include "core/electronics/jumper.h"
#include "core/electronics/links.h"
#include "core/electronics/make_room.h"
#include "core/electronics/route_map.h"
#include "core/units.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;
using Stop = std::function<bool()>;

constexpr double MOST_CELLS = 12e6;  ///< Points on one layer: a board of about 340 x 340 mm.
constexpr double WITHOUT_VIAS = 1.5; ///< A way without vias may be so many times as long (C4).
constexpr double ACROSS = 0.004;     ///< How much closer a step across comes than its two ends.
constexpr int ATTEMPTS = 30;         ///< At pushing traces aside for one connection.
constexpr int ORDERS = 4;            ///< In which the connections of a net, or the nets of a board, are tried.
constexpr double BESIDE = 0.08;  ///< The second pad of a jumper lies between the points of the grid: at most so far from one.
constexpr int TRIES = 12;        ///< Places for a jumper of one length that are laid and checked.
constexpr double CLOSE = 0.0005; ///< Less than this is a matter of rounding for the design check.
constexpr double EXACT = 1e-7;   ///< What only the arithmetic makes of it: what is suggested does not use the other.
constexpr std::string_view NEW = "new-"; ///< Begins the ID of new copper until the command gives it one.

bool is_new(const std::string &item) { return item.starts_with(NEW); }

double apart(const Airwire &wire) {
    return wire.start && wire.end ? std::hypot(wire.start->x - wire.end->x, wire.start->y - wire.end->y) : 0;
}

/** The faults of a board, each by what it is and between which items, with what was measured. */
using Faults = std::map<std::tuple<std::string, std::vector<std::string>>, double>;

struct State {
    Faults faults;
    std::map<std::string, std::size_t> open; ///< By net.
    std::size_t joined = 0;
    std::size_t tight = 0; ///< Pairs of copper that are too close, however little it is.
};

State state_of(const Model &model, const Layout &layout) {
    State state;
    const auto checked = check_board(model, layout);
    const auto *found = std::get_if<Checked>(&checked);
    if (!found)
        return state;
    for (const auto &one : found->errors) {
        auto items = one.items;
        std::sort(items.begin(), items.end());
        state.faults.emplace(std::tuple(one.kind, items), one.measured.value_or(0));
    }
    for (const auto &one : found->unrouted)
        ++state.open[one.net];
    const auto parts = placed_parts(model, layout);
    const auto copper = copper_of(layout, parts);
    state.joined = differences(model, parts, copper).extras.size();
    const auto clearance = rules_of(layout.board).clearance;
    const auto pairs = couples_within(copper, clearance);
    state.tight = std::size_t(std::count_if(pairs.begin(), pairs.end(), [&](const Couple &one) {
        return !same_net(copper[one.first], copper[one.second]) && gap_between(copper[one.first], copper[one.second]).distance < clearance - EXACT;
    }));
    return state;
}

std::optional<std::string> worse(const State &before, const State &after) {
    for (const auto &[what, measured] : after.faults)
        if (const auto old = before.faults.find(what); old == before.faults.end() || measured < old->second - CLOSE)
            return "The design check would find a new fault at " + std::get<1>(what).front() + ".";
    for (const auto &[net, count] : after.open)
        if (const auto old = before.open.find(net); old == before.open.end() || count > old->second)
            return "A connection that is made now would be open.";
    if (after.tight > before.tight)
        return "Copper would be closer than the bit can mill.";
    if (after.joined > before.joined)
        return "Nets that are apart now would be joined.";
    return std::nullopt;
}

/** What a finished board has that the board before had not. */
RouteChange change_between(const Board &before, const Board &after) {
    RouteChange change;
    const auto gone = [&](const auto &olds, const auto &news) {
        for (const auto &old : olds)
            if (std::none_of(news.begin(), news.end(), [&](const auto &one) { return one.id == old.id; }))
                change.remove.push_back(old.id);
    };
    gone(before.traces, after.traces);
    gone(before.vias, after.vias);
    for (const auto &trace : after.traces) {
        const auto old = std::find_if(before.traces.begin(), before.traces.end(), [&](const Trace &one) { return one.id == trace.id; });
        const auto same = [](Point2 a, Point2 b) { return a.x == b.x && a.y == b.y; };
        if (old == before.traces.end())
            change.traces.push_back(trace);
        else if (!std::equal(old->points.begin(), old->points.end(), trace.points.begin(), trace.points.end(), same))
            change.moved.push_back({trace.id, trace.points});
    }
    std::copy_if(after.vias.begin(), after.vias.end(), std::back_inserter(change.vias), [](const Via &one) { return is_new(one.id); });
    return change;
}

class Assist {
public:
    Assist(const Model &model, const Layout &layout, BoardShape shape, const Stop &stop)
        : m_model(model), m_before(layout), m_ground{std::move(shape), placed_parts(model, layout), rules_of(layout.board)}, m_stop(stop) {}

    RouteSuggestion one_net(const std::string &net) {
        RouteSuggestion result;
        std::set<std::string> first; // the connections that found no way before go first
        for (int order = 0; order < ORDERS; ++order) {
            Layout now = m_before;
            const auto routed = all_of(now, net, first);
            if (stopped())
                return {.change = {}, .stopped = true};
            if (!m_open) {
                result.open = m_absent;
                result.routed = routed;
                result.change = change_between(m_before.board, now.board);
                return result;
            }
            if (order == 0)
                result.open = {*m_open};
            if (m_open->reason == "no_copper" || routed == 0 || !first.insert(m_open->from + " " + m_open->to).second)
                return result;
        }
        return result;
    }

    RouteSuggestion tidy() {
        Layout bare = m_before;
        std::map<std::string, double> nets; // those that have a trace to draw anew, and how long they are
        for (const auto &trace : bare.board.traces)
            if (!trace.locked && std::ranges::find(bare.board.jumpers, trace.net, &Jumper::net) == bare.board.jumpers.end()) // the copper to a jumper stays
                nets[trace.net] = 0;
        std::erase_if(bare.board.traces, [&](const Trace &one) { return !one.locked && nets.contains(one.net); });
        std::erase_if(bare.board.vias, [&](const Via &one) { return !one.locked && nets.contains(one.net); });
        for (const auto &wire : opens(bare))
            if (const auto net = nets.find(wire.net); net != nets.end())
                net->second += apart(wire);
        std::vector<std::string> order;
        for (const auto &[net, length] : nets)
            order.push_back(net);
        std::stable_sort(order.begin(), order.end(), [&](const auto &a, const auto &b) { return nets[a] < nets[b]; });
        const auto before = state_of(m_model, m_before);
        RouteSuggestion result;
        double best = weight_of(m_before.board);
        for (int attempt = 0; attempt < ORDERS && !nets.empty(); ++attempt) {
            Layout now = bare;
            std::size_t routed = 0;
            std::optional<std::string> failed;
            for (const auto &net : order) {
                routed += all_of(now, net, {});
                if (stopped())
                    return {.change = {}, .stopped = true};
                if (m_open && !failed)
                    failed = net;
            }
            if (const double weight = weight_of(now.board); weight < best - RouteGrid::STEP && !worse(before, state_of(m_model, now))) {
                best = weight;
                result.routed = routed;
                result.change = change_between(m_before.board, now.board);
            }
            if (!failed || *failed == order.front())
                break;
            const auto place = std::find(order.begin(), order.end(), *failed);
            std::rotate(order.begin(), place, place + 1);
        }
        return result;
    }

    /** Makes connections of a net until no more of them are open than `most`. */
    RouteSuggestion again(const std::string &net, std::size_t most) {
        RouteSuggestion result;
        Layout now = m_before;
        while (!stopped()) {
            auto wires = opens(now);
            std::erase_if(wires, [&](const Airwire &one) { return one.net != net; });
            if (wires.size() <= most) {
                result.change = change_between(m_before.board, now.board);
                return result;
            }
            std::ranges::stable_sort(wires, {}, apart);
            if (!std::ranges::any_of(wires, [&](const Airwire &one) { return one.start && one.end && connect(now, one); })) {
                if (m_open)
                    result.open = {*m_open};
                break;
            }
            ++result.routed;
        }
        result.stopped = stopped();
        return result;
    }

    /** The shortest jumper for an open connection: each end has a part of the board that its copper can reach, and one pad lies in each. */
    JumperSuggestion jumper_for(const Airwire &wire, JumperPads pads) {
        JumperSuggestion result;
        const auto copper = copper_of(m_before, m_ground.parts);
        const auto ends = ends_of(copper, wire);
        if (ends.start.empty() || ends.end.empty()) {
            result.problem = (ends.start.empty() ? wire.from : wire.to) + " has no copper on this board.";
            return result;
        }
        auto wish = wish_for(m_before, wire);
        wish.vias = false;
        wish.margin = ACROSS;
        const auto map = map_of(m_ground, m_before, copper, wish);
        auto ring = wish;
        ring.bottom = ring.top = false;
        ring.vias = true;
        ring.margin = BESIDE;
        ring.drill = pads.drill;
        ring.size = pads.size;
        const auto room = map_of(m_ground, m_before, copper, ring);
        std::map<std::pair<std::size_t, bool>, Point2> middles;
        const auto starts = spots(map, ends.start, middles), targets = spots(map, ends.end, middles);
        const auto reached = [&](const std::vector<RouteSpot> &from) { return places_for(map, room, from); };
        const auto from = reached(starts), to = reached(targets);
        if (stopped())
            return {.jumper = {}, .change = {}, .problem = {}, .stopped = true};
        for (const auto &[reach, pin] : {std::pair(&from, &wire.from), std::pair(&to, &wire.to)})
            if (std::ranges::all_of(*reach, [](const Reach &one) { return one.cost == NO_WAY; })) {
                result.problem = "There is no room for a pad of " + show_mm(pads.size) + " mm" + " that " + *pin + " can reach.";
                return result;
            }
        const auto before = state_of(m_model, m_before);
        for (int steps = 1; steps <= MOST_JUMPER_STEPS && !stopped(); ++steps) {
            auto places = spans(map.grid, from, to, steps * JUMPER_STEP);
            for (int tried = 0; tried < TRIES && !places.empty() && !stopped();) {
                std::ranges::pop_heap(places, dearer);
                const auto place = places.back();
                places.pop_back();
                Jumper jumper{.id = std::string(NEW) + "jumper", .net = wire.net, .from = map.grid.at(place.cell), .to = place.end, .drill = pads.drill, .size = pads.size};
                if (!free_above(jumper))
                    continue;
                ++tried;
                Layout now = m_before;
                now.board.jumpers.push_back(jumper);
                if (!lead(now, map, starts, {place.cell, from[place.cell].top}, jumper.from, wire.net, middles) ||
                    !lead(now, map, targets, {place.last, to[place.last].top}, jumper.to, wire.net, middles))
                    continue;
                Layout kept = m_before;
                if (!keep(kept, std::move(now), before, wire.net))
                    continue;
                result.change = change_between(m_before.board, kept.board);
                result.jumper = std::move(jumper);
                return result;
            }
        }
        result.stopped = stopped();
        result.problem = "No jumper of up to 2.0 in fits between " + wire.from + " and " + wire.to + ": there is no place for its two pads and its wire. The board stays as it was.";
        return result;
    }

private:
    /** What it costs to lead copper to a place where a pad of a jumper has room, and on which layer. */
    struct Reach {
        std::uint32_t cost = NO_WAY;
        bool top = false;
    };
    /** A place for a jumper: the point of its first pad, and its second pad with the point next to it. */
    struct Span {
        std::uint32_t cost = 0;
        std::size_t cell = 0, last = 0;
        Point2 end;
    };
    static bool dearer(const Span &a, const Span &b) { return std::tie(a.cost, a.cell, a.last) > std::tie(b.cost, b.cell, b.last); }

    std::vector<Reach> places_for(const RouteMap &map, const RouteMap &room, const std::vector<RouteSpot> &starts) const {
        const auto count = map.grid.count();
        const auto costs = costs_from(map, starts, m_stop);
        std::vector<Reach> result(count);
        for (std::size_t cell = 0; cell < count; ++cell)
            if (!room.vias->blocked(cell)) {
                const bool top = costs[cell + count] < costs[cell];
                const auto cost = costs[cell + (top ? count : 0)];
                result[cell] = {cost == NO_WAY ? NO_WAY : cost + room.vias->of(cell), top};
            }
        return result;
    }

    /** All places for a jumper of a length along or across the board, as a heap with the cheapest in front. */
    static std::vector<Span> spans(const RouteGrid &grid, const std::vector<Reach> &from, const std::vector<Reach> &to, double length) {
        std::vector<Span> result;
        for (std::size_t cell = 0; cell < from.size(); ++cell) {
            if (from[cell].cost == NO_WAY)
                continue;
            const auto at = grid.at(cell);
            for (const auto &way : {Point2{1, 0}, Point2{-1, 0}, Point2{0, 1}, Point2{0, -1}}) {
                const Point2 end{at.x + way.x * length, at.y + way.y * length};
                const auto last = grid.nearest(end);
                const auto there = grid.at(last);
                if (std::hypot(there.x - end.x, there.y - end.y) < RouteGrid::STEP && to[last].cost != NO_WAY)
                    result.push_back({from[cell].cost + to[last].cost, cell, last, end});
            }
        }
        std::ranges::make_heap(result, dearer);
        return result;
    }

    /** Whether its wire lies over no part and no other wire. */
    [[nodiscard]] bool free_above(const Jumper &jumper) const {
        const auto wire = wire_of(jumper);
        const bool top = wires_on_top(m_before);
        return std::ranges::none_of(m_ground.parts, [&](const PlacedPart &part) { return part.spot.top == top && overlap(wire.core, part.outline); }) &&
               std::ranges::none_of(m_before.board.jumpers, [&](const Jumper &one) { return overlap(wire.core, wire_of(one).core); });
    }

    /** Leads copper from some spots to a pad of a jumper. */
    bool lead(Layout &now, const RouteMap &map, const std::vector<RouteSpot> &starts, RouteSpot pad, Point2 at, const std::string &net,
              std::map<std::pair<std::size_t, bool>, Point2> middles) {
        const auto way = find_way(map, starts, {pad}, {}, m_stop);
        if (!way)
            return false;
        middles.insert_or_assign({pad.cell, pad.top}, at);
        lay(now, map, *way, net, middles);
        return true;
    }

    [[nodiscard]] bool stopped() const { return m_stop && m_stop(); }

    /** Millimetres of trace that is not locked; a via counts as 5. */
    static double weight_of(const Board &board) {
        double sum = 0;
        for (const auto &trace : board.traces)
            for (std::size_t i = 1; i < trace.points.size() && !trace.locked; ++i)
                sum += std::hypot(trace.points[i].x - trace.points[i - 1].x, trace.points[i].y - trace.points[i - 1].y);
        for (const auto &via : board.vias)
            sum += via.locked ? 0 : 5;
        return sum;
    }

    [[nodiscard]] std::vector<Airwire> opens(const Layout &layout) const { return differences(m_model, m_ground.parts, copper_of(layout, m_ground.parts)).open; }

    /**
     * Makes the open connections of a net one by one; returns how many, and leaves the first that has no way in `m_open`. Those to a
     * part that is not on this board stay, in `m_absent`.
     */
    std::size_t all_of(Layout &now, const std::string &net, const std::set<std::string> &first) {
        m_open.reset();
        m_absent.clear();
        std::size_t made = 0;
        while (!stopped()) {
            auto wires = opens(now);
            std::erase_if(wires, [&](const Airwire &one) { return one.net != net; });
            const auto absent = std::stable_partition(wires.begin(), wires.end(), [](const Airwire &one) { return one.start && one.end; });
            m_absent.clear();
            for (auto one = absent; one != wires.end(); ++one)
                m_absent.push_back({.from = one->from, .to = one->to, .reason = "unplaced", .nets = {}, .pins = {}});
            wires.erase(absent, wires.end());
            if (wires.empty())
                break;
            const auto rank = [&](const Airwire &one) { return std::tuple(first.contains(one.from + " " + one.to) ? 0 : 1, apart(one), one.from, one.to); };
            const auto next = std::min_element(wires.begin(), wires.end(), [&](const Airwire &a, const Airwire &b) { return rank(a) < rank(b); });
            if (!connect(now, *next))
                break;
            ++made;
        }
        return made;
    }

    /** Where a way can start or end: the middle of each pad and via, and along each trace, of some pieces of copper. */
    static std::vector<RouteSpot> spots(const RouteMap &map, const std::vector<const Copper *> &copper, std::map<std::pair<std::size_t, bool>, Point2> &middles) {
        std::vector<RouteSpot> result;
        for (const auto *one : copper)
            for (const bool top : {false, true}) {
                if (!(top ? one->top : one->bottom) || !map.layers[top])
                    continue;
                const auto add = [&](std::size_t cell) {
                    if (!map.layers[top]->blocked(cell))
                        result.push_back({cell, top});
                };
                if (one->kind == Copper::Kind::trace) {
                    for (const auto &piece : one->shapes)
                        map.grid.each_near({piece.core, 0}, RouteGrid::STEP * 0.7072, [&](std::size_t cell, double) { add(cell); });
                    continue;
                }
                const auto box = box_of(one->shapes.front());
                const Point2 middle{(box.low.x + box.high.x) / 2, (box.low.y + box.high.y) / 2};
                if (const auto cell = map.grid.nearest(middle); !map.layers[top]->blocked(cell)) {
                    add(cell);
                    middles.emplace(std::pair(cell, top), middle);
                } else
                    map.grid.each_near(one->shapes.front(), 1e-6, [&](std::size_t inside, double) { add(inside); });
            }
        return result;
    }

    struct Ends {
        std::vector<const Copper *> start, end;
    };

    /** The copper that is joined to one pin of a connection, and that of the other pieces of its net that have a pin. */
    static Ends ends_of(const std::vector<Copper> &copper, const Airwire &wire) {
        std::vector<const Copper *> own;
        for (const auto &one : copper)
            if (one.net == wire.net)
                own.push_back(&one);
        Sets sets(own.size());
        for (std::size_t i = 0; i < own.size(); ++i)
            for (std::size_t k = i + 1; k < own.size(); ++k)
                if (same_layer(*own[i], *own[k]) && gap_between(*own[i], *own[k]).distance <= 0)
                    sets.join(i, k);
        for (std::size_t i = 1; i < own.size(); ++i) // the wire of a jumper
            if (own[i]->kind == Copper::Kind::via && !own[i]->part.empty() && own[i]->part == own[i - 1]->part && own[i - 1]->kind == Copper::Kind::via)
                sets.join(i - 1, i);
        std::set<std::size_t> starts, pinned;
        for (std::size_t i = 0; i < own.size(); ++i)
            if (own[i]->kind == Copper::Kind::pad) {
                pinned.insert(sets.of(i));
                if (own[i]->item == wire.from)
                    starts.insert(sets.of(i));
            }
        Ends ends;
        for (std::size_t i = 0; i < own.size(); ++i)
            if (starts.contains(sets.of(i)))
                ends.start.push_back(own[i]);
            else if (pinned.contains(sets.of(i)))
                ends.end.push_back(own[i]);
        return ends;
    }

    /** The cheapest way, with vias only when one without is much longer (C4). */
    std::optional<RouteWay> way_for(const RouteMap &map, const Ends &ends, std::map<std::pair<std::size_t, bool>, Point2> &middles) const {
        const auto starts = spots(map, ends.start, middles), targets = spots(map, ends.end, middles);
        auto flat = find_way(map, starts, targets, {}, m_stop);
        if (!map.vias || stopped())
            return flat;
        RouteLimits limits{.vias = true};
        if (flat)
            limits.longest = flat->length / WITHOUT_VIAS + 1;
        auto through = find_way(map, starts, targets, limits, m_stop);
        return through && (!flat || flat->length > WITHOUT_VIAS * through->length) ? through : flat;
    }

    /** Puts a way on a board as traces and vias that are not locked; returns their IDs. */
    std::set<std::string> lay(Layout &now, const RouteMap &map, const RouteWay &way, const std::string &net, const std::map<std::pair<std::size_t, bool>, Point2> &middles) {
        std::set<std::string> made;
        const auto id = [&] { return *made.insert(std::string(NEW) + std::to_string(++m_count)).first; };
        std::vector<Point2> points;
        const auto middle = [&](const RouteSpot &spot) {
            const auto found = middles.find({spot.cell, spot.top});
            if (found != middles.end() && (points.empty() || std::hypot(points.back().x - found->second.x, points.back().y - found->second.y) > 1e-6))
                points.push_back(found->second);
        };
        const auto finish = [&](bool top) {
            if (points.size() > 1)
                now.board.traces.push_back({.id = id(), .net = net, .top = top, .width = m_ground.rules.width, .points = points, .locked = false});
            points.clear();
        };
        middle(way.corners.front());
        for (std::size_t i = 0; i < way.corners.size(); ++i) {
            const auto &corner = way.corners[i];
            const auto at = map.grid.at(corner.cell);
            if (i > 0 && way.corners[i - 1].top != corner.top) {
                finish(way.corners[i - 1].top);
                now.board.vias.push_back({.id = id(), .net = net, .at = at, .drill = VIA_DRILL, .size = VIA_SIZE, .locked = false});
            }
            if (points.empty() || std::hypot(points.back().x - at.x, points.back().y - at.y) > 1e-6)
                points.push_back(at);
        }
        middle(way.corners.back());
        finish(way.corners.back().top);
        return made;
    }

    RouteWish wish_for(const Layout &now, const Airwire &wire) const {
        const bool two = now.board.copper > 1;
        return {.net = wire.net, .width = m_ground.rules.width, .bottom = true, .top = two, .vias = two, .through = wire.start.value_or(Point2{})};
    }

    bool connect(Layout &now, const Airwire &wire) {
        const auto copper = copper_of(now, m_ground.parts);
        const auto ends = ends_of(copper, wire);
        if (ends.start.empty() || ends.end.empty()) {
            m_open = NotRouted{.from = wire.from, .to = wire.to, .reason = "no_copper", .nets = {}, .pins = {}};
            return false;
        }
        const auto before = state_of(m_model, now);
        if (straight(now, wire, copper, ends, before) || (!stopped() && pushing(now, wire, copper, ends, before)))
            return true;
        if (!stopped())
            m_open = in_the_way(now, wire, copper, ends);
        return false;
    }

    /** Keeps a board on which the connection is made and nothing is worse. */
    bool keep(Layout &now, Layout tried, const State &before, const std::string &net) const {
        const auto after = state_of(m_model, tried);
        const auto open = after.open.find(net);
        if (worse(before, after) || (open != after.open.end() && open->second >= before.open.at(net)))
            return false;
        now = std::move(tried);
        return true;
    }

    /** A way that leaves all other copper where it is. */
    bool straight(Layout &now, const Airwire &wire, const std::vector<Copper> &copper, const Ends &ends, const State &before) {
        for (const double margin : {0.0, ACROSS}) {
            auto wish = wish_for(now, wire);
            wish.margin = margin;
            const auto map = map_of(m_ground, now, copper, wish);
            std::map<std::pair<std::size_t, bool>, Point2> middles;
            const auto way = way_for(map, ends, middles);
            if (!way || stopped())
                return false;
            Layout tried = now;
            lay(tried, map, *way, wire.net, middles);
            if (keep(now, std::move(tried), before, wire.net))
                return true;
        }
        return false;
    }

    /** A way for which unlocked traces make room (C2). A trace that cannot give way costs more the next time, and then blocks. */
    bool pushing(Layout &now, const Airwire &wire, const std::vector<Copper> &copper, const Ends &ends, const State &before) {
        if (std::none_of(now.board.traces.begin(), now.board.traces.end(), [&](const Trace &one) { return !one.locked && one.net != wire.net; }))
            return false;
        auto wish = wish_for(now, wire);
        wish.others = RouteWish::Others::push;
        wish.margin = ACROSS;
        for (int attempt = 0; attempt < ATTEMPTS && !stopped(); ++attempt) {
            const auto map = map_of(m_ground, now, copper, wish);
            std::map<std::pair<std::size_t, bool>, Point2> middles;
            const auto way = way_for(map, ends, middles);
            if (!way)
                return false;
            Layout tried = now;
            auto making = wish;
            making.settled = lay(tried, map, *way, wire.net, middles);
            const auto crossed = pushed_by(tried, making.settled);
            if (const auto failed = make_room(m_ground, tried, making, m_stop)) {
                ++wish.burdens[*failed];
                // One that failed for a trace pushed by another is not the only one to blame.
                if (!crossed.contains(*failed))
                    for (const auto &one : crossed)
                        ++wish.burdens[one];
                continue;
            }
            if (keep(now, std::move(tried), before, wire.net))
                return true;
            for (const auto &one : crossed)
                ++wish.burdens[one];
            if (crossed.empty())
                return false;
        }
        return false;
    }

    /** The unlocked traces that are too close to some copper. */
    [[nodiscard]] std::set<std::string> pushed_by(const Layout &layout, const std::set<std::string> &items) const {
        std::set<std::string> result;
        const auto copper = copper_of(layout, m_ground.parts);
        for (const auto &[a, b] : couples_within(copper, m_ground.rules.clearance)) {
            const bool first = items.contains(copper[a].item);
            if (first == items.contains(copper[b].item))
                continue;
            const auto &other = copper[first ? b : a];
            if (other.kind == Copper::Kind::trace && !same_net(copper[a], copper[b]) && gap_between(copper[a], copper[b]).distance < m_ground.rules.clearance - EXACT)
                result.insert(other.item);
        }
        return result;
    }

    /** What the best way crosses when all copper of other nets can be crossed (C5). */
    NotRouted in_the_way(const Layout &now, const Airwire &wire, const std::vector<Copper> &copper, const Ends &ends) {
        NotRouted result{.from = wire.from, .to = wire.to, .reason = "no_way", .nets = {}, .pins = {}};
        auto wish = wish_for(now, wire);
        wish.others = RouteWish::Others::cross;
        const auto map = map_of(m_ground, now, copper, wish);
        std::map<std::pair<std::size_t, bool>, Point2> middles;
        const auto way = find_way(map, spots(map, ends.start, middles), spots(map, ends.end, middles), {.vias = wish.vias}, m_stop);
        if (!way)
            return result;
        Layout tried = now;
        const auto made = lay(tried, map, *way, wire.net, middles);
        const auto all = copper_of(tried, m_ground.parts);
        std::set<std::string> fixed, loose, pins;
        for (const auto &one : all) {
            if (made.contains(one.item) || one.net == wire.net)
                continue;
            if (std::none_of(all.begin(), all.end(), [&](const Copper &own) {
                    return made.contains(own.item) && same_layer(own, one) && gap_between(own, one).distance < m_ground.rules.clearance - EXACT;
                }))
                continue;
            if (one.net.empty())
                pins.insert(one.item);
            else
                (pushable(now.board, {.net = {}, .others = RouteWish::Others::push}, one.item) ? loose : fixed).insert(one.net);
        }
        const auto &nets = fixed.empty() && pins.empty() ? loose : fixed;
        if (nets.empty() && pins.empty())
            return result;
        result.reason = "in_the_way";
        result.nets.assign(nets.begin(), nets.end());
        result.pins.assign(pins.begin(), pins.end());
        return result;
    }

    const Model &m_model;
    const Layout &m_before;
    RouteGround m_ground;
    const Stop &m_stop;
    std::optional<NotRouted> m_open;
    std::vector<NotRouted> m_absent;
    std::size_t m_count = 0;
};

std::vector<Airwire> open_wires(const Model &model, const Layout &layout) {
    const auto parts = placed_parts(model, layout);
    return differences(model, parts, copper_of(layout, parts)).open;
}

template <typename Result, typename Do> std::variant<Result, Refusal> assisted(const Model &model, const Layout &layout, const Stop &stop, Do run) {
    auto shape = shape_of(model, layout);
    if (auto *refused = std::get_if<Refusal>(&shape))
        return std::move(*refused);
    auto &form = std::get<BoardShape>(shape);
    if (form.width * form.height > MOST_CELLS * RouteGrid::STEP * RouteGrid::STEP)
        return Refusal{"This board is too large for route assist. It works on boards of up to 340 x 340 mm."};
    Assist assist(model, layout, std::move(form), stop);
    return run(assist);
}

} // namespace

std::variant<RouteSuggestion, Refusal> route_net(const Model &model, const Layout &layout, const std::string &net, const Stop &stop) {
    return assisted<RouteSuggestion>(model, layout, stop, [&](Assist &assist) { return assist.one_net(net); });
}

std::variant<RouteSuggestion, Refusal> tidy_routes(const Model &model, const Layout &layout, const Stop &stop) {
    return assisted<RouteSuggestion>(model, layout, stop, [](Assist &assist) { return assist.tidy(); });
}

std::vector<Airwire> opened(const Model &model, const Layout &before, const Layout &after, const std::string &net) {
    const auto open = [&](const Layout &layout) {
        auto wires = open_wires(model, layout);
        std::erase_if(wires, [&](const Airwire &one) { return one.net != net; });
        return wires;
    };
    const auto old = open(before);
    auto now = open(after);
    std::erase_if(now, [&](const Airwire &one) {
        return std::ranges::any_of(old, [&](const Airwire &same) { return same.from == one.from && same.to == one.to; });
    });
    return now;
}

std::variant<JumperSuggestion, Refusal> find_jumper(const Model &model, const Layout &layout, const std::string &from, const std::string &to, JumperPads pads,
                                                    const Stop &stop) {
    const auto wires = open_wires(model, layout);
    const auto wire = std::ranges::find_if(wires, [&](const Airwire &one) { return (one.from == from && one.to == to) || (one.from == to && one.to == from); });
    if (wire == wires.end())
        return Refusal{"The connection from " + from + " to " + to + " is not open on this board."};
    if (!wire->start || !wire->end)
        return Refusal{"A part of this connection is not on the board yet. Place it first."};
    return assisted<JumperSuggestion>(model, layout, stop, [&](Assist &assist) { return assist.jumper_for(*wire, pads); });
}

std::variant<RouteSuggestion, Refusal> route_again(const Model &model, const Layout &before, const Layout &without, const std::string &net, const Stop &stop) {
    const auto old = open_wires(model, before);
    const auto most = std::size_t(std::ranges::count(old, net, &Airwire::net));
    return assisted<RouteSuggestion>(model, without, stop, [&](Assist &assist) { return assist.again(net, most); });
}

std::optional<std::string> made_worse(const Model &model, const Layout &before, const Layout &after) { return worse(state_of(model, before), state_of(model, after)); }

} // namespace core::electronics
