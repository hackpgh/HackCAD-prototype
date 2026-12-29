#include "core/electronics/copper.h"

#include "core/electronics/netlist.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {
namespace {

/** Sets of things that are joined one by one. */
class Joined {
  public:
    explicit Joined(std::size_t count) : over_(count) { std::iota(over_.begin(), over_.end(), std::size_t{0}); }
    std::size_t of(std::size_t one) {
        while (over_[one] != one)
            one = over_[one] = over_[over_[one]];
        return one;
    }
    void join(std::size_t a, std::size_t b) { over_[of(a)] = of(b); }

  private:
    std::vector<std::size_t> over_;
};

FlatBox box_of_all(const Copper &copper) {
    auto box = box_of(copper.shapes.front());
    for (const auto &shape : copper.shapes) {
        const auto one = box_of(shape);
        box = {{std::min(box.low.x, one.low.x), std::min(box.low.y, one.low.y)}, {std::max(box.high.x, one.high.x), std::max(box.high.y, one.high.y)}};
    }
    return box;
}

/** A pin of a net: which set of joined copper it is in, and where. */
struct End {
    std::string pin;
    std::size_t set = 0;
    std::optional<kernel::Point2> at;
};

double length(const End &a, const End &b) {
    return a.at && b.at ? std::hypot(a.at->x - b.at->x, a.at->y - b.at->y) : std::numeric_limits<double>::max() / 2;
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
    for (const auto &via : layout.board.vias)
        all.push_back({Copper::Kind::via, via.id, {}, via.net, has_top, true, {{{via.at}, via.size / 2}}});
    for (const auto &trace : layout.board.traces)
        if (trace.points.size() > 1)
            all.push_back({Copper::Kind::trace, trace.id, {}, trace.net, trace.top, !trace.top, pieces_of(trace)});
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

std::vector<Airwire> airwires(const Model &model, const std::vector<PlacedPart> &parts, const std::vector<Copper> &copper) {
    std::vector<Airwire> open;
    if (!model.netlist)
        return open;
    Joined joined(copper.size());
    std::map<std::string, std::size_t> pads; // the first pad of each pin
    for (std::size_t i = 0; i < copper.size(); ++i)
        if (copper[i].kind == Copper::Kind::pad)
            if (const auto [first, is_new] = pads.emplace(copper[i].item, i); !is_new) // the pads of a pin are one inside the part
                joined.join(first->second, i);
    for (const auto &[a, b] : couples_within(copper, 0))
        if (same_net(copper[a], copper[b]) && joined.of(a) != joined.of(b) && gap_between(copper[a], copper[b]).distance <= 0)
            joined.join(a, b);
    std::map<std::string, kernel::Point2> places; // also of a surface pad that has no copper on this board
    for (const auto &part : parts)
        for (const auto &pad : part.pads) {
            const auto box = box_of(pad.copper);
            places.emplace(part.part + "." + pad.pin, kernel::Point2{(box.low.x + box.high.x) / 2, (box.low.y + box.high.y) / 2});
        }
    for (const auto &net : model.netlist->nets) {
        std::vector<End> ends;
        for (const auto &pin : net.pins) {
            const auto pad = pads.find(pin);
            const auto place = places.find(pin);
            ends.push_back({pin, pad == pads.end() ? copper.size() + ends.size() : joined.of(pad->second),
                            place == places.end() ? std::nullopt : std::optional(place->second)});
        }
        if (ends.size() < 2)
            continue;
        // The shortest tree over the sets of pins: the nearest pin that is not connected yet, one after the other.
        std::vector<std::size_t> from(ends.size(), 0);
        std::vector<double> least(ends.size(), std::numeric_limits<double>::max());
        std::vector<bool> done(ends.size(), false);
        const auto take = [&](auto &&again, std::size_t now) -> void {
            done[now] = true;
            for (std::size_t i = 0; i < ends.size(); ++i)
                if (!done[i] && ends[i].set != ends[now].set && length(ends[now], ends[i]) < least[i]) {
                    least[i] = length(ends[now], ends[i]);
                    from[i] = now;
                }
            for (std::size_t i = 0; i < ends.size(); ++i)
                if (!done[i] && ends[i].set == ends[now].set)
                    again(again, i);
        };
        take(take, 0);
        while (true) {
            std::optional<std::size_t> next;
            for (std::size_t i = 0; i < ends.size(); ++i)
                if (!done[i] && (!next || least[i] < least[*next]))
                    next = i;
            if (!next)
                break;
            const auto &a = ends[from[*next]], &b = ends[*next];
            const bool both = a.at && b.at;
            open.push_back({net.id, a.pin, b.pin, both ? a.at : std::nullopt, both ? b.at : std::nullopt});
            take(take, *next);
        }
    }
    return open;
}

} // namespace core::electronics
