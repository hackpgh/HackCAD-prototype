#include "core/artwork/stroke.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace core::artwork {
namespace {

using kernel::Point2;

/** The most pairs of sides that are compared: about a tenth of a second. */
constexpr std::size_t MOST_PAIRS = 40'000'000;

struct Side {
    Point2 from, to;
    Point2 way; ///< Of length 1.
};

double cross(const Point2 &a, const Point2 &b) { return a.x * b.y - a.y * b.x; }

/** The sides of a ring, with the material to their left. */
void add_sides(std::vector<Side> &sides, const kernel::Outline &outline, bool hole) {
    auto points = points_of(outline, 6);
    if (area_of(outline) < 0 != hole)
        std::ranges::reverse(points);
    for (std::size_t i = 0; i < points.size(); ++i) {
        const auto &a = points[i], &b = points[(i + 1) % points.size()];
        const double length = std::hypot(b.x - a.x, b.y - a.y);
        if (length > 1e-6)
            sides.push_back({a, b, {(b.x - a.x) / length, (b.y - a.y) / length}});
    }
}

} // namespace

double thinnest(const Shapes &shapes) {
    std::vector<std::vector<Side>> all;
    std::size_t pairs = 0;
    for (const auto &shape : shapes) {
        auto &sides = all.emplace_back();
        add_sides(sides, shape.outer, false);
        for (const auto &hole : shape.holes)
            add_sides(sides, hole, true);
        pairs += sides.size() * sides.size();
        if (pairs > MOST_PAIRS)
            return 0;
    }
    double least = 1e300;
    for (const auto &sides : all)
        for (const auto &side : sides) {
            // Straight across from the middle of a side to the nearest one that runs the other way.
            const Point2 middle{(side.from.x + side.to.x) / 2, (side.from.y + side.to.y) / 2}, in{-side.way.y, side.way.x};
            double nearest = least;
            bool faces = false;
            for (const auto &other : sides) {
                const double turn = cross(in, other.way);
                if (std::abs(turn) < 1e-9)
                    continue;
                const Point2 to{other.from.x - middle.x, other.from.y - middle.y};
                const double away = cross(to, other.way) / turn, along = cross(to, in) / turn;
                const double length = std::hypot(other.to.x - other.from.x, other.to.y - other.from.y);
                if (away <= 1e-6 || away >= nearest || along < -1e-9 || along > length + 1e-9)
                    continue;
                nearest = away;
                faces = side.way.x * other.way.x + side.way.y * other.way.y < -0.9;
            }
            if (faces)
                least = nearest;
        }
    return least < 1e300 ? least : 0;
}

} // namespace core::artwork
