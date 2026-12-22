#include "core/cutting/kerf.h"

#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace core::cutting {
namespace {

constexpr double TINY = 1e-9;
/** Bisection steps that find the width of a narrow place: half the kerf over 2^20. */
constexpr int WIDTH_STEPS = 20;
/** How finely the moved contour is followed to find where it crosses itself, in mm. */
constexpr double CROSS_CHECK = 0.02;

double angle_of(Point p) { return std::atan2(p.y, p.x); }

/** Lines and arcs as they are; other curves as straight lines within CLOSE. */
std::vector<Piece> straightened(const std::vector<Piece> &pieces) {
    std::vector<Piece> out;
    for (const auto &piece : pieces) {
        if (piece.form == Form::line || piece.form == Form::arc) {
            if (piece.form == Form::arc || apart(piece.from, piece.to) > TINY)
                out.push_back(piece);
            continue;
        }
        const auto line_points = points(piece, CLOSE);
        for (std::size_t i = 1; i < line_points.size(); ++i)
            if (apart(line_points[i - 1], line_points[i]) > TINY)
                out.push_back(line(line_points[i - 1], line_points[i], piece.source));
    }
    return out;
}

/** The piece moved by `by` to the right of its way; none when an arc shrinks to nothing. */
std::optional<Piece> shifted(const Piece &piece, double by) {
    if (piece.form == Form::line) {
        const Point step = right(unit(piece.to - piece.from)) * by;
        return line(piece.from + step, piece.to + step, piece.source);
    }
    const double radius = piece.radius + (piece.sweep > 0 ? by : -by);
    if (radius <= TINY)
        return std::nullopt;
    return arc(piece.centre, radius, piece.start, piece.sweep, piece.source);
}

/** Where the full line or circle of two pieces meet, nearest to `around`. */
std::optional<Point> crossing(const Piece &a, const Piece &b, Point around) {
    std::vector<Point> found;
    const auto line_circle = [&](const Piece &straight, const Piece &round) {
        const Point way = unit(straight.to - straight.from);
        const Point from = straight.from - round.centre;
        const double along = dot(from, way), rest = dot(from, from) - round.radius * round.radius;
        const double root = along * along - rest;
        if (root < 0)
            return;
        for (const double sign : {-1.0, 1.0})
            found.push_back(straight.from + way * (-along + sign * std::sqrt(root)));
    };
    if (a.form == Form::line && b.form == Form::line) {
        const Point da = a.to - a.from, db = b.to - b.from;
        const double across = cross(da, db);
        if (std::abs(across) > TINY * size(da) * size(db))
            found.push_back(a.from + da * (cross(b.from - a.from, db) / across));
    } else if (a.form == Form::line) {
        line_circle(a, b);
    } else if (b.form == Form::line) {
        line_circle(b, a);
    } else {
        const Point between = b.centre - a.centre;
        const double distance = size(between);
        if (distance > TINY) {
            const double along = (distance * distance + a.radius * a.radius - b.radius * b.radius) / (2 * distance);
            const double height = a.radius * a.radius - along * along;
            if (height >= 0) {
                const Point foot = a.centre + unit(between) * along;
                for (const double sign : {-1.0, 1.0})
                    found.push_back(foot + right(unit(between)) * (sign * std::sqrt(height)));
            }
        }
    }
    std::optional<Point> best;
    for (const auto &p : found)
        if (!best || apart(p, around) < apart(*best, around))
            best = p;
    return best;
}

/** Moves the end (or the start) of a piece to a point on its line or circle; false when that turns it round. */
bool trim(Piece &piece, Point p, bool end) {
    if (piece.form == Form::line) {
        const Point before = piece.to - piece.from;
        (end ? piece.to : piece.from) = p;
        return dot(piece.to - piece.from, before) > 0;
    }
    if (end) {
        const double change = std::remainder(angle_of(p - piece.centre) - (piece.start + piece.sweep), TURN);
        const double sweep = piece.sweep + change;
        if (sweep * piece.sweep <= 0)
            return false;
        piece = arc(piece.centre, piece.radius, piece.start, sweep, piece.source);
    } else {
        const double change = std::remainder(angle_of(p - piece.centre) - piece.start, TURN);
        const double sweep = piece.sweep - change;
        if (sweep * piece.sweep <= 0)
            return false;
        piece = arc(piece.centre, piece.radius, piece.start + change, sweep, piece.source);
    }
    return true;
}

bool crosses_itself(const std::vector<Point> &ring) {
    const std::size_t count = ring.size();
    for (std::size_t i = 0; i < count; ++i)
        for (std::size_t j = i + 2; j < count; ++j) {
            if (i == 0 && j == count - 1)
                continue; // neighbours across the start
            if (meet(ring[i], ring[(i + 1) % count], ring[j], ring[(j + 1) % count]))
                return true;
        }
    return false;
}

/** The contour moved by `by` to the right, without looking for its width. */
Kerfed moved_by(const Contour &contour, double by) {
    Kerfed result{.contour = contour, .vanished = false, .crosses = false, .width = 0};
    const auto pieces = straightened(contour.pieces);
    std::vector<Piece> moved;
    for (const auto &piece : pieces) {
        auto shift = shifted(piece, by);
        if (!shift) {
            result.vanished = true;
            return result;
        }
        moved.push_back(std::move(*shift));
    }
    std::vector<std::optional<Piece>> corners(moved.size());
    const std::size_t count = moved.size();
    for (std::size_t i = 0; i < count && count > 1; ++i) {
        const std::size_t next = (i + 1) % count;
        const Point v = pieces[i].to, in = unit(heading(pieces[i], 1)), out = unit(heading(pieces[next], 0));
        const double turn = cross(in, out), along = dot(in, out);
        if (std::abs(turn) < 1e-9 && along > 0) {
            moved[next].from = moved[i].to; // tangent: they meet already
            continue;
        }
        if (turn > 0) { // turns away from the side moved to: round the corner
            corners[i] = arc(v, by, angle_of(right(in)), std::atan2(turn, along), contour.pieces.front().source);
            continue;
        }
        const auto p = crossing(moved[i], moved[next], v);
        if (!p || !trim(moved[i], *p, true) || !trim(moved[next], *p, false)) {
            result.vanished = true;
            return result;
        }
    }
    result.contour.pieces.clear();
    for (std::size_t i = 0; i < count; ++i) {
        result.contour.pieces.push_back(moved[i]);
        if (corners[i])
            result.contour.pieces.push_back(*corners[i]);
    }
    const auto before = ring_of(contour, CROSS_CHECK), after = ring_of(result.contour, CROSS_CHECK);
    result.crosses = (area(before) > 0) != (area(after) > 0) || crosses_itself(after);
    return result;
}

} // namespace

Kerfed kerfed(const Contour &contour, double kerf) {
    if (!contour.closed || kerf <= 0)
        return {.contour = contour, .vanished = false, .crosses = false, .width = 0};
    auto result = moved_by(contour, kerf / 2);
    if (!result.troubled())
        return result;
    double fine = 0, failing = kerf / 2;
    for (int step = 0; step < WIDTH_STEPS; ++step) {
        const double middle = (fine + failing) / 2;
        (moved_by(contour, middle).troubled() ? failing : fine) = middle;
    }
    result.width = 2 * failing;
    return result;
}

} // namespace core::cutting
