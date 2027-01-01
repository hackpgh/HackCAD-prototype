#include "core/cam/crossings.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace core::cam::crossings {

using cutting::Form;
using cutting::Piece;
using cutting::Point;
using cutting::TURN;

double share_of(const Piece &arc, Point way) {
    double from_start = std::atan2(way.y, way.x) - arc.start;
    from_start = arc.sweep > 0 ? std::fmod(from_start, TURN) : std::fmod(-from_start, TURN);
    if (from_start < 0)
        from_start += TURN;
    // Just before the start is the start, not nearly a whole turn after it.
    const double sweep = std::abs(arc.sweep);
    if (from_start > sweep && TURN - from_start < from_start - sweep)
        from_start -= TURN;
    return from_start / sweep;
}

namespace {

/** A line that misses an arc by this much still touches it. */
constexpr double SLACK = 2e-6;

Point left(Point way) { return {-way.y, way.x}; }

void keep(std::vector<double> &out, double t) {
    if (t > 0 && t < 1)
        out.push_back(t);
}

void cross_lines(const Piece &a, const Piece &b, std::vector<double> &on_a, std::vector<double> &on_b) {
    const Point u = a.to - a.from, v = b.to - b.from, between = b.from - a.from;
    const double turn = cross(u, v);
    if (std::abs(turn) <= 1e-12 * size(u) * size(v))
        return;
    const double s = cross(between, v) / turn, t = cross(between, u) / turn;
    const double near_a = JOINT / size(u), near_b = JOINT / size(v);
    if (s < -near_a || s > 1 + near_a || t < -near_b || t > 1 + near_b)
        return;
    keep(on_a, s);
    keep(on_b, t);
}

void at_point(const Piece &arc, Point p, std::vector<double> &out) { keep(out, share_of(arc, p - arc.centre)); }

bool passes(const Piece &arc, Point p) {
    const double t = share_of(arc, p - arc.centre), spare = JOINT / (std::abs(arc.sweep) * arc.radius);
    return t >= -spare && t <= 1 + spare;
}

void cross_line_arc(const Piece &line, const Piece &arc, std::vector<double> &on_line, std::vector<double> &on_arc) {
    const Point way = line.to - line.from;
    const double length = size(way);
    const double foot = dot(arc.centre - line.from, way) / (length * length);
    const double off = apart(arc.centre, line.from + way * foot);
    // A line that nearly touches crosses at the point where it is nearest.
    const double half = off < arc.radius ? std::sqrt(arc.radius * arc.radius - off * off) / length : 0;
    if (off > arc.radius + SLACK)
        return;
    const double spare = JOINT / length;
    for (const double t : {foot - half, foot + half}) {
        const Point p = line.from + way * t;
        if (t < -spare || t > 1 + spare || !passes(arc, p))
            continue;
        keep(on_line, t);
        at_point(arc, p, on_arc);
    }
}

void cross_arcs(const Piece &a, const Piece &b, std::vector<double> &on_a, std::vector<double> &on_b) {
    const Point between = b.centre - a.centre;
    const double distance = size(between);
    if (distance < 1e-9 || distance > a.radius + b.radius + SLACK || distance < std::abs(a.radius - b.radius) - SLACK)
        return;
    const double along = (distance * distance + a.radius * a.radius - b.radius * b.radius) / (2 * distance);
    const double half = std::sqrt(std::max(0.0, a.radius * a.radius - along * along));
    const Point foot = a.centre + between * (along / distance), aside = left(between) * (half / distance);
    for (const Point p : {foot + aside, foot - aside})
        if (passes(a, p) && passes(b, p)) {
            at_point(a, p, on_a);
            at_point(b, p, on_b);
        }
}

} // namespace

void cross_pieces(const Piece &a, const Piece &b, std::vector<double> &on_a, std::vector<double> &on_b) {
    if (a.form == Form::line && b.form == Form::line)
        cross_lines(a, b, on_a, on_b);
    else if (a.form == Form::line)
        cross_line_arc(a, b, on_a, on_b);
    else if (b.form == Form::line)
        cross_line_arc(b, a, on_b, on_a);
    else
        cross_arcs(a, b, on_a, on_b);
}

Piece part_of(const Piece &piece, double from, double to) {
    if (from <= 0 && to >= 1)
        return piece;
    if (piece.form == Form::line)
        return cutting::line(at(piece, from), at(piece, to), piece.source);
    return cutting::arc(piece.centre, piece.radius, piece.start + piece.sweep * from, piece.sweep * (to - from), piece.source);
}

} // namespace core::cam::crossings
