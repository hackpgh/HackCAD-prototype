#include "spikes/auto_place/walk.h"

#include "core/electronics/board.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/electronics/placed.h"
#include "core/kernel/kernel.h"
#include "core/library/electronic.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <set>
#include <string>
#include <vector>

namespace auto_place {
namespace {

using kernel::Point2;

struct Piece {
    std::string pin, net; // `pin` of a pad of a part only.
    Point2 from, to;
    double radius = 0;
    bool top = true, bottom = true;
};

// The nearest way between two straight pieces, by trying points ever closer: no formula in common with the app.
double gap(const Piece &a, const Piece &b) {
    const auto on = [](const Piece &piece, double t) {
        return Point2{piece.from.x + (t * (piece.to.x - piece.from.x)), piece.from.y + (t * (piece.to.y - piece.from.y))};
    };
    const auto away = [&](double t) { // From the point at t on a to b: the distance to a line is convex, so thirds find the least.
        const auto p = on(a, t);
        double low = 0, high = 1;
        for (int i = 0; i < 40; ++i) {
            const double one = low + ((high - low) / 3), two = high - ((high - low) / 3);
            const auto c = on(b, one), d = on(b, two);
            if (std::hypot(p.x - c.x, p.y - c.y) <= std::hypot(p.x - d.x, p.y - d.y))
                high = two;
            else
                low = one;
        }
        const auto c = on(b, (low + high) / 2);
        return std::hypot(p.x - c.x, p.y - c.y);
    };
    double low = 0, high = 1;
    for (int i = 0; i < 40; ++i) {
        const double one = low + ((high - low) / 3), two = high - ((high - low) / 3);
        if (away(one) <= away(two))
            high = two;
        else
            low = one;
    }
    return std::max(0.0, away((low + high) / 2) - a.radius - b.radius);
}

// Whether the boxes round two pieces are further apart than `by`, which spares most of the work.
bool far_apart(const Piece &a, const Piece &b, double by) {
    const double reach = a.radius + b.radius + by;
    return std::min(a.from.x, a.to.x) - std::max(b.from.x, b.to.x) > reach || std::min(b.from.x, b.to.x) - std::max(a.from.x, a.to.x) > reach ||
           std::min(a.from.y, a.to.y) - std::max(b.from.y, b.to.y) > reach || std::min(b.from.y, b.to.y) - std::max(a.from.y, a.to.y) > reach;
}

std::vector<Piece> pieces(const core::Model &model, std::vector<std::vector<std::size_t>> &next) {
    const auto &layout = *model.layouts.back();
    std::vector<Piece> result;
    for (const auto &placement : layout.placements) {
        const auto *part = core::electronics::part_named(*model.netlist, placement.part);
        const double turn = placement.rotation * std::numbers::pi / 180;
        for (const auto &pad : core::electronics::electronic_part(model, part->library)->electronic->pads) {
            const Point2 at{placement.spot->at.x + (pad.at.x * std::cos(turn)) - (pad.at.y * std::sin(turn)),
                            placement.spot->at.y + (pad.at.x * std::sin(turn)) + (pad.at.y * std::cos(turn))};
            const auto pin = placement.part + "." + pad.pin;
            std::string net;
            for (const auto &one : model.netlist->nets)
                if (std::ranges::find(one.pins, pin) != one.pins.end())
                    net = one.id;
            result.push_back({.pin = pin, .net = net.empty() ? pin : net, .from = at, .to = at, .radius = pad.width / 2});
        }
    }
    for (const auto &via : layout.board.vias)
        result.push_back({.pin = {}, .net = via.net, .from = via.at, .to = via.at, .radius = via.size / 2});
    for (const auto &trace : layout.board.traces)
        for (std::size_t i = 1; i < trace.points.size(); ++i)
            result.push_back({.pin = {}, .net = trace.net, .from = trace.points[i - 1], .to = trace.points[i], .radius = trace.width / 2, .top = trace.top,
                              .bottom = !trace.top});
    next.resize(result.size());
    for (const auto &jumper : layout.board.jumpers) { // Its wire joins its two pads.
        for (const auto at : {jumper.from, jumper.to})
            result.push_back({.pin = {}, .net = jumper.net, .from = at, .to = at, .radius = jumper.size / 2});
        next.push_back({next.size() + 1});
        next.push_back({next.size() - 1});
    }
    return result;
}

} // namespace

Walked walk(const core::Model &model, double clearance) {
    Walked result;
    std::vector<std::vector<std::size_t>> next;
    const auto all = pieces(model, next);
    for (std::size_t i = 0; i < all.size(); ++i)
        for (std::size_t j = i + 1; j < all.size(); ++j) {
            if (!((all[i].top && all[j].top) || (all[i].bottom && all[j].bottom)) || far_apart(all[i], all[j], clearance))
                continue;
            const double apart = gap(all[i], all[j]);
            if (apart <= 0) {
                next[i].push_back(j);
                next[j].push_back(i);
            }
            if (all[i].net != all[j].net && apart < clearance - 0.001)
                ++result.close;
        }
    std::map<std::string, std::size_t> groups, pins;
    std::vector<bool> seen(all.size(), false);
    for (std::size_t i = 0; i < all.size(); ++i) {
        if (seen[i])
            continue;
        std::set<std::string> nets;
        std::vector<std::size_t> open{i};
        seen[i] = true;
        while (!open.empty()) {
            const auto at = open.back();
            open.pop_back();
            if (!all[at].pin.empty()) {
                nets.insert(all[at].net);
                ++pins[all[at].net];
            }
            for (const auto to : next[at])
                if (!seen[to]) {
                    seen[to] = true;
                    open.push_back(to);
                }
        }
        result.shorts += nets.size() > 1 ? 1 : 0;
        for (const auto &net : nets)
            ++groups[net];
    }
    for (const auto &[net, count] : pins)
        result.joined += count - groups[net];
    const auto &layout = *model.layouts.back();
    for (const auto &trace : layout.board.traces)
        result.outside += std::ranges::any_of(trace.points, [&](Point2 at) {
            return std::abs(at.x) + (trace.width / 2) > layout.width / 2 || std::abs(at.y) + (trace.width / 2) > layout.height / 2;
        }) ? 1 : 0;
    return result;
}

} // namespace auto_place
