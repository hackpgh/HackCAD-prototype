#include "core/electronics/breadboard_place.h"

#include "core/electronics/legs.h"
#include "core/electronics/placed.h"
#include "core/electronics/rail_nets.h"
#include "core/library/electronic.h"
#include "core/library/part.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace core::electronics::maker {
namespace {

using kernel::Point2;

constexpr int LEAD_WIDTH = 300;       ///< Half of the room that a bent lead takes, in micrometres.
constexpr int MIDDLE_COLUMN = 32;     ///< Of the full breadboard on which the ways to stand are tried.
constexpr int MORE_SPAN = 4;          ///< How many holes farther than necessary bent leads may reach.
constexpr int GAP_HOLES = 3;          ///< From row `e` to row `f`, in holes.

Layout full_breadboard() {
    Layout layout;
    layout.type = "breadboard-full";
    std::tie(layout.columns, layout.rows) = *fixed_size(layout.type);
    return layout;
}

Square around(const std::vector<Point2> &points) {
    Square result{std::numeric_limits<int>::max(), std::numeric_limits<int>::max(), std::numeric_limits<int>::min(), std::numeric_limits<int>::min()};
    for (const auto &point : points) {
        const int x = micrometres(point.x), y = micrometres(point.y);
        result = {std::min(result.left, x), std::min(result.bottom, y), std::max(result.right, x), std::max(result.top, y)};
    }
    return result;
}

/** The ways in which one part can stand on a breadboard without anything else. */
class Trial {
public:
    Trial(const Model &model, std::string part, const library::Electronic &electronic)
        : m_model(model), m_part(std::move(part)), m_electronic(electronic), m_ground(full_breadboard()) {
        if (has_bent_leads(electronic))
            bent();
        else
            for (const int rotation : {0, 90, 180, 270})
                for (int row = 0; row < ROWS; ++row)
                    add({.middle = {}, .hole = name(row, MIDDLE_COLUMN), .to_hole = {}, .rotation = rotation});
    }

    std::vector<Stand> stands;
    bool joined = false; ///< The board would join legs in some way that was tried.

private:
    static std::string name(int row, int column) { return row_name(row) + std::to_string(column); }

    /** Along a row, or across the gap, no farther apart than they have to be. */
    void bent() {
        const int least = std::max(1, int(std::ceil((m_electronic.leads->shortest / PITCH) - 0.01)));
        const int most = std::min(least + MORE_SPAN, int(std::floor((m_electronic.leads->longest / PITCH) + 0.01)));
        for (int row = 0; row < ROWS; ++row)
            for (int span = least; span <= most; ++span)
                for (const int way : {1, -1})
                    add({.middle = {}, .hole = name(row, MIDDLE_COLUMN), .to_hole = name(row, MIDDLE_COLUMN + (way * span)), .rotation = {}});
        for (int low = 0; low < ROWS_BELOW_GAP; ++low)
            for (int high = ROWS_BELOW_GAP; high < ROWS; ++high)
                if (const int span = high - low - 1 + GAP_HOLES; span >= least && span <= std::max(most, least + GAP_HOLES))
                    for (const auto &[from, to] : {std::pair(low, high), std::pair(high, low)})
                        add({.middle = {}, .hole = name(from, MIDDLE_COLUMN), .to_hole = name(to, MIDDLE_COLUMN), .rotation = {}});
    }

    void add(const Aim &aim) {
        const auto fitted = fit(m_model, m_ground.layout, m_part, aim);
        if (!fitted)
            return;
        if (fitted->reason == "shorted" || fitted->reason == "not_straddling") {
            joined = true;
            return;
        }
        if (!fitted->reason.empty() || std::ranges::any_of(fitted->legs, [](const Leg &leg) { return leg.hole.empty() || !rail_of(leg.hole).empty(); }))
            return;
        Stand stand{.legs = {}, .rotation = fitted->placement.rotation, .bodies = {}, .covered = {}};
        const auto &first = *m_ground.holes.named(fitted->legs.front().hole);
        std::vector<Point2> leads;
        for (const auto &leg : fitted->legs) {
            const auto &hole = *m_ground.holes.named(leg.hole);
            const auto &place = m_ground.places[m_ground.holes.places.find(leg.hole)->second];
            stand.legs.push_back({.pin = leg.pin, .row = place.row, .column = place.column - MIDDLE_COLUMN});
            leads.push_back(hole.at);
        }
        const auto &spot = *fitted->placement.spot;
        std::vector<Point2> outline;
        for (const auto &point : m_electronic.outline)
            outline.push_back(on_board(spot, stand.rotation, point));
        const int left = -micrometres(first.at.x);
        if (!outline.empty())
            stand.bodies.push_back(around(outline).moved(left, 0));
        if (has_bent_leads(m_electronic)) {
            auto line = around(leads);
            line = {line.left - LEAD_WIDTH, line.bottom - LEAD_WIDTH, line.right + LEAD_WIDTH, line.top + LEAD_WIDTH};
            stand.bodies.push_back(line.moved(left, 0));
        }
        for (const auto &port : m_electronic.ports) {
            const auto out = on_board({.at = {0, 0}, .height = {}}, stand.rotation, port.direction);
            stand.ports_left &= out.x < -0.5;
        }
        cover(stand, first);
        stands.push_back(std::move(stand));
    }

    void cover(Stand &stand, const Hole &first) const {
        for (const auto &place : m_ground.places)
            if (!place.rail && std::ranges::any_of(stand.bodies, [&](const Square &body) { return body.moved(micrometres(first.at.x), 0).has(place.x, place.y, REACH); }))
                stand.covered.emplace_back(place.row, place.column - MIDDLE_COLUMN);
    }

    const Model &m_model;
    std::string m_part;
    const library::Electronic &m_electronic;
    Ground m_ground;
};

/** Finds the cheapest place for one part after the other. */
class Seating {
public:
    Seating(Ground &ground, const Standings &standings)
        : m_ground(ground), m_standings(standings), m_groups(standings.pins.size()), m_pins(ground.nets.size(), 0), m_seated(standings.parts.size(), false) {}

    /** The number of the part that comes next; nothing when all are done. */
    [[nodiscard]] std::optional<std::size_t> next() const {
        std::optional<std::size_t> best;
        std::pair<std::size_t, std::size_t> most;
        for (std::size_t at = 0; at < m_seated.size(); ++at) {
            if (m_seated[at])
                continue;
            const auto &part = m_standings.parts[at];
            std::size_t shared = 0;
            std::set<int> nets;
            for (const auto &[pin, net] : part.nets)
                if (!is_on_rails(net) && !m_groups[std::size_t(net)].empty() && nets.insert(net).second)
                    ++shared;
            // Controllers first, then other chips, each from the largest; then whatever belongs to most of what stands already.
            const std::pair<std::size_t, std::size_t> rank{part.two_rows ? (part.controller ? 2000 : 1000) + part.stands->front().legs.size() : 0, shared};
            if (!best || rank > most) {
                best = at;
                most = rank;
            }
        }
        return best;
    }

    void skip(std::size_t part) { m_seated[part] = true; }

    std::optional<Seat> seat(std::size_t number) {
        m_seated[number] = true;
        const auto &part = m_standings.parts[number];
        std::optional<Seat> best;
        long least = std::numeric_limits<long>::max();
        for (int board = 1; board <= m_ground.layout.boards; ++board)
            for (std::size_t stand = 0; stand < part.stands->size(); ++stand)
                for (int column = 1; column <= m_ground.layout.columns; ++column)
                    if (const auto cost = cost_of(part, (*part.stands)[stand], board, column); cost && *cost < least) {
                        least = *cost;
                        best = Seat{.part = number, .stand = stand, .board = board, .column = column};
                    }
        if (best)
            take(part, (*part.stands)[best->stand], *best);
        return best;
    }

private:
    [[nodiscard]] bool is_on_rails(int net) const { return net == m_standings.supply || net == m_standings.ground; }

    [[nodiscard]] static int net_at(const Standing &part, const std::string &pin) {
        const auto found = part.nets.find(pin);
        return found == part.nets.end() ? LONE_PIN : found->second;
    }

    [[nodiscard]] Square moved(const Square &body, int board, int column) const {
        const auto &first = m_ground.places[std::size_t(m_ground.hole(board, 0, column))];
        return body.moved(first.x, m_ground.places[std::size_t(m_ground.hole(board, 0, 1))].y - m_first_row);
    }

    /** What a part costs at a place; nothing when it cannot stand there. */
    [[nodiscard]] std::optional<long> cost_of(const Standing &part, const Stand &stand, int board, int column) const {
        // The same groups come up again and again, so what they would carry is kept in a short list.
        struct Carries {
            std::size_t group;
            int net, legs, covered;
        };
        std::array<Carries, 128> carries;
        std::size_t count = 0;
        const auto at_group = [&](std::size_t group) -> Carries * {
            for (std::size_t at = 0; at < count; ++at)
                if (carries[at].group == group)
                    return &carries[at];
            if (count == carries.size())
                return nullptr;
            carries[count] = {.group = group, .net = m_ground.nets[group], .legs = 0, .covered = 0};
            return &carries[count++];
        };
        long cost = (long(board - 1) * 2000) + (long(column) * 2) + (stand.ports_left ? 0 : 60);
        int last = column;
        for (const auto &leg : stand.legs) {
            const int hole = m_ground.hole(board, leg.row, column + leg.column);
            if (hole < 0 || !m_ground.states[std::size_t(hole)].is_open())
                return std::nullopt;
            last = std::max(last, column + leg.column);
            const int net = net_at(part, leg.pin);
            auto *carried = at_group(m_ground.group(hole));
            if (!carried)
                return std::nullopt;
            if (carried->net != NO_NET && (carried->net != net || net == LONE_PIN))
                return std::nullopt;
            if (carried->net == NO_NET && net >= 0)
                cost += way_to_net(net, board, hole);
            carried->net = net;
            ++carried->legs;
        }
        for (const auto &[row, at] : stand.covered) {
            const int hole = m_ground.hole(board, row, column + at);
            if (hole < 0)
                continue;
            const bool own = std::ranges::any_of(stand.legs, [&, row = row, at = at](const Stand::Leg &leg) { return leg.row == row && leg.column == at; });
            if (m_ground.states[std::size_t(hole)].taken)
                return std::nullopt;
            if (own || !m_ground.states[std::size_t(hole)].is_open())
                continue;
            auto *carried = at_group(m_ground.group(hole));
            if (!carried)
                return std::nullopt;
            ++carried->covered;
        }
        for (const auto &body : stand.bodies) {
            const auto there = moved(body, board, column);
            if (there.top > m_ground.top_of_board(board) || there.bottom < m_ground.bottom_of_board(board))
                return std::nullopt;
            if (std::ranges::any_of(m_ground.bodies, [&](const Square &other) { return other.meets(there); }))
                return std::nullopt;
            last = std::max(last, column + ((there.right - m_ground.places[std::size_t(m_ground.hole(board, 0, column))].x) / micrometres(PITCH)));
        }
        for (std::size_t at = 0; at < count; ++at) {
            const auto &one = carries[at];
            if (one.net < 0)
                continue;
            const bool goes_on = is_on_rails(one.net) || m_standings.pins[std::size_t(one.net)] > m_pins[one.group] + one.legs;
            if (!goes_on)
                continue;
            const int open = m_ground.open_in(one.group) - one.legs - one.covered;
            if (open < 1)
                return std::nullopt; // no wire could reach it
            cost += std::max(0, 3 - open) * 8L;
        }
        return cost + (std::max(0, last - m_last[std::size_t(board - 1)]) * 12L);
    }

    /** What the wire from a new group of holes to its net costs. */
    [[nodiscard]] long way_to_net(int net, int board, int hole) const {
        if (is_on_rails(net))
            return 12;
        const auto &from = m_ground.places[std::size_t(hole)];
        long least = m_groups[std::size_t(net)].empty() ? 0 : 400;
        for (const int other : m_groups[std::size_t(net)]) {
            const auto &to = m_ground.places[std::size_t(other)];
            if (to.board == board)
                least = std::min(least, (std::abs(to.column - from.column) * 10L) + ((to.row < ROWS_BELOW_GAP) != (from.row < ROWS_BELOW_GAP) ? 25 : 0) + 12);
        }
        return least;
    }

    void take(const Standing &part, const Stand &stand, const Seat &seat) {
        for (const auto &body : stand.bodies)
            m_ground.cover(moved(body, seat.board, seat.column));
        auto &last = m_last[std::size_t(seat.board - 1)];
        for (const auto &leg : stand.legs) {
            const int hole = m_ground.hole(seat.board, leg.row, seat.column + leg.column);
            const auto group = m_ground.group(hole);
            const int net = net_at(part, leg.pin);
            if (net >= 0 && m_ground.nets[group] == NO_NET)
                m_groups[std::size_t(net)].push_back(hole);
            m_ground.nets[group] = net;
            m_ground.states[std::size_t(hole)].taken = true;
            ++m_pins[group];
            last = std::max(last, seat.column + leg.column);
        }
        for (const auto &[row, at] : stand.covered)
            last = std::max(last, std::min(seat.column + at, m_ground.layout.columns));
    }

    Ground &m_ground;
    const Standings &m_standings;
    std::vector<std::vector<int>> m_groups; ///< By net, a hole of each group that it is on.
    std::vector<int> m_pins;                ///< By group.
    std::vector<bool> m_seated;
    std::array<int, MOST_BOARDS> m_last{};  ///< By board, the last column in use.
    int m_first_row = micrometres(holes_of(full_breadboard()).named("a1")->at.y); ///< On a single board, from whose middle the bodies are measured.
};

LeftOut left_out(const Part &part, std::string reason, const std::string &text) { return {.part = part.designator, .reason = std::move(reason), .text = part.designator + " " + text}; }

/** Why a part has no way to stand on a breadboard; nothing when it may have one. */
std::optional<LeftOut> without_legs(const Part &part, const library::Part *library) {
    if (!library || !library->electronic)
        return left_out(part, "unknown", "has no footprint in the library, so HackCAD does not know its legs.");
    const auto &electronic = *library->electronic;
    if (electronic.pads.empty())
        return left_out(part, "no_legs", "does not stand on a board. Connect its wires to the board yourself.");
    if (std::ranges::any_of(electronic.pads, [](const library::Pad &pad) { return pad.hole_width <= 0; }))
        return left_out(part, "surface", "is soldered onto the surface of a board and has no legs for holes.");
    if (!has_bent_leads(electronic) && !stands_on_grid(electronic))
        return left_out(part, "off_grid", "has legs that do not match the holes, which are 2.54 mm apart.");
    return std::nullopt;
}

/** Counts the pins of each net on the parts that can stand. */
void count_pins(Standings &standings) {
    std::ranges::fill(standings.pins, 0);
    for (const auto &part : standings.parts)
        for (const auto &[pin, net] : part.nets)
            ++standings.pins[std::size_t(net)];
}

int number_of_net(const Netlist &netlist, const Net *net) { return net ? int(net - netlist.nets.data()) : NO_NET; }

} // namespace

Standings standings_of(const Model &model, const std::function<bool()> &stop) {
    Standings result;
    const auto &netlist = *model.netlist;
    result.pins.assign(netlist.nets.size(), 0);
    result.supply = number_of_net(netlist, largest_net(netlist, "supply"));
    result.ground = number_of_net(netlist, largest_net(netlist, "ground"));
    std::map<std::string, int, std::less<>> nets;
    for (std::size_t at = 0; at < netlist.nets.size(); ++at)
        for (const auto &pin : netlist.nets[at].pins)
            nets.emplace(pin, int(at));
    std::map<std::string, std::pair<std::shared_ptr<const std::vector<Stand>>, bool>> known; // parts of one kind stand the same way
    for (const auto &part : netlist.parts) {
        if (stop && stop())
            return result;
        const auto library = electronic_part(model, part.library);
        if (auto out = without_legs(part, library.get())) {
            result.left_out.push_back(std::move(*out));
            continue;
        }
        const auto &electronic = *library->electronic;
        Standing standing{.part = &part, .stands = {}, .nets = {}, .two_rows = two_rows(electronic), .controller = electronic.is_controller(), .bent = has_bent_leads(electronic)};
        for (const auto &pin : part.pins)
            if (const auto net = nets.find(part.designator + "." + pin.number); net != nets.end())
                standing.nets.emplace(pin.number, net->second);
        // Legs on one net may share a group of holes, so a part that has such legs is tried by itself.
        std::set<int> different;
        for (const auto &[pin, net] : standing.nets)
            different.insert(net);
        const bool alone = different.size() < standing.nets.size() && !has_bent_leads(electronic);
        auto found = known.find(part.library);
        if (alone || found == known.end()) {
            Trial trial(model, part.designator, electronic);
            const std::pair value{std::make_shared<const std::vector<Stand>>(std::move(trial.stands)), trial.joined};
            if (alone) {
                standing.stands = value.first;
                if (value.first->empty())
                    result.left_out.push_back(left_out(part, trial.joined ? "too_close" : "off_grid", trial.joined ? "has its rows of legs so close together that the board would join them." : "fits no place on a breadboard."));
            } else
                found = known.emplace(part.library, value).first;
        }
        if (!alone) {
            standing.stands = found->second.first;
            if (standing.stands->empty())
                result.left_out.push_back(left_out(part, found->second.second ? "too_close" : "off_grid", found->second.second ? "has its rows of legs so close together that the board would join them." : "fits no place on a breadboard."));
        }
        if (!standing.stands->empty())
            result.parts.push_back(std::move(standing));
    }
    count_pins(result);
    std::vector<Standing> kept;
    for (auto &part : result.parts) {
        if (stop && stop())
            return result;
        // By itself on an empty board: when it finds no place there, it covers the holes that its wires need.
        Standings one{.parts = {part}, .left_out = {}, .pins = result.pins, .supply = result.supply, .ground = result.ground};
        Ground ground(full_breadboard());
        if (Seating(ground, one).seat(0))
            kept.push_back(std::move(part));
        else
            result.left_out.push_back(left_out(*part.part, "too_wide", "is so wide that it covers the holes beside its legs, and no wire could reach them."));
    }
    result.parts = std::move(kept);
    count_pins(result);
    return result;
}

std::vector<Seat> seat_all(Ground &ground, const Standings &standings, std::vector<std::size_t> *no_room, const std::function<bool()> &stop) {
    std::vector<Seat> result;
    Seating seating(ground, standings);
    while (const auto part = seating.next()) {
        if (stop && stop())
            return {};
        if (const auto seat = seating.seat(*part))
            result.push_back(*seat);
        else if (no_room)
            no_room->push_back(*part);
        else
            return {};
    }
    return result;
}

} // namespace core::electronics::maker
