/**
 * @file
 * Where a split puts its pins and bosses (R-FEAT-021 C2, C3, C5, C7, C8).
 *
 * The face is tried at points of a grid. A point on material counts when every edge of the face is at least the radius
 * of the hole and the material round it away; a point in the hollow of the body, also one that the face does not close
 * round, when the body is met along the normal on both sides, so a column can carry it. Points on material come first. The first spot is the one farthest from
 * the middle, each next the farthest from those before, and none closer to another than both their radii.
 */
#include "core/eval/split_layout.h"

#include "core/kernel/thread.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace eval::split_layout {
namespace {

using kernel::Vec3;

/** What the grid knows of a point. */
struct Point {
    Flat place;
    bool material = false; ///< Inside the face.
    bool within = false;   ///< Inside an outer edge of the face, on material or in a hollow.
    double edge = 0;       ///< How far the nearest edge is.
};

double between(Flat a, Flat b) { return std::hypot(a.u - b.u, a.v - b.v); }

/** How far a point is from a straight piece. */
double to_piece(Flat p, kernel::Point2 a, kernel::Point2 b) {
    const double du = b.x - a.x, dv = b.y - a.y, length = du * du + dv * dv;
    const double along = length > 0 ? std::clamp(((p.u - a.x) * du + (p.v - a.y) * dv) / length, 0.0, 1.0) : 0;
    return std::hypot(p.u - a.x - along * du, p.v - a.y - along * dv);
}

/** Whether a ray from the point to +u crosses this piece: the even-odd rule. */
bool crosses(Flat p, kernel::Point2 a, kernel::Point2 b) {
    if ((a.y > p.v) == (b.y > p.v))
        return false;
    return p.u < a.x + (p.v - a.y) * (b.x - a.x) / (b.y - a.y);
}

Point point_at(const std::vector<kernel::Loop> &loops, Flat place) {
    Point point{place, false, false, std::numeric_limits<double>::max()};
    for (const auto &loop : loops) {
        bool in = false;
        const auto &points = loop.points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            const auto &a = points[i], &b = points[(i + 1) % points.size()];
            in = crosses(place, a, b) ? !in : in;
            point.edge = std::min(point.edge, to_piece(place, a, b));
        }
        if (in)
            point.material = !point.material;
        if (in && loop.outer)
            point.within = true;
    }
    return point;
}

/** The spot at a point, when the body carries it there: the outer surface in front, and of a hollow its columns. */
std::optional<Spot> spot_at(const Point &point, double radius, const kernel::Plane &plane, const kernel::Shape &body, double depth) {
    if (point.edge < radius || (point.material && !point.within))
        return std::nullopt;
    const auto found = kernel::crossings(body, at(plane, point.place, 0), plane.normal);
    if (!found)
        return std::nullopt;
    std::vector<double> ahead, behind;
    for (const double t : *found)
        (t > 1e-6 ? ahead : behind).push_back(t);
    std::reverse(behind.begin(), behind.end());
    behind.erase(std::remove_if(behind.begin(), behind.end(), [](double t) { return t > -1e-6; }), behind.end());
    Spot spot{point.place.u, point.place.v, radius, !point.material, 0, 0, 0};
    if (point.material) {
        if (ahead.empty() || ahead.front() < depth + 0.4)
            return std::nullopt;
        spot.outside = ahead.front();
        return spot;
    }
    if (ahead.size() < 2 || behind.size() < 2)
        return std::nullopt;
    spot.front = (ahead[0] + ahead[1]) / 2;
    spot.back = (behind[0] + behind[1]) / 2;
    spot.outside = ahead.back(); // a screw goes in from the outside, through every layer
    if (spot.front < depth + 0.4)
        return std::nullopt;
    return spot;
}

/** Whether a spot is far enough from all chosen. */
bool apart(Flat place, double radius, const std::vector<Spot> &chosen) {
    return std::all_of(chosen.begin(), chosen.end(),
                       [&](const Spot &other) { return between(place, {other.u, other.v}) >= radius + other.radius - 1e-9; });
}

/** How good a point is: how far from the nearest chosen, or from the middle when none is. */
double score(Flat place, const std::vector<Spot> &chosen, Flat middle) {
    if (chosen.empty())
        return between(place, middle);
    double nearest = std::numeric_limits<double>::max();
    for (const auto &other : chosen)
        nearest = std::min(nearest, between(place, {other.u, other.v}));
    return nearest;
}

/** The best spot of the grid: on material if there is one, else in a hollow. */
std::optional<Spot> best(const std::vector<Point> &grid, double radius, const std::vector<Spot> &chosen, Flat middle,
                         const kernel::Plane &plane, const kernel::Shape &body, double depth) {
    for (const bool material : {true, false}) {
        std::vector<std::pair<double, const Point *>> ranked;
        for (const auto &point : grid)
            if (point.material == material && (point.within || !material) && point.edge >= radius && apart(point.place, radius, chosen))
                ranked.emplace_back(score(point.place, chosen, middle), &point);
        std::stable_sort(ranked.begin(), ranked.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
        constexpr std::size_t tries = 60; // each try asks the kernel where the body is along the normal
        for (std::size_t i = 0; i < ranked.size() && i < tries; ++i)
            if (auto spot = spot_at(*ranked[i].second, radius, plane, body, depth))
                return spot;
    }
    return std::nullopt;
}

} // namespace

Flat flat(const kernel::Plane &plane, const Vec3 &point) {
    const Vec3 &x = plane.x_axis, &n = plane.normal;
    const Vec3 y{n.y * x.z - n.z * x.y, n.z * x.x - n.x * x.z, n.x * x.y - n.y * x.x};
    const Vec3 d{point.x - plane.origin.x, point.y - plane.origin.y, point.z - plane.origin.z};
    return {d.x * x.x + d.y * x.y + d.z * x.z, d.x * y.x + d.y * y.y + d.z * y.z};
}

Vec3 at(const kernel::Plane &plane, Flat place, double t) {
    const Vec3 &x = plane.x_axis, &n = plane.normal, &o = plane.origin;
    const Vec3 y{n.y * x.z - n.z * x.y, n.z * x.x - n.x * x.z, n.x * x.y - n.y * x.x};
    return {o.x + place.u * x.x + place.v * y.x + t * n.x, o.y + place.u * x.y + place.v * y.y + t * n.y,
            o.z + place.u * x.z + place.v * y.z + t * n.z};
}

Box box_of(const std::vector<kernel::Loop> &loops) {
    constexpr double most = std::numeric_limits<double>::max();
    Box box{{most, most}, {-most, -most}};
    for (const auto &loop : loops)
        for (const auto &point : loop.points) {
            box.low = {std::min(box.low.u, point.x), std::min(box.low.v, point.y)};
            box.high = {std::max(box.high.u, point.x), std::max(box.high.v, point.y)};
        }
    return box;
}

kernel::Result<Layout> layout(const std::vector<kernel::Loop> &loops, const kernel::Plane &plane, const kernel::Shape &body,
                              const Wanted &wanted) {
    Layout made;
    if (wanted.pins <= 0 && wanted.bosses <= 0)
        return made;
    const auto box = box_of(loops);
    const double width = box.high.u - box.low.u, height = box.high.v - box.low.v;
    const double step = std::clamp(std::min(width, height) / 60, 0.2, 2.0);
    std::vector<Point> grid;
    for (double u = box.low.u + step / 2; u < box.high.u; u += step)
        for (double v = box.low.v + step / 2; v < box.high.v; v += step)
            grid.push_back(point_at(loops, {u, v}));
    const Flat middle{(box.low.u + box.high.u) / 2, (box.low.v + box.high.v) / 2};
    const auto given = [&](const std::vector<std::optional<Flat>> &places, int i) -> std::optional<Flat> {
        if (i >= static_cast<int>(places.size()) || !places[static_cast<std::size_t>(i)])
            return std::nullopt;
        const auto &f = *places[static_cast<std::size_t>(i)];
        return Flat{box.low.u + f.u * width, box.low.v + f.v * height};
    };
    // Each pin, then each boss: the given places first, so the others keep away from them.
    struct Want {
        bool pin;
        int index;
        std::optional<Flat> place;
    };
    std::vector<Want> all;
    for (int i = 0; i < wanted.pins; ++i)
        all.push_back({true, i, given(wanted.pin_places, i)});
    for (int i = 0; i < wanted.bosses; ++i)
        all.push_back({false, i, given(wanted.boss_places, i)});
    std::stable_partition(all.begin(), all.end(), [](const Want &want) { return want.place.has_value(); });
    std::vector<Spot> chosen;
    std::vector<std::optional<Spot>> pins(static_cast<std::size_t>(std::max(wanted.pins, 0)));
    std::vector<std::optional<Spot>> bosses(static_cast<std::size_t>(std::max(wanted.bosses, 0)));
    for (const auto &want : all) {
        const double radius = want.pin ? wanted.pin_radius : wanted.boss_radius;
        const double depth = want.pin ? wanted.depth : 0;
        std::optional<Spot> spot;
        if (want.place) {
            if (apart(*want.place, radius, chosen))
                spot = spot_at(point_at(loops, *want.place), radius, plane, body, depth);
        } else {
            spot = best(grid, radius, chosen, middle, plane, body, depth);
        }
        if (spot)
            chosen.push_back(*spot);
        (want.pin ? pins : bosses)[static_cast<std::size_t>(want.index)] = spot;
    }
    std::vector<std::string> missing;
    std::uint32_t first = 0;
    for (std::size_t i = 0; i < pins.size() + bosses.size(); ++i) {
        const bool pin = i < pins.size();
        const auto &spot = pin ? pins[i] : bosses[i - pins.size()];
        if (spot) {
            (pin ? made.pins : made.bosses).push_back(*spot);
            continue;
        }
        missing.push_back((pin ? "pin " : "boss ") + std::to_string(pin ? i + 1 : i - pins.size() + 1));
        if (first == 0)
            first = static_cast<std::uint32_t>(i + 1);
    }
    if (missing.empty())
        return made;
    std::string list;
    for (std::size_t i = 0; i < missing.size(); ++i)
        list += (i == 0 ? "" : i + 1 == missing.size() ? " and " : ", ") + missing[i];
    return kernel::Failure{kernel::Error::bad_input,
                           "Not enough material for " + list + ". Move " + (missing.size() == 1 ? "it" : "them") +
                               ", use smaller pins or screws, or fewer.",
                           std::nullopt, first};
}

} // namespace eval::split_layout
