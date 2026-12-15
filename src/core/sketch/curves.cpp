#include "core/sketch/curves.h"

#include <algorithm>
#include <functional>
#include <numbers>

namespace sketch {
namespace {

constexpr double turn = 2 * std::numbers::pi;
constexpr double near_enough = 1e-6; // mm: how far an end may be from the curve it is on (R-SKT-011 C1)
constexpr int pieces = 256;          // of an ellipse that is searched

/** Whether t is on the curve, or so little beyond an end that the point is still there. */
bool on(const Curve &curve, double t) {
    const double slack = near_enough / std::max(length(curve.towards(t)), near_enough);
    return curve.closed() || (t >= curve.from - slack && t <= curve.to + slack);
}

void add(std::vector<Meeting> &to, const Curve &a, double ta, const Curve &b, double tb) {
    if (!a.straight)
        ta = a.within(ta);
    if (!b.straight)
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
    const double large = dot(round.along, round.along), small = dot(round.across, round.across);
    const auto flat = [&](Vec v) { return Vec{dot(v, round.along) / large, dot(v, round.across) / small}; };
    const auto start = flat(line.middle - round.middle), by = flat(line.along);
    const double a = dot(by, by), half = dot(start, by);
    // The nearest point of the line to the middle: the line touches when that is at 1, within what can be seen.
    const double t = -half / a, away = length(start + by * t);
    const double unseen = near_enough / std::sqrt(std::max(large, small));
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
    const double large = dot(b.along, b.along), small = dot(b.across, b.across);
    const std::function<double(double)> outside = [&](double t) {
        const auto v = a.at(t) - b.middle;
        return std::hypot(dot(v, b.along) / large, dot(v, b.across) / small) - 1;
    };
    const double unseen = near_enough / std::sqrt(std::max(large, small));
    const double step = turn / pieces;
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

} // namespace

Vec Curve::at(double t) const { return straight ? middle + along * t : middle + along * std::cos(t) + across * std::sin(t); }

Vec Curve::towards(double t) const { return straight ? along : across * std::cos(t) - along * std::sin(t); }

bool Curve::closed() const { return !straight && to - from >= turn - 1e-12; }

double Curve::within(double angle) const {
    const double middle_of_range = (from + to) / 2;
    return middle_of_range + std::remainder(angle - middle_of_range, turn);
}

double Curve::bulge(double a, double b) const {
    return straight ? 0 : std::max(length(along), length(across)) * (b - a) * (b - a) / 8;
}

double Curve::nearest(Vec point) const {
    if (straight)
        return std::clamp(dot(point - middle, along) / std::max(dot(along, along), 1e-300), 0.0, 1.0);
    double t = angle_of(*this, point);
    if (!is_circle(*this)) {
        double best = t, least = length(at(t) - point);
        for (int i = 0; i < 64; ++i)
            if (const double far = length(at(i * turn / 64) - point); far < least) {
                least = far;
                best = i * turn / 64;
            }
        double low = best - turn / 64, high = best + turn / 64;
        for (int k = 0; k < 80; ++k) {
            const double third = (high - low) / 3;
            if (length(at(low + third) - point) < length(at(high - third) - point))
                high -= third;
            else
                low += third;
        }
        t = (low + high) / 2;
    }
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
        return {{n[0], n[1]}, {n[2], 0}, {0, n[2]}, 0, turn, false};
    case Kind::arc:
        return {{n[0], n[1]}, {n[2], 0}, {0, n[2]}, n[3], n[4], false};
    case Kind::ellipse: {
        const Vec focus{n[2] - n[0], n[3] - n[1]};
        const auto way = unit(focus);
        return {{n[0], n[1]}, way * std::hypot(length(focus), n[4]), left(way) * n[4], 0, turn, false};
    }
    case Kind::point:
        break;
    }
    return {};
}

std::vector<Meeting> meetings(const Curve &a, const Curve &b) {
    std::vector<Meeting> found;
    if (a.straight && b.straight)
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
