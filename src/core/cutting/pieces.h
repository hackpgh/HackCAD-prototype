/**
 * @file
 * The lines of a flat part, in mm, as a laser cutter or a router gets them (A-XCH-1, R-XCH-010 to R-XCH-012): straight lines, arcs
 * and circles as they are, ellipses as ellipses, and other curves as cubic curves. Plain geometry, without the kernel.
 */
#pragma once

#include <cmath>
#include <numbers>
#include <string>
#include <vector>

namespace core::cutting {

/** A whole turn, in radians. */
inline constexpr double TURN = 2 * std::numbers::pi;

/** How far a polyline or a cubic curve may be from the true curve, in mm: half of the 0.01 mm that R-XCH-010 C4 allows. */
inline constexpr double CLOSE = 0.005;

/** A point, or a way from one point to another; in mm. */
struct Point {
    double x = 0, y = 0;
};
inline Point operator+(Point a, Point b) { return {a.x + b.x, a.y + b.y}; }
inline Point operator-(Point a, Point b) { return {a.x - b.x, a.y - b.y}; }
inline Point operator*(Point a, double by) { return {a.x * by, a.y * by}; }
inline double dot(Point a, Point b) { return a.x * b.x + a.y * b.y; }
/** Above 0 when b is counter-clockwise of a. */
inline double cross(Point a, Point b) { return a.x * b.y - a.y * b.x; }
inline double size(Point a) { return std::hypot(a.x, a.y); }
inline double apart(Point a, Point b) { return size(b - a); }
/** A quarter of a turn clockwise: to the right of a way. */
inline Point right(Point a) { return {a.y, -a.x}; }
/** With length 1; along x when it has none. */
inline Point unit(Point a) {
    const double length = size(a);
    return length > 0 ? a * (1 / length) : Point{1, 0};
}

/** What a piece is. */
enum class Form {
    line,    ///< From `from` to `to`.
    arc,     ///< Around `centre` with `radius`, from the angle `start` by `sweep`; counter-clockwise when that is above 0. A circle turns once.
    ellipse, ///< Around `centre`: centre + major cos t + its quarter turn × ratio sin t, t from `start` by `sweep`.
    cubic,   ///< A cubic Bézier curve from `from` over `c1` and `c2` to `to`.
};

/** One piece of a contour, running from `from` to `to`. */
struct Piece {
    Form form = Form::line;
    Point from = {}, to = {};
    Point centre = {};
    double radius = 0;       ///< Of an arc.
    double start = 0;        ///< Angle of an arc, parameter of an ellipse, in radians.
    double sweep = 0;        ///< Signed.
    Point major = {};        ///< Of an ellipse: from its centre to the end of its long axis.
    double ratio = 1;        ///< Of an ellipse: its short axis over its long one.
    Point c1 = {}, c2 = {};  ///< Of a cubic curve.
    std::string source = {}; ///< What it was made from, such as an entity of a sketch; pieces of one curve share it.
};

/** A straight line. */
Piece line(Point from, Point to, std::string source = {});
/** An arc, or a circle when the sweep is a whole turn. */
Piece arc(Point centre, double radius, double start, double sweep, std::string source = {});
/** A part of an ellipse, or all of it. */
Piece ellipse(Point centre, Point major, double ratio, double start, double sweep, std::string source = {});
/** A cubic curve. */
Piece cubic(Point from, Point c1, Point c2, Point to, std::string source = {});

/** Whether the piece goes once round: a whole circle or ellipse. */
bool whole(const Piece &piece);
/** The point at t, from 0 at `from` to 1 at `to`. */
Point at(const Piece &piece, double t);
/** The way it goes at t, not of length 1. */
Point heading(const Piece &piece, double t);
/** The same piece the other way round. */
Piece reversed(const Piece &piece);
/** Points from `from` to `to`, both included, with straight lines between them at most `within` from the piece. */
std::vector<Point> points(const Piece &piece, double within = CLOSE);
/** Cubic curves that follow an ellipse within `within`. */
std::vector<Piece> cubics(const Piece &ellipse, double within = CLOSE);
/** Moves a piece by a way. */
Piece moved(Piece piece, Point by);

/** The points of pieces one after another, each meeting point once. */
std::vector<Point> trace(const std::vector<Piece> &pieces, double within = CLOSE);

/** The smallest rectangle around points. */
struct Box {
    Point low{1e300, 1e300}, high{-1e300, -1e300};
    void add(Point p);
    void add(const Box &other);
    bool empty() const { return low.x > high.x; }
    double width() const { return empty() ? 0 : high.x - low.x; }
    double height() const { return empty() ? 0 : high.y - low.y; }
    /** Whether the two overlap, or come nearer than `by`. */
    bool touches(const Box &other, double by) const;
};

/** The box around points. */
Box box_of(const std::vector<Point> &points);

/** The box around a piece: exact for lines, arcs and ellipses, within CLOSE for cubic curves. */
Box box_of(const Piece &piece);

/** The area of a closed polyline, above 0 when it runs counter-clockwise. */
double area(const std::vector<Point> &ring);
/** Whether a point lies inside a closed polyline. */
bool inside(const std::vector<Point> &ring, Point p);
/** Whether two straight lines cross or touch, ends included. */
bool meet(Point a, Point b, Point c, Point d);

} // namespace core::cutting
