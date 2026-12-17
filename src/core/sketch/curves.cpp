#include "core/sketch/curves.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <numbers>
#include <vector>

namespace sketch {
namespace {

constexpr double near_enough = 1e-6; // mm: how far an end may be from the curve it is on (R-SKT-011 C1)
constexpr int pieces = 256;          // of an ellipse that is searched

/** Whether t is on the curve, or so little beyond an end that the point is still there. */
bool on(const Curve &curve, double t) {
    const double slack = near_enough / std::max(length(curve.towards(t)), near_enough);
    return curve.closed() || (t >= curve.from - slack && t <= curve.to + slack);
}

void add(std::vector<Meeting> &to, const Curve &a, double ta, const Curve &b, double tb) {
    if (a.round())
        ta = a.within(ta);
    if (b.round())
        tb = b.within(tb);
    if (!on(a, ta) || !on(b, tb))
        return;
    const auto at = a.at(ta);
    for (const auto &other : to)
        if (length(other.at - at) <= near_enough)
            return;
    to.push_back({ta, tb, at, std::abs(cross(unit(a.towards(ta)), unit(b.towards(tb)))) > 1e-5});
}

void line_line(std::vector<Meeting> &to, const Curve &a, const Curve &b) {
    const double by = cross(a.along, b.along);
    if (std::abs(by) <= 1e-12 * length(a.along) * length(b.along))
        return;
    const auto apart = b.middle - a.middle;
    add(to, a, cross(apart, b.along) / by, b, cross(apart, a.along) / by);
}

/** With the ellipse as the circle of radius 1, the line gives a quadratic equation. */
void line_round(std::vector<Meeting> &to, const Curve &line, const Curve &round, bool swapped) {
    const double large = dot(round.along, round.along), smaller = dot(round.across, round.across);
    const auto flat = [&](Vec v) { return Vec{dot(v, round.along) / large, dot(v, round.across) / smaller}; };
    const auto start = flat(line.middle - round.middle), by = flat(line.along);
    const double a = dot(by, by), half = dot(start, by);
    // The nearest point of the line to the middle: the line touches when that is at 1, within what can be seen.
    const double t = -half / a, away = length(start + by * t);
    const double unseen = near_enough / std::sqrt(std::max(large, smaller));
    std::vector<double> found;
    if (std::abs(away - 1) <= unseen)
        found = {t};
    else if (away < 1)
        for (const double side : {-1.0, 1.0})
            found.push_back(t + side * std::sqrt((1 - away * away) / a));
    for (const double s : found) {
        const auto p = start + by * s;
        const double angle = std::atan2(p.y, p.x);
        if (swapped)
            add(to, round, angle, line, s);
        else
            add(to, line, s, round, angle);
    }
}

bool is_circle(const Curve &c) { return std::abs(length(c.along) - length(c.across)) <= 1e-12 * length(c.along); }

/** The t of the point of a round curve in a direction that is given in its own axes. */
double angle_of(const Curve &round, Vec point) {
    const auto v = point - round.middle;
    return std::atan2(dot(v, round.across) / dot(round.across, round.across), dot(v, round.along) / dot(round.along, round.along));
}

void circle_circle(std::vector<Meeting> &to, const Curve &a, const Curve &b) {
    const auto apart = b.middle - a.middle;
    const double d = length(apart), r = length(a.along), s = length(b.along);
    if (d <= near_enough || d > r + s + near_enough || d < std::abs(r - s) - near_enough)
        return;
    const double along = (d * d + r * r - s * s) / (2 * d);
    const double high = r * r - along * along;
    const bool touch = std::abs(d - r - s) <= near_enough || std::abs(d - std::abs(r - s)) <= near_enough;
    const auto way = unit(apart);
    for (const double side : {-1.0, 1.0}) {
        const auto p = a.middle + (touch ? way * std::copysign(r, along) : way * along + left(way) * (side * std::sqrt(std::max(high, 0.0))));
        add(to, a, angle_of(a, p), b, angle_of(b, p));
    }
}

/** Walks around a and looks where it goes from the inside of b to the outside, or only touches it. */
void round_round(std::vector<Meeting> &to, const Curve &a, const Curve &b) {
    const double large = dot(b.along, b.along), smaller = dot(b.across, b.across);
    const std::function<double(double)> outside = [&](double t) {
        const auto v = a.at(t) - b.middle;
        return std::hypot(dot(v, b.along) / large, dot(v, b.across) / smaller) - 1;
    };
    const double unseen = near_enough / std::sqrt(std::max(large, smaller));
    const double step = full_turn / pieces;
    const auto meet = [&](double t) { add(to, a, t, b, angle_of(b, a.at(t))); };
    const auto cross_between = [&](double low, double high) {
        const bool inside = outside(low) < 0;
        for (int k = 0; k < 60; ++k) {
            const double middle = (low + high) / 2;
            ((outside(middle) < 0) == inside ? low : high) = middle;
        }
        meet((low + high) / 2);
    };
    for (int i = 0; i < pieces; ++i) {
        const double t = i * step, here = outside(t);
        if ((here < 0) != (outside(t + step) < 0)) {
            cross_between(t, t + step);
            continue;
        }
        const double side = here < 0 ? -1 : 1; // the curves may come near each other between two samples, and part again
        if (side * here > side * outside(t - step) || side * here > side * outside(t + step))
            continue;
        double low = t - step, high = t + step;
        for (int k = 0; k < 80; ++k) {
            const double third = (high - low) / 3;
            if (side * outside(low + third) < side * outside(high - third))
                high -= third;
            else
                low += third;
        }
        const double nearest = (low + high) / 2, least = side * outside(nearest);
        if (std::abs(least) <= unseen) {
            meet(nearest);
        } else if (least < 0) {
            if ((outside(t - step) < 0) == (here < 0))
                cross_between(t - step, nearest);
            cross_between(nearest, t + step);
        }
    }
}

/** Where a piece of a spline meets another curve: both are halved until they are as good as straight. */
struct Pieces {
    std::vector<Meeting> &to;
    const Curve &a, &b;
    int left = 4000; ///< Pieces that may still be looked at: curves that lie on each other would meet everywhere.

    static bool apart(Vec p, Vec q, double more_a, Vec r, Vec s, double more_b) {
        const double more = more_a + more_b + near_enough;
        return std::max(p.x, q.x) + more < std::min(r.x, s.x) || std::max(r.x, s.x) + more < std::min(p.x, q.x) ||
               std::max(p.y, q.y) + more < std::min(r.y, s.y) || std::max(r.y, s.y) + more < std::min(p.y, q.y);
    }

    void search(double a0, double a1, double b0, double b1, int depth) {
        const auto p = a.at(a0), q = a.at(a1), r = b.at(b0), s = b.at(b1);
        const double more_a = a.bulge(a0, a1), more_b = b.bulge(b0, b1);
        const bool wide = (a.round() && a1 - a0 > 1) || (b.round() && b1 - b0 > 1);
        if (left <= 0 || (!wide && apart(p, q, more_a, r, s, more_b)))
            return;
        const double size = std::max(length(q - p), length(s - r));
        if (!wide && more_a <= 1e-3 * size && more_b <= 1e-3 * size && (std::abs(cross(unit(q - p), unit(s - r))) > 0.05 || size < 1e-3)) {
            --left;
            refine((a0 + a1) / 2, (b0 + b1) / 2, a0, a1, b0, b1);
            return;
        }
        if (depth > 60 || --left <= 0)
            return;
        if (length(q - p) + more_a >= length(s - r) + more_b) {
            search(a0, (a0 + a1) / 2, b0, b1, depth + 1);
            search((a0 + a1) / 2, a1, b0, b1, depth + 1);
        } else {
            search(a0, a1, b0, (b0 + b1) / 2, depth + 1);
            search(a0, a1, (b0 + b1) / 2, b1, depth + 1);
        }
    }

    /** Brings both points together from near the place, or as near as they get where the curves only touch. */
    void refine(double s, double t, double a0, double a1, double b0, double b1) {
        for (int k = 0; k < 50; ++k) {
            const auto u = a.towards(s), v = b.towards(t) * -1, way = b.at(t) - a.at(s);
            const double uu = dot(u, u) * (1 + 1e-12), uv = dot(u, v), vv = dot(v, v) * (1 + 1e-12), det = uu * vv - uv * uv;
            if (!(det > 0))
                break;
            const double ds = (vv * dot(u, way) - uv * dot(v, way)) / det, dt = (uu * dot(v, way) - uv * dot(u, way)) / det;
            s = std::clamp(s + ds, a0 - (a1 - a0), a1 + (a1 - a0));
            t = std::clamp(t + dt, b0 - (b1 - b0), b1 + (b1 - b0));
        }
        if (length(a.at(s) - b.at(t)) <= near_enough)
            add(to, a, s, b, t);
    }
};

} // namespace

Vec Curve::at(double t) const {
    if (cubic)
        return middle + (along + (square + cube * t) * t) * t;
    return straight ? middle + along * t : middle + along * std::cos(t) + across * std::sin(t);
}

Vec Curve::towards(double t) const {
    if (cubic)
        return along + (square * 2 + cube * (3 * t)) * t;
    return straight ? along : across * std::cos(t) - along * std::sin(t);
}

bool Curve::closed() const { return round() && to - from >= full_turn - 1e-12; }

double Curve::within(double angle) const {
    const double middle_of_range = (from + to) / 2;
    return middle_of_range + std::remainder(angle - middle_of_range, full_turn);
}

double Curve::bulge(double a, double b) const {
    if (cubic) // its second derivative is largest at one end
        return std::max(length(square * 2 + cube * (6 * a)), length(square * 2 + cube * (6 * b))) * (b - a) * (b - a) / 8;
    return straight ? 0 : std::max(length(along), length(across)) * (b - a) * (b - a) / 8;
}

std::vector<Vec> Curve::corners(double a, double b) const {
    const int steps = straight ? 1 : cubic ? 16 : std::max(2, static_cast<int>(std::ceil(std::abs(b - a) / (full_turn / 72))));
    std::vector<Vec> all;
    for (int i = 0; i <= steps; ++i)
        all.push_back(at(a + (b - a) * i / steps));
    return all;
}

double Curve::nearest(Vec point) const {
    if (straight)
        return std::clamp(dot(point - middle, along) / std::max(dot(along, along), 1e-300), 0.0, 1.0);
    double t = cubic ? from : angle_of(*this, point);
    if (cubic || !is_circle(*this)) {
        const double step = (cubic ? to - from : full_turn) / 64;
        double best = t, least = length(at(t) - point);
        for (int i = 0; i <= 64; ++i)
            if (const double distant = length(at(i * step) - point); distant < least) {
                least = distant;
                best = i * step;
            }
        double low = best - step, high = best + step;
        for (int k = 0; k < 80; ++k) {
            const double third = (high - low) / 3;
            if (length(at(low + third) - point) < length(at(high - third) - point))
                high -= third;
            else
                low += third;
        }
        t = (low + high) / 2;
    }
    if (cubic)
        return std::clamp(t, from, to);
    t = within(t);
    if (closed() || (t >= from && t <= to))
        return t;
    return length(at(from) - point) < length(at(to) - point) ? from : to;
}

Curve curve_of(const Entity &entity) {
    const auto &n = entity.numbers;
    switch (entity.kind) {
    case Kind::line:
        return {{n[0], n[1]}, {n[2] - n[0], n[3] - n[1]}, {}, 0, 1, true};
    case Kind::circle:
        return {{n[0], n[1]}, {n[2], 0}, {0, n[2]}, 0, full_turn, false};
    case Kind::arc:
        return {{n[0], n[1]}, {n[2], 0}, {0, n[2]}, n[3], n[4], false};
    case Kind::ellipse: {
        const Vec focus{n[2] - n[0], n[3] - n[1]};
        const auto way = unit(focus);
        return {{n[0], n[1]}, way * std::hypot(length(focus), n[4]), left(way) * n[4], 0, full_turn, false};
    }
    case Kind::point:
    case Kind::spline:
        break;
    }
    return {};
}

std::vector<Meeting> meetings(const Curve &a, const Curve &b) {
    std::vector<Meeting> found;
    if (a.cubic || b.cubic)
        Pieces{found, a, b}.search(a.from, a.to, b.from, b.to, 0);
    else if (a.straight && b.straight)
        line_line(found, a, b);
    else if (a.straight || b.straight)
        line_round(found, a.straight ? a : b, a.straight ? b : a, b.straight);
    else if (is_circle(a) && is_circle(b))
        circle_circle(found, a, b);
    else
        round_round(found, a, b);
    return found;
}

} // namespace sketch
