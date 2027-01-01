#include "core/electronics/copper.h"

#include "core/electronics/join_nets.h"
#include "core/electronics/jumper.h"
#include "core/electronics/links.h"
#include "core/electronics/netlist.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <ranges>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

FlatBox box_of_all(const Copper &copper) {
    auto box = box_of(copper.shapes.front());
    for (const auto &shape : copper.shapes) {
        const auto one = box_of(shape);
        box = {{std::min(box.low.x, one.low.x), std::min(box.low.y, one.low.y)}, {std::max(box.high.x, one.high.x), std::max(box.high.y, one.high.y)}};
    }
    return box;
}

/** Copper that was drawn for a net that is gone takes the net of the pads it touches, when that is one: so joining the pins again finds it. */
void adopt_nets(std::vector<Copper> &copper) {
    const auto loose = [&](std::size_t i) { return copper[i].kind != Copper::Kind::pad && copper[i].net.empty(); };
    if (std::ranges::none_of(std::views::iota(std::size_t{0}, copper.size()), loose))
        return;
    std::vector<Couple> touching;
    for (const auto &one : couples_within(copper, 0))
        if ((loose(one.first) || loose(one.second)) && gap_between(copper[one.first], copper[one.second]).distance <= 0)
            touching.push_back(one);
    Sets groups(copper.size());
    for (const auto &[a, b] : touching)
        if (loose(a) && loose(b))
            groups.join(a, b);
    for (const auto &[a, b] : wired_pads(copper))
        groups.join(a, b);
    std::map<std::size_t, std::set<std::string>> nets; // those that each group of loose copper touches; a pin on none counts as one
    for (const auto &[a, b] : touching)
        if (loose(a) != loose(b)) {
            const auto &fixed = copper[loose(a) ? b : a];
            nets[groups.of(loose(a) ? a : b)].insert(fixed.net);
        }
    std::vector<std::pair<std::size_t, std::string>> found;
    for (std::size_t i = 0; i < copper.size(); ++i)
        if (loose(i))
            if (const auto of = nets.find(groups.of(i)); of != nets.end() && of->second.size() == 1)
                found.emplace_back(i, *of->second.begin());
    for (auto &[i, net] : found)
        copper[i].net = std::move(net);
}

/** What touches on a board, whatever net it was drawn for, and where that joins what the circuit keeps apart. */
struct Joined {
    Sets sets;
    std::map<std::string, std::size_t> pads; ///< The first pad of each pin.
    std::vector<ExtraCopper> extras;

    Joined(const Netlist &netlist, const std::vector<Copper> &copper) : sets(copper.size()), m_netlist(netlist), m_copper(copper), m_names(copper.size()) {
        for (std::size_t i = 0; i < copper.size(); ++i)
            if (copper[i].kind == Copper::Kind::pad) {
                m_names[i] = {{copper[i].net, copper[i].net.empty() ? copper[i].item : std::string()}};
                if (const auto [first, is_new] = pads.emplace(copper[i].item, i); !is_new) // the pads of a pin are one inside the part
                    join(first->second, i);
            }
        for (const auto &[a, b] : wired_pads(copper))
            join(a, b);
        auto couples = couples_within(copper, 0);
        std::ranges::sort(couples, {}, [](const Couple &one) { return std::pair(one.first, one.second); });
        for (const bool own : {true, false}) // what belongs together first, so that the marker is on the copper that does not
            for (const auto &[a, b] : couples)
                if (same_net(copper[a], copper[b]) == own)
                    touch(a, b);
    }

private:
    using Name = std::pair<std::string, std::string>; ///< A net, or a pin that is on none.

    void join(std::size_t a, std::size_t b) {
        const auto from = sets.of(a), into = sets.of(b);
        if (from == into)
            return;
        sets.join(from, into);
        auto names = std::move(m_names[from]);
        names.merge(m_names[into]);
        m_names[sets.of(into)] = std::move(names);
    }

    void touch(std::size_t a, std::size_t b) {
        const auto &one = m_copper[a], &other = m_copper[b];
        if (sets.of(a) == sets.of(b) || (!one.part.empty() && one.part == other.part))
            return;
        const auto gap = gap_between(one, other);
        if (gap.distance > 0)
            return;
        const auto &here = m_names[sets.of(a)], &there = m_names[sets.of(b)];
        if (!here.empty() && !there.empty() && std::ranges::none_of(here, [&](const Name &name) { return there.contains(name); })) {
            const auto &by = other.kind == Copper::Kind::trace || one.kind == Copper::Kind::pad ? other : one;
            extras.push_back({by.item, gap.at, said(*here.begin()), said(*there.begin()), !here.begin()->first.empty() && !there.begin()->first.empty()});
        }
        join(a, b);
    }

    [[nodiscard]] std::string said(const Name &name) const {
        const auto *net = net_with(m_netlist, name.first);
        return net ? shown_name(*net) : name.second;
    }

    const Netlist &m_netlist;
    const std::vector<Copper> &m_copper;
    std::vector<std::set<Name>> m_names; ///< What the pads of each set are on.
};

std::vector<Airwire> open_connections(const Netlist &netlist, const std::vector<PlacedPart> &parts, Joined &joined) {
    std::map<std::string, kernel::Point2> places; // also of a surface pad that has no copper on this board
    for (const auto &part : parts)
        for (const auto &pad : part.pads) {
            const auto box = box_of(pad.copper);
            places.emplace(part.part + "." + pad.pin, kernel::Point2{(box.low.x + box.high.x) / 2, (box.low.y + box.high.y) / 2});
        }
    std::vector<Airwire> open;
    for (const auto &net : netlist.nets) {
        std::vector<End> ends;
        for (const auto &pin : net.pins) {
            const auto pad = joined.pads.find(pin);
            const auto place = places.find(pin);
            const auto alone = std::numeric_limits<std::size_t>::max() - ends.size(); // a pin without copper is in no set of the board
            ends.push_back({pin, pad == joined.pads.end() ? alone : joined.sets.of(pad->second), place == places.end() ? std::nullopt : std::optional(place->second)});
        }
        for (const auto &link : shortest_links(ends)) {
            const auto &a = ends[link.from], &b = ends[link.to];
            const bool both = a.at && b.at;
            open.push_back({net.id, a.what, b.what, both ? a.at : std::nullopt, both ? b.at : std::nullopt});
        }
    }
    return open;
}

} // namespace

std::vector<Flat> pieces_of(const Trace &trace) {
    std::vector<Flat> pieces;
    for (std::size_t i = 0; i + 1 < trace.points.size(); ++i)
        pieces.push_back({{trace.points[i], trace.points[i + 1]}, trace.width / 2});
    return pieces;
}

std::vector<Copper> copper_of(const Layout &layout, const std::vector<PlacedPart> &parts) {
    std::vector<Copper> all;
    const bool has_top = layout.board.copper > 1;
    for (const auto &part : parts)
        for (const auto &pad : part.pads) {
            const bool top = has_top && (pad.hole || pad.top), bottom = pad.hole || !pad.top;
            if (top || bottom)
                all.push_back({Copper::Kind::pad, part.part + "." + pad.pin, part.part, pad.net, top, bottom, {pad.copper}});
        }
    for (const auto &ring : rings_of(layout.board)) {
        const auto *jumper = jumper_named(layout.board, ring.id);
        all.push_back({Copper::Kind::via, ring.id, jumper ? jumper->id : std::string(), ring.net, has_top, true, {{{ring.at}, ring.size / 2}}});
    }
    for (const auto &trace : layout.board.traces)
        if (trace.points.size() > 1)
            all.push_back({Copper::Kind::trace, trace.id, {}, trace.net, trace.top, !trace.top, pieces_of(trace)});
    adopt_nets(all);
    return all;
}

constexpr double ON_COPPER = 0.0005; ///< A trace ends on copper when its end is this near.

Under under(const std::vector<Copper> &copper, kernel::Point2 at, bool top, const std::string &wanted) {
    Under found;
    for (const auto &one : copper) {
        if (!(top ? one.top : one.bottom) || (found.any && one.net != wanted))
            continue;
        if (std::any_of(one.shapes.begin(), one.shapes.end(), [&](const Flat &shape) { return distance({{at}, 0}, shape) <= ON_COPPER; }))
            found = {.any = true, .net = one.net, .pin = one.kind == Copper::Kind::pad ? one.item : std::string()};
        if (found.any && found.net == wanted && !wanted.empty())
            break;
    }
    return found;
}

bool same_net(const Copper &a, const Copper &b) { return a.net == b.net && (!a.net.empty() || a.item == b.item); }

bool same_layer(const Copper &a, const Copper &b) { return (a.top && b.top) || (a.bottom && b.bottom); }

Gap gap_between(const Copper &a, const Copper &b) {
    Gap gap{std::numeric_limits<double>::max(), {}};
    for (const auto &one : a.shapes)
        for (const auto &other : b.shapes)
            if (const double now = distance(one, other); now < gap.distance)
                gap = {now, between(one, other)};
    return gap;
}

std::vector<Couple> couples_within(const std::vector<Copper> &copper, double by) {
    std::vector<FlatBox> boxes;
    boxes.reserve(copper.size());
    for (const auto &one : copper)
        boxes.push_back(box_of_all(one));
    std::vector<std::size_t> order(copper.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return boxes[a].low.x < boxes[b].low.x; });
    std::vector<Couple> couples;
    std::vector<std::size_t> open;
    for (const auto now : order) {
        std::erase_if(open, [&](std::size_t one) { return boxes[one].high.x + by < boxes[now].low.x; });
        for (const auto one : open)
            if (same_layer(copper[one], copper[now]) && boxes[one].low.y <= boxes[now].high.y + by && boxes[now].low.y <= boxes[one].high.y + by)
                couples.push_back({std::min(one, now), std::max(one, now)});
        open.push_back(now);
    }
    return couples;
}

Differences differences(const Model &model, const std::vector<PlacedPart> &parts, const std::vector<Copper> &copper) {
    if (!model.netlist)
        return {};
    Joined joined(*model.netlist, copper);
    return {.open = open_connections(*model.netlist, parts, joined), .extras = std::move(joined.extras)};
}

} // namespace core::electronics
