/**
 * @file
 * The conductors of a proto board, compared with the circuit.
 */
#include "core/electronics/wiring.h"

#include "core/electronics/links.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

/** Neither the colours of a supply and of ground, nor grey, which a wire without a net has, nor the blue that marks what is open. */
constexpr std::array<std::string_view, 8> PALETTE{"yellow", "green", "orange", "white", "purple", "brown", "pink", "turquoise"};

std::vector<Terminal> terminals_of(const Netlist *netlist, const Layout &layout, const Holes &holes) {
    std::vector<Terminal> result;
    for (const auto &placement : layout.placements)
        for (const auto &[number, name] : placement.holes)
            if (const auto *hole = holes.named(name)) {
                auto pin = placement.part + "." + number;
                const auto *net = netlist ? net_of(*netlist, pin) : nullptr;
                result.push_back({.pin = std::move(pin), .rail = {}, .hole = name, .at = hole->at, .group = hole->group, .net = net ? net->id : std::string()});
            }
    for (const auto &[rail, id] : layout.rails) {
        const auto *first = holes.named(rail + "1");
        if (!first || !netlist || !net_with(*netlist, id))
            continue;
        for (const auto one : holes.joined[first->group].holes)
            result.push_back({.pin = {}, .rail = rail, .hole = holes.all[one].name, .at = holes.all[one].at, .group = first->group, .net = id});
    }
    return result;
}

/** What a conductor carries while it is put together: a net, or a pin that is on none. */
struct Label {
    std::string net, pin;
    [[nodiscard]] bool empty() const { return net.empty() && pin.empty(); }
    bool operator==(const Label &) const = default;
};

/** Joins the groups one bridge and one wire after the other, and notes each that joins what the circuit keeps apart. */
class Conductors {
public:
    Conductors(const Netlist *netlist, const Layout &layout, Wiring &wiring) : m_netlist(netlist), m_layout(layout), m_wiring(wiring), m_sets(wiring.bare.joined.size()), m_labels(wiring.bare.joined.size()) {}

    void join() {
        for (const auto &one : m_wiring.terminals)
            put(one);
        for (std::size_t i = 0; i < m_layout.bridges.size(); ++i)
            join(Extra::Kind::bridge, i, m_layout.bridges[i].from, m_layout.bridges[i].to);
        for (std::size_t i = 0; i < m_layout.wires.size(); ++i)
            join(Extra::Kind::wire, i, m_layout.wires[i].from, m_layout.wires[i].to);
        for (std::size_t group = 0; group < m_labels.size(); ++group)
            m_wiring.island.push_back(m_sets.of(group));
        for (const auto &wire : m_layout.wires) {
            const auto *hole = m_wiring.bare.named(wire.from);
            m_wiring.nets.push_back(hole ? m_labels[m_sets.of(hole->group)].net : std::string());
        }
    }

private:
    [[nodiscard]] std::string said(const Label &label) const {
        const auto *net = m_netlist ? net_with(*m_netlist, label.net) : nullptr;
        return net ? shown_name(*net) : label.pin;
    }

    void note(Extra::Kind kind, std::size_t place, const std::string &hole, const Label &one, const Label &other) {
        m_wiring.extras.push_back({.kind = kind, .place = place, .hole = hole, .one = said(one), .other = said(other), .nets = !one.net.empty() && !other.net.empty()});
    }

    /** A pin or a rail on its group. Pins on no net may share a strip with others: the circuit says nothing about them yet. */
    void put(const Terminal &one) {
        auto &label = m_labels[one.group];
        const Label now{.net = one.net, .pin = one.net.empty() ? one.pin : std::string()};
        if (!label.net.empty() && !now.net.empty() && label != now) {
            if (!m_noted[one.group])
                note(Extra::Kind::holes, 0, one.hole, label, now);
            m_noted[one.group] = true;
        } else if (label.empty() || label.net.empty())
            label = now;
    }

    void join(Extra::Kind kind, std::size_t place, const std::string &from, const std::string &to) {
        const auto *start = m_wiring.bare.named(from), *end = m_wiring.bare.named(to);
        if (!start || !end)
            return; // from a file
        const auto a = m_sets.of(start->group), b = m_sets.of(end->group);
        if (a == b)
            return;
        const auto one = m_labels[a], other = m_labels[b];
        if (!one.empty() && !other.empty() && one != other)
            note(kind, place, from, one, other);
        m_sets.join(a, b);
        m_labels[b] = other.net.empty() && !one.empty() ? one : other;
    }

    const Netlist *m_netlist;
    const Layout &m_layout;
    Wiring &m_wiring;
    Sets m_sets;
    std::vector<Label> m_labels; ///< Of each set, at the group that names it.
    std::map<std::size_t, bool> m_noted;
};

std::size_t group_of(const Terminal &one) { return one.group; }

/** Adds the shortest connections between some terminals of a net that are in different sets. */
void connect(std::vector<Connection> &list, const std::vector<const Terminal *> &terminals, bool made, const std::function<std::size_t(const Terminal &)> &set) {
    std::vector<End> ends;
    for (const auto *one : terminals)
        ends.push_back({.what = one->what(), .set = set(*one), .at = one->at});
    auto links = shortest_links(ends);
    std::ranges::stable_sort(links, {}, [&](const Link &link) { return length(ends[link.from], ends[link.to]); });
    for (const auto &link : links)
        list.push_back({.net = terminals[link.from]->net, .from = *terminals[link.from], .to = *terminals[link.to], .made = made});
}

std::vector<Connection> connections_of(const Netlist &netlist, const Wiring &wiring) {
    std::map<std::string, std::vector<const Terminal *>, std::less<>> by_net;
    for (const auto &one : wiring.terminals)
        if (!one.net.empty())
            by_net[one.net].push_back(&one);
    std::vector<Connection> result;
    for (const auto &net : netlist.nets) {
        const auto &terminals = by_net[net.id];
        const auto island = [&](const Terminal &one) { return wiring.island[one.group]; };
        std::map<std::size_t, std::vector<const Terminal *>> by_island;
        for (const auto *one : terminals)
            by_island[island(*one)].push_back(one);
        for (const auto &[number, some] : by_island)
            connect(result, some, true, &group_of);
        connect(result, terminals, false, island);
    }
    return result;
}

} // namespace

std::optional<std::size_t> Wiring::island_of(std::string_view hole) const {
    const auto *found = bare.named(hole);
    return found ? std::optional(island[found->group]) : std::nullopt;
}

Side Wiring::side_of(std::size_t conductor) const {
    Side side;
    for (const auto &one : terminals)
        if (island[one.group] == conductor) {
            if (one.net.empty())
                side.pins.push_back(one.pin);
            else if (side.net.empty())
                side.net = one.net;
        }
    return side;
}

Wiring wiring_of(const Netlist *netlist, const Layout &layout) {
    Wiring result;
    auto bare = layout;
    bare.bridges.clear();
    result.bare = holes_of(bare);
    result.terminals = terminals_of(netlist, layout, result.bare);
    Conductors(netlist, layout, result).join();
    if (netlist)
        result.connections = connections_of(*netlist, result);
    return result;
}

std::map<std::string, std::string, std::less<>> taken_holes(const Layout &layout, std::string_view but_part) {
    std::map<std::string, std::string, std::less<>> taken;
    for (const auto &placement : layout.placements)
        if (placement.part != but_part)
            for (const auto &[pin, hole] : placement.holes)
                taken.emplace(hole, "a leg of " + placement.part);
    for (const auto &wire : layout.wires)
        if (!wire.below)
            for (const auto &hole : {wire.from, wire.to})
                taken.emplace(hole, "a wire");
    for (const auto &hole : layout.cuts)
        taken.emplace(hole, "a cut");
    return taken;
}

std::optional<double> flat_length(const Wire &wire, const Holes &holes) {
    double sum = 0;
    const auto *last = holes.named(wire.from);
    auto way = wire.bends;
    way.push_back(wire.to);
    for (const auto &name : way) {
        const auto *next = holes.named(name);
        if (!last || !next)
            return std::nullopt;
        sum += std::hypot(next->at.x - last->at.x, next->at.y - last->at.y);
        last = next;
    }
    constexpr double exact = 1e-6; // so that 1.4 in does not become 1.5 in by the arithmetic
    return std::ceil((sum / PITCH) - exact) / 10;
}

std::string wire_colour(const Net *net) {
    if (!net)
        return "grey";
    return net->role == "supply" ? "red" : net->role == "ground" ? "black" : std::string(PALETTE.at(age(*net) % PALETTE.size()));
}

} // namespace core::electronics
