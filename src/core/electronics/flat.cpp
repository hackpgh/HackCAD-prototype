#include "core/electronics/flat.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;

constexpr double CLOSE = 0.001;

Point2 minus(Point2 a, Point2 b) { return {a.x - b.x, a.y - b.y}; }
double cross(Point2 a, Point2 b) { return a.x * b.y - a.y * b.x; }
double dot(Point2 a, Point2 b) { return a.x * b.x + a.y * b.y; }
double apart(Point2 a, Point2 b) { return std::hypot(a.x - b.x, a.y - b.y); }

/** A straight piece; both ends the same for a point. */
struct Piece {
    Point2 from, to;
};

Point2 nearest_on(const Piece &piece, Point2 point) {
    const auto way = minus(piece.to, piece.from);
    const double size = dot(way, way);
    const double t = size > 0 ? std::clamp(dot(minus(point, piece.from), way) / size, 0.0, 1.0) : 0;
    return {piece.from.x + way.x * t, piece.from.y + way.y * t};
}

/** Two points, one of each of two things, that are nearest to one another. */
using Pair = std::pair<Point2, Point2>;

Pair nearest(const Piece &a, const Piece &b) {
    const auto way_a = minus(a.to, a.from), way_b = minus(b.to, b.from), start = minus(b.from, a.from);
    const double turn = cross(way_a, way_b);
    if (std::abs(turn) > 1e-15) {
        const double s = cross(start, way_b) / turn, t = cross(start, way_a) / turn;
        if (s >= 0 && s <= 1 && t >= 0 && t <= 1) {
            const Point2 at{a.from.x + way_a.x * s, a.from.y + way_a.y * s};
            return {at, at};
        }
    }
    Pair best{a.from, nearest_on(b, a.from)};
    const auto offer = [&](Point2 on_a, Point2 on_b) {
        if (apart(on_a, on_b) < apart(best.first, best.second))
            best = {on_a, on_b};
    };
    offer(a.to, nearest_on(b, a.to));
    offer(nearest_on(a, b.from), b.from);
    offer(nearest_on(a, b.to), b.to);
    return best;
}

/** The pieces of a core: one for a point or a line, the edges of a polygon. */
std::vector<Piece> pieces_of(const std::vector<Point2> &core) {
    std::vector<Piece> pieces;
    if (core.size() < 3) {
        if (!core.empty())
            pieces.push_back({core.front(), core.back()});
        return pieces;
    }
    pieces.reserve(core.size());
    for (std::size_t i = 0; i < core.size(); ++i)
        pieces.push_back({core[i], core[(i + 1) % core.size()]});
    return pieces;
}

/** Where the cores of two shapes are nearest; the same point twice when they touch or one is inside the other. */
Pair nearest(const Flat &a, const Flat &b) {
    if (a.core.empty() || b.core.empty())
        return {{0, 0}, {std::numeric_limits<double>::max(), 0}};
    if (a.core.size() > 2 && inside(a.core, b.core.front()))
        return {b.core.front(), b.core.front()};
    if (b.core.size() > 2 && inside(b.core, a.core.front()))
        return {a.core.front(), a.core.front()};
    Pair best{a.core.front(), b.core.front()};
    double least = std::numeric_limits<double>::max();
    const auto of_b = pieces_of(b.core);
    for (const auto &one : pieces_of(a.core))
        for (const auto &other : of_b) {
            const auto pair = nearest(one, other);
            if (const double far_off = apart(pair.first, pair.second); far_off < least) {
                least = far_off;
                best = pair;
            }
        }
    return best;
}

/** The area within, above 0 when the corners run counter-clockwise. */
double area(const std::vector<Point2> &polygon) {
    double sum = 0;
    for (std::size_t i = 0; i < polygon.size(); ++i)
        sum += cross(polygon[i], polygon[(i + 1) % polygon.size()]);
    return sum / 2;
}

/** Whether a point is inside by more than a hair. */
bool well_inside(const std::vector<Point2> &polygon, Point2 point) { return inside(polygon, point) && to_edge(polygon, point) > CLOSE; }

/** Whether two pieces cross with a hair of each on both sides of the other. */
bool cross_well(const Piece &a, const Piece &b) {
    const auto side = [](const Piece &of, Point2 point) {
        const auto way = minus(of.to, of.from);
        const double size = std::hypot(way.x, way.y);
        return size > 0 ? cross(way, minus(point, of.from)) / size : 0;
    };
    const auto both = [&](const Piece &of, const Piece &by) {
        const double first = side(of, by.from), second = side(of, by.to);
        return (first > CLOSE && second < -CLOSE) || (first < -CLOSE && second > CLOSE);
    };
    return both(a, b) && both(b, a);
}

} // namespace

FlatBox box_of(const Flat &flat) {
    constexpr double most = std::numeric_limits<double>::max();
    FlatBox box{{most, most}, {-most, -most}};
    for (const auto &point : flat.core) {
        box.low = {std::min(box.low.x, point.x - flat.radius), std::min(box.low.y, point.y - flat.radius)};
        box.high = {std::max(box.high.x, point.x + flat.radius), std::max(box.high.y, point.y + flat.radius)};
    }
    return box;
}

bool inside(const std::vector<Point2> &polygon, Point2 point) {
    bool within_it = false;
    for (std::size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
        const auto &a = polygon[i], &b = polygon[j];
        if (apart(nearest_on({a, b}, point), point) < 1e-9)
            return true;
        if ((a.y > point.y) != (b.y > point.y) && point.x < (b.x - a.x) * (point.y - a.y) / (b.y - a.y) + a.x)
            within_it = !within_it;
    }
    return within_it;
}

double to_edge(const std::vector<Point2> &polygon, Point2 point) {
    double least = std::numeric_limits<double>::max();
    for (const auto &piece : pieces_of(polygon))
        least = std::min(least, apart(nearest_on(piece, point), point));
    return least;
}

double distance(const Flat &a, const Flat &b) {
    const auto pair = nearest(a, b);
    return std::max(0.0, apart(pair.first, pair.second) - a.radius - b.radius);
}

Point2 between(const Flat &a, const Flat &b) {
    const auto [on_a, on_b] = nearest(a, b);
    const double size = apart(on_a, on_b);
    const double along = size > 0 ? std::clamp((size + a.radius - b.radius) / 2 / size, 0.0, 1.0) : 0;
    return {on_a.x + (on_b.x - on_a.x) * along, on_a.y + (on_b.y - on_a.y) * along};
}

bool within(const std::vector<Point2> &polygon, const Flat &flat) {
    if (!std::all_of(flat.core.begin(), flat.core.end(), [&](Point2 point) {
            const double edge = to_edge(polygon, point);
            return edge < CLOSE ? flat.radius <= edge + CLOSE : inside(polygon, point) && edge + CLOSE >= flat.radius;
        }))
        return false;
    if (flat.core.size() < 2)
        return true;
    const auto edges = pieces_of(polygon); // a long piece may leave a hollow outline between its ends
    for (const auto &piece : pieces_of(flat.core))
        for (const auto &edge : edges) {
            const auto pair = nearest(piece, edge);
            if (cross_well(piece, edge) || apart(pair.first, pair.second) + CLOSE < flat.radius)
                return false;
        }
    return true;
}

bool overlap(const std::vector<Point2> &a, const std::vector<Point2> &b) {
    if (a.size() < 3 || b.size() < 3)
        return false;
    const auto of_b = pieces_of(b);
    for (const auto &one : pieces_of(a))
        for (const auto &other : of_b)
            if (cross_well(one, other))
                return true;
    // No edges cross: one may hold the other, or their edges lie on one another. Each edge is cut where a corner of the other lies on
    // it, and the middle of each cut, moved a hair inward, decides.
    const auto holds = [](const std::vector<Point2> &outer, const std::vector<Point2> &inner) {
        const double way_round = area(inner) >= 0 ? 1 : -1;
        for (const auto &piece : pieces_of(inner)) {
            const auto way = minus(piece.to, piece.from);
            const double size = std::hypot(way.x, way.y);
            if (size < CLOSE)
                continue;
            std::vector<double> cuts{0, 1};
            for (const auto &corner : outer)
                if (apart(nearest_on(piece, corner), corner) < CLOSE)
                    cuts.push_back(std::clamp(dot(minus(corner, piece.from), way) / size / size, 0.0, 1.0));
            std::sort(cuts.begin(), cuts.end());
            for (std::size_t i = 1; i < cuts.size(); ++i) {
                const double middle = (cuts[i - 1] + cuts[i]) / 2;
                const Point2 inward{piece.from.x + way.x * middle - way.y / size * 3 * CLOSE * way_round,
                                    piece.from.y + way.y * middle + way.x / size * 3 * CLOSE * way_round};
                if (well_inside(outer, inward) && well_inside(inner, inward))
                    return true;
            }
        }
        return false;
    };
    return holds(a, b) || holds(b, a);
}

std::optional<EdgePoint> nearest_edge(const std::vector<Point2> &polygon, Point2 point) {
    std::optional<EdgePoint> best;
    const double way_round = area(polygon) >= 0 ? 1 : -1;
    for (const auto &piece : pieces_of(polygon)) {
        const auto way = minus(piece.to, piece.from);
        const double size = std::hypot(way.x, way.y);
        const auto at = nearest_on(piece, point);
        if (size > 0 && (!best || apart(at, point) < best->distance))
            best = EdgePoint{.at = at, .out = {way.y / size * way_round, -way.x / size * way_round}, .distance = apart(at, point)};
    }
    return best;
}

} // namespace core::electronics
