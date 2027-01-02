#include "spikes/auto_place/measure.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace auto_place {
namespace {

constexpr double TINY = 1e-6;

double apart(Point2 a, Point2 b) { return std::sqrt(((a.x - b.x) * (a.x - b.x)) + ((a.y - b.y) * (a.y - b.y))); }
double turn(Point2 a, Point2 b, Point2 c) { return ((b.x - a.x) * (c.y - a.y)) - ((b.y - a.y) * (c.x - a.x)); }
Point2 shifted(Point2 point, Point2 by) { return {point.x + by.x, point.y + by.y}; }

// Prim's tree over the pads of one net; of equal ways the first.
void join(int net, const std::vector<Point2> &pads, std::vector<Wire> &result) {
    std::vector<double> way(pads.size(), HUGE_VAL);
    std::vector<std::size_t> from(pads.size(), 0);
    std::vector<bool> in(pads.size(), false);
    for (std::size_t last = 0, done = 1; done < pads.size(); ++done) {
        in[last] = true;
        std::size_t next = pads.size();
        for (std::size_t i = 0; i < pads.size(); ++i) {
            if (in[i])
                continue;
            if (const double to = apart(pads[last], pads[i]); to < way[i]) {
                way[i] = to;
                from[i] = last;
            }
            if (next == pads.size() || way[i] < way[next])
                next = i;
        }
        result.push_back({net, pads[from[next]], pads[next]});
        last = next;
    }
}

// Whether all of `other` lies on the far side of one edge of a convex outline.
bool edge_between(const std::vector<Point2> &one, const std::vector<Point2> &other) {
    double area = 0;
    for (std::size_t i = 0; i < one.size(); ++i)
        area += (one[i].x * one[(i + 1) % one.size()].y) - (one[(i + 1) % one.size()].x * one[i].y);
    for (std::size_t i = 0; i < one.size(); ++i) {
        const auto a = one[i], b = one[(i + 1) % one.size()];
        const double side = (area > 0 ? 1 : -1) / std::max(apart(a, b), TINY);
        if (std::ranges::all_of(other, [&](Point2 c) { return turn(a, b, c) * side <= TINY; }))
            return true;
    }
    return false;
}

std::vector<Point2> outline(const Bench &bench, const Places &places, std::size_t i) {
    auto result = bench.items[i].turns[std::size_t(places[i].turn)].outline;
    std::ranges::transform(result, result.begin(), [&](Point2 point) { return shifted(point, places[i].at); });
    return result;
}

// How far a point is inside or from a closed line; negative inside.
double from_outline(const std::vector<Point2> &line, Point2 at) {
    double nearest = HUGE_VAL;
    bool inside = false;
    for (std::size_t i = 0, j = line.size() - 1; i < line.size(); j = i++) {
        const auto a = line[j], b = line[i];
        const double dx = b.x - a.x, dy = b.y - a.y, square = (dx * dx) + (dy * dy);
        const double t = square > 0 ? std::clamp((((at.x - a.x) * dx) + ((at.y - a.y) * dy)) / square, 0.0, 1.0) : 0;
        nearest = std::min(nearest, apart(at, {a.x + (t * dx), a.y + (t * dy)}));
        if ((a.y > at.y) != (b.y > at.y) && at.x < a.x + ((at.y - a.y) / dy * dx))
            inside = !inside;
    }
    return inside ? -nearest : nearest;
}

bool pads_clash(const Bench &bench, const Places &places, std::size_t i, std::size_t j) {
    const auto &pads = bench.items[i].turns[std::size_t(places[i].turn)].pads;
    const auto &others = bench.items[j].turns[std::size_t(places[j].turn)].pads;
    const auto under = [&](const std::vector<Pad> &all, Point2 at, const std::vector<Point2> &line) {
        return std::ranges::any_of(all, [&](const Pad &pad) { return from_outline(line, shifted(pad.at, at)) < pad.radius - TINY; });
    };
    if (under(pads, places[i].at, outline(bench, places, j)) || under(others, places[j].at, outline(bench, places, i)))
        return true;
    for (const auto &a : pads)
        for (const auto &b : others)
            if (apart(shifted(a.at, places[i].at), shifted(b.at, places[j].at)) < a.radius + b.radius + CLEARANCE - TINY)
                return true;
    return false;
}

} // namespace

std::vector<Wire> airwires(const Bench &bench, const Places &places) {
    std::vector<std::vector<Point2>> pads(bench.nets.size());
    for (std::size_t i = 0; i < places.size(); ++i)
        for (const auto &pad : bench.items[i].turns[std::size_t(places[i].turn)].pads)
            if (pad.net >= 0)
                pads[std::size_t(pad.net)].push_back(shifted(pad.at, places[i].at));
    std::vector<Wire> result;
    for (std::size_t net = 0; net < pads.size(); ++net)
        join(int(net), pads[net], result);
    return result;
}

double length(const std::vector<Wire> &wires) {
    double result = 0;
    for (const auto &one : wires)
        result += apart(one.from, one.to);
    return result;
}

std::size_t crossings(const std::vector<Wire> &wires) {
    std::size_t result = 0;
    for (std::size_t i = 0; i < wires.size(); ++i)
        for (std::size_t j = i + 1; j < wires.size(); ++j) {
            const auto &a = wires[i], &b = wires[j];
            if (a.net != b.net && turn(a.from, a.to, b.from) * turn(a.from, a.to, b.to) < -TINY && turn(b.from, b.to, a.from) * turn(b.from, b.to, a.to) < -TINY)
                ++result;
        }
    return result;
}

Count count(const Bench &bench, const Places &places) {
    const auto wires = airwires(bench, places);
    Count result{.length = length(wires), .crossings = crossings(wires)};
    for (std::size_t i = 0; i < places.size(); ++i) {
        const auto &turned = bench.items[i].turns[std::size_t(places[i].turn)];
        const auto at = places[i].at;
        if (bench.items[i].fixed)
            result.moved += places[i] == bench.start[i] ? 0 : 1;
        else if (at.x + turned.low.x < EDGE - (bench.width / 2) - TINY || at.x + turned.high.x > (bench.width / 2) - EDGE + TINY ||
                 at.y + turned.low.y < EDGE - (bench.height / 2) - TINY || at.y + turned.high.y > (bench.height / 2) - EDGE + TINY)
            ++result.outside;
        if (!bench.items[i].fixed && bench.items[i].role == Role::edge)
            result.inside = std::max(result.inside, std::min({at.x + turned.low.x + (bench.width / 2), (bench.width / 2) - at.x - turned.high.x,
                                                              at.y + turned.low.y + (bench.height / 2), (bench.height / 2) - at.y - turned.high.y}) - EDGE);
        for (std::size_t j = i + 1; j < places.size(); ++j) {
            const auto one = outline(bench, places, i), other = outline(bench, places, j);
            result.overlaps += edge_between(one, other) || edge_between(other, one) ? 0 : 1;
            result.clashes += pads_clash(bench, places, i, j) ? 1 : 0;
        }
    }
    return result;
}

} // namespace auto_place
