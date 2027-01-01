#include "core/electronics/placed.h"

#include "core/electronics/linked.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;

/** A connector nearer than this to the outline is a port (R-ELEC-020 C4). */
constexpr double AT_EDGE = 3;

/** A flat shape about its middle, turned counter-clockwise. */
Flat turned_by(Flat flat, double degrees) {
    const double angle = degrees * std::numbers::pi / 180, c = std::cos(angle), s = std::sin(angle);
    for (auto &point : flat.core)
        point = {point.x * c - point.y * s, point.x * s + point.y * c};
    return flat;
}

/** How far points reach along a way, from the least to the most. */
std::pair<double, double> reach(const std::vector<Point2> &points, Point2 way) {
    double least = std::numeric_limits<double>::max(), most = std::numeric_limits<double>::lowest();
    for (const auto &point : points) {
        const double along = point.x * way.x + point.y * way.y;
        least = std::min(least, along);
        most = std::max(most, along);
    }
    return {least, most};
}

/** The port of a connector, when it lies at the outline: it opens where that is nearest. */
std::optional<PlacedPort> port_of(const LinkedPart &part, const std::vector<Point2> &outline, const Linked &link) {
    const auto [left, right] = reach(outline, {1, 0});
    const auto [low, high] = reach(outline, {0, 1});
    const Point2 middle{(left + right) / 2, (low + high) / 2};
    const auto &board = link.outer.rim.corners;
    const auto edge = nearest_edge(board, middle);
    if (!edge)
        return std::nullopt;
    const auto along = reach(outline, edge->out), across = reach(outline, {-edge->out.y, edge->out.x});
    const double extent = along.second - (middle.x * edge->out.x + middle.y * edge->out.y);
    const double apart = inside(board, middle) ? edge->distance : -edge->distance;
    if (apart - extent > AT_EDGE)
        return std::nullopt;
    return PlacedPort{.name = part.value.empty() ? part.name : part.name + " " + part.value,
                      .at = {middle.x + edge->out.x * extent, middle.y + edge->out.y * extent},
                      .out = edge->out,
                      .width = across.second - across.first,
                      .height = part.height,
                      .up = part.top ? link.thickness + part.height / 2 : -part.height / 2};
}

} // namespace

std::vector<PlacedPart> placed_parts(const Linked &link) {
    std::vector<PlacedPart> all;
    all.reserve(link.parts.size());
    for (const auto &part : link.parts) {
        PlacedPart placed{.part = part.name, .library = part.library, .spot = {part.at, part.top, part.height}, .rotation = part.rotation, .pads = {}, .holes = {}, .outline = {}, .marks = {}, .ports = {}};
        const auto lies = [&](const std::string &shape, double width, double height, double turn, Point2 at) {
            return placed_flat(placed.spot, part.rotation, turned_by(flat_of(shape, width, height), turn), at);
        };
        for (const auto &pad : part.pads) {
            PlacedPad made{.pin = pad.number, .net = pad.net, .copper = lies(pad.shape, pad.width, pad.height, pad.turn, pad.at), .hole = std::nullopt, .top = part.top};
            if (pad.hole_width > 0)
                made.hole = lies("oval", pad.hole_width, pad.hole_height, pad.turn, pad.hole_at);
            placed.pads.push_back(std::move(made));
        }
        for (const auto &hole : part.holes)
            placed.holes.push_back({{on_board(placed.spot, part.rotation, hole.bore.at)}, hole.bore.size / 2});
        placed.outline = placed_points(placed.spot, part.rotation, part.outline);
        if (part.connector)
            if (auto port = port_of(part, placed.outline, link))
                placed.ports.push_back(std::move(*port));
        all.push_back(std::move(placed));
    }
    return all;
}

} // namespace core::electronics
