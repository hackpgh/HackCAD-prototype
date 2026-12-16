/**
 * @file
 * Entities as curves that run from one end to the other: points of them, how near one is, and where two cross. Plain
 * geometry of a sketch, without the solver.
 */
#pragma once

#include "core/sketch/sketch.h"

#include <array>
#include <cmath>
#include <numbers>
#include <vector>

namespace sketch {

/** A whole turn, in radians. */
inline constexpr double full_turn = 2 * std::numbers::pi;

/** A point of a sketch, or a way from one to another; in mm. */
struct Vec {
    double x = 0, y = 0;
};
inline Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y}; }
inline Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y}; }
inline Vec operator*(Vec a, double by) { return {a.x * by, a.y * by}; }
inline double dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y; }
/** Above 0 when b is counter-clockwise of a. */
inline double cross(Vec a, Vec b) { return a.x * b.y - a.y * b.x; }
inline double length(Vec a) { return std::hypot(a.x, a.y); }
/** A quarter of a turn counter-clockwise. */
inline Vec left(Vec a) { return {-a.y, a.x}; }
/** With length 1; along x when it has none. */
inline Vec unit(Vec a) {
    const double size = length(a);
    return size > 0 ? a * (1 / size) : Vec{1, 0};
}
/** The same point as position() gives it. */
inline Vec vec(const std::array<double, 2> &at) { return {at[0], at[1]}; }

/**
 * A line from `middle` by `along`, with t from 0 to 1; or a part of an ellipse, a circle being one too, around `middle`
 * at `along` cos t + `across` sin t; or a piece of a spline, `middle` + `along` t + `square` t2 + `cube` t3 with t from 0 to 1.
 */
struct Curve {
    Vec middle, along, across;
    double from = 0, to = 1; ///< The range of t; a whole turn when the curve is closed.
    bool straight = true;
    bool cubic = false;
    Vec square = {}, cube = {};

    /** A part of an ellipse or a circle, whose t is an angle. */
    bool round() const { return !straight && !cubic; }

    /** The point at t. */
    Vec at(double t) const;
    /** How the point moves with t. */
    Vec towards(double t) const;
    /** Whether the curve is a whole circle or ellipse. */
    bool closed() const;
    /** The t of the nearest point of the curve. */
    double nearest(Vec point) const;
    /** An angle as a t of this curve: a whole number of turns further or back, the nearest one to its range. */
    double within(double angle) const;
    /** The longest distance between the piece from a to b and its chord, or more. */
    double bulge(double a, double b) const;
    /** Points of the piece from a to b, so near that lines between them look like the curve. */
    std::vector<Vec> corners(double a, double b) const;
};

/** An entity that is no point and no spline; curves_of() in spline.h takes every one. */
Curve curve_of(const Entity &entity);

/** Where two curves meet. */
struct Meeting {
    double a, b; ///< The t of each curve.
    Vec at;
    bool crosses; ///< False where they only touch.
};

/**
 * Every place where two curves cross or touch. Straight ones that lie on each other, and the same circle twice, meet
 * nowhere in particular.
 */
std::vector<Meeting> meetings(const Curve &a, const Curve &b);

} // namespace sketch
