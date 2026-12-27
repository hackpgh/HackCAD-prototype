// Sketches for the solver's tests and benchmark, made in code, and measures of their rules that do not use the solver.
#pragma once

#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

namespace fixtures {

using sketch::Constraint;
using sketch::Entity;
using sketch::Kind;
using sketch::Ref;
using sketch::Sketch;
using sketch::Spot;

inline Entity point(std::string id, double x, double y) { return {std::move(id), Kind::point, {x, y}}; }
inline Entity line(std::string id, double x1, double y1, double x2, double y2) {
    return {std::move(id), Kind::line, {x1, y1, x2, y2}};
}
inline Entity circle(std::string id, double x, double y, double r) { return {std::move(id), Kind::circle, {x, y, r}}; }
inline Entity arc(std::string id, double x, double y, double r, double start, double end) {
    return {std::move(id), Kind::arc, {x, y, r, start, end}};
}
inline Entity ellipse(std::string id, double x, double y, double fx, double fy, double b) {
    return {std::move(id), Kind::ellipse, {x, y, fx, fy, b}};
}

inline Ref whole(std::string id) { return {std::move(id), Spot::whole}; }
inline Ref start(std::string id) { return {std::move(id), Spot::start}; }
inline Ref end(std::string id) { return {std::move(id), Spot::end}; }
inline Ref center(std::string id) { return {std::move(id), Spot::center}; }

/** A rule without a value; its ID counts up within the sketch. */
inline void rule(Sketch &s, std::string type, std::vector<Ref> refs) {
    s.constraints.push_back({"c-" + std::to_string(s.constraints.size() + 1), std::move(type), std::move(refs), {}, {}, true});
}
/** A rule with a value. */
inline void rule(Sketch &s, std::string type, std::vector<Ref> refs, double value) {
    rule(s, std::move(type), std::move(refs));
    s.constraints.back().value = value;
}
/** A lock where the reference is now. */
inline void hold(Sketch &s, const Ref &ref) {
    s.constraints.push_back(sketch::lock(s, "c-" + std::to_string(s.constraints.size() + 1), ref));
}

/** Four lines joined corner to corner, two horizontal and two vertical, lower left at (x, y). */
inline Sketch rectangle(double x, double y, double w, double h) {
    Sketch s;
    s.entities = {line("line-1", x, y, x + w, y), line("line-2", x + w, y, x + w, y + h),
                  line("line-3", x + w, y + h, x, y + h), line("line-4", x, y + h, x, y)};
    for (int i = 1; i <= 4; ++i)
        rule(s, "coincident", {end("line-" + std::to_string(i)), start("line-" + std::to_string(i % 4 + 1))});
    rule(s, "horizontal", {whole("line-1")});
    rule(s, "vertical", {whole("line-2")});
    rule(s, "horizontal", {whole("line-3")});
    rule(s, "vertical", {whole("line-4")});
    return s;
}

/**
 * Block `k` of a chain: a triangle of three lines and seven points that its rules place, 10 entities and 16 rules. The
 * first block is locked; every other one hangs on the one before, with a coincident corner (no freedom left) or, when
 * `slides`, only level with it (one freedom left). Arithmetic: 3 lines and 7 points have 26 numbers; three coincident
 * corners, four midpoints and mirror images and the link take 2 each, horizontal, three lengths, `on` and `vertical`
 * take 1 each: 26, or 25 when the block slides.
 */
inline void add_triangle(Sketch &s, int k, bool slides) {
    const auto n = [&](const char *sort, int i) { return std::string(sort) + "-" + std::to_string(10 * k + i); };
    const double x = 30.0 * k;
    s.entities.insert(s.entities.end(),
                      {line(n("line", 1), x, 0, x + 30, 0), line(n("line", 2), x + 30, 0, x + 10, 20),
                       line(n("line", 3), x + 10, 20, x, 0), point(n("point", 4), x + 15, 0),
                       point(n("point", 5), x + 20, 10), point(n("point", 6), x + 5, 10),
                       point(n("point", 7), x + 27, 12), point(n("point", 8), x + 1, 1),
                       point(n("point", 9), x + 15, -10), point(n("point", 10), x + 20, 0)});
    for (int i = 1; i <= 3; ++i)
        rule(s, "coincident", {end(n("line", i)), start(n("line", i % 3 + 1))});
    rule(s, "horizontal", {whole(n("line", 1))});
    rule(s, "length", {whole(n("line", 1))}, 30);
    rule(s, "length", {whole(n("line", 2))}, std::sqrt(800.0));
    rule(s, "length", {whole(n("line", 3))}, std::sqrt(500.0));
    if (k == 0)
        hold(s, start(n("line", 1)));
    else
        rule(s, slides ? "horizontal" : "coincident",
             {end("line-" + std::to_string(10 * (k - 1) + 1)), start(n("line", 1))});
    for (int i = 1; i <= 3; ++i)
        rule(s, "midpoint", {whole(n("point", 3 + i)), whole(n("line", i))});
    rule(s, "symmetric", {whole(n("point", 7)), whole(n("point", 4)), whole(n("line", 2))});
    rule(s, "symmetric", {whole(n("point", 8)), whole(n("point", 5)), whole(n("line", 3))});
    rule(s, "symmetric", {whole(n("point", 9)), whole(n("point", 6)), whole(n("line", 1))});
    rule(s, "on", {whole(n("point", 10)), whole(n("line", 1))});
    rule(s, "vertical", {whole(n("point", 10)), whole(n("point", 5))});
}

/**
 * A rounded corner of 5 entities and 10 rules that keeps 4 freedoms: its place and the lengths of its straight sides.
 * Lines and arc 17 numbers, the centre point 2; four joints 8, horizontal and vertical 2, two tangents 2, the centre 2
 * and the radius 1.
 */
inline void add_rounded(Sketch &s, int k, double x, double y) {
    const auto n = [&](const char *sort, int i) { return std::string(sort) + "-" + std::to_string(1000 + 10 * k + i); };
    const double pi = std::numbers::pi;
    s.entities.insert(s.entities.end(),
                      {line(n("line", 1), x, y, x + 20, y), arc(n("arc", 2), x + 20, y + 5, 5, -pi / 2, 0),
                       line(n("line", 3), x + 25, y + 5, x + 25, y + 25), line(n("line", 4), x + 25, y + 25, x, y),
                       point(n("point", 5), x + 20, y + 5)});
    rule(s, "coincident", {end(n("line", 1)), start(n("arc", 2))});
    rule(s, "coincident", {end(n("arc", 2)), start(n("line", 3))});
    rule(s, "coincident", {end(n("line", 3)), start(n("line", 4))});
    rule(s, "coincident", {end(n("line", 4)), start(n("line", 1))});
    rule(s, "horizontal", {whole(n("line", 1))});
    rule(s, "vertical", {whole(n("line", 3))});
    rule(s, "tangent", {whole(n("line", 1)), whole(n("arc", 2))});
    rule(s, "tangent", {whole(n("arc", 2)), whole(n("line", 3))});
    rule(s, "coincident", {whole(n("point", 5)), center(n("arc", 2))});
    rule(s, "radius", {whole(n("arc", 2))}, 5);
}

/** A chain of triangle blocks; the first `sliding` links after the first block slide. */
inline Sketch chain(int blocks, int sliding) {
    Sketch s;
    for (int k = 0; k < blocks; ++k)
        add_triangle(s, k, k >= 1 && k <= sliding);
    return s;
}

/** `sketch-200` of R-SKT-004: 20 blocks, 200 entities, 320 rules, 12 freedoms (12 sliding links). */
inline Sketch sketch_200() { return chain(20, 12); }

/**
 * The bracket of R-SKT-001 TC-4, 40 entities: an L-shaped outline of six lines that its rules fully define, and 17 holes,
 * each a circle with a point at its centre, all as big as the first; every hole is a set distance from the outer corner
 * along x, and every second one along y too.
 */
inline Sketch bracket() {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 120, 0),  line("line-2", 120, 0, 120, 20), line("line-3", 120, 20, 20, 20),
                  line("line-4", 20, 20, 20, 80), line("line-5", 20, 80, 0, 80),   line("line-6", 0, 80, 0, 0)};
    for (int i = 1; i <= 6; ++i)
        rule(s, "coincident", {end("line-" + std::to_string(i)), start("line-" + std::to_string(i % 6 + 1))});
    for (int i : {1, 3, 5})
        rule(s, "horizontal", {whole("line-" + std::to_string(i))});
    for (int i : {2, 4, 6})
        rule(s, "vertical", {whole("line-" + std::to_string(i))});
    hold(s, start("line-1"));
    rule(s, "length", {whole("line-1")}, 120);
    rule(s, "length", {whole("line-2")}, 20);
    rule(s, "length", {whole("line-5")}, 20);
    rule(s, "length", {whole("line-6")}, 80);
    for (int i = 0; i < 17; ++i) {
        const auto c = "circle-" + std::to_string(7 + 2 * i), p = "point-" + std::to_string(8 + 2 * i);
        const bool along = i < 11;
        const double x = along ? 25.0 + 9 * i : 10, y = along ? 10 : 25.0 + 9 * (i - 11);
        s.entities.push_back(circle(c, x + 1, y - 1, 3.2));
        s.entities.push_back(point(p, x, y));
        rule(s, "coincident", {whole(p), center(c)});
        if (i == 0)
            rule(s, "radius", {whole(c)}, 3);
        else
            rule(s, "equal", {whole("circle-7"), whole(c)});
        rule(s, "horizontal_distance", {start("line-1"), whole(p)}, x);
        if (i % 2 == 0)
            rule(s, "vertical_distance", {start("line-1"), whole(p)}, y);
    }
    return s;
}

/** One of the twenty sketches of R-SKT-003 TC-3: from 5 to 200 entities, with arcs and closed shapes in every one. */
inline Sketch random_fixture(int k) {
    const int units = 1 + static_cast<int>(std::lround(39.0 * k / 19)); // of 5 entities
    const int triangles = (units - 1) / 2;
    Sketch s = chain(triangles, triangles);
    for (int r = 0; r < units - 2 * triangles; ++r)
        add_rounded(s, r, -60.0 - 40 * r, 10.0 * r);
    return s;
}

// --- measures, in mm and rad, worked out from the geometry alone

struct XY {
    double x, y;
};
inline XY operator-(XY a, XY b) { return {a.x - b.x, a.y - b.y}; }
inline double cross(XY a, XY b) { return a.x * b.y - a.y * b.x; }
inline double dot(XY a, XY b) { return a.x * b.x + a.y * b.y; }
inline double norm(XY a) { return std::hypot(a.x, a.y); }

inline const Entity &entity(const Sketch &s, const Ref &r) { return *s.find(r.entity); }

inline XY at(const Sketch &s, const Ref &r) {
    const auto p = sketch::position(s, r).value();
    return {p[0], p[1]};
}
inline XY line_start(const Entity &e) { return {e.numbers[0], e.numbers[1]}; }
inline XY line_end(const Entity &e) { return {e.numbers[2], e.numbers[3]}; }
inline XY direction(const Entity &e) { return line_end(e) - line_start(e); }
inline double distance_to_line(XY p, const Entity &l) {
    return std::abs(cross(direction(l), p - line_start(l))) / norm(direction(l));
}
inline double angle_between(XY a, XY b) { return std::atan2(cross(a, b), dot(a, b)); }

/** How far a rule is from being met; NaN for a rule that this does not measure. */
inline double miss(const Sketch &s, const Constraint &c) {
    const auto &r = c.refs;
    const auto kind = [&](std::size_t i) { return sketch::shape_of(s, r[i]).value(); };
    const auto is_point = [&](std::size_t i) { return kind(i) == sketch::Shape::point; };
    const auto radius = [&](std::size_t i) { return entity(s, r[i]).numbers[2]; };
    const auto centre = [&](std::size_t i) { return XY{entity(s, r[i]).numbers[0], entity(s, r[i]).numbers[1]}; };
    const double v = c.value.value_or(0);
    if (c.type == "coincident")
        return norm(at(s, r[0]) - at(s, r[1]));
    if (c.type == "horizontal" || c.type == "vertical") {
        const XY d = r.size() == 1 ? direction(entity(s, r[0])) : at(s, r[1]) - at(s, r[0]);
        return std::abs(c.type == "horizontal" ? d.y : d.x);
    }
    if (c.type == "parallel")
        return std::abs(std::asin(cross(direction(entity(s, r[0])), direction(entity(s, r[1]))) /
                                  norm(direction(entity(s, r[0]))) / norm(direction(entity(s, r[1])))));
    if (c.type == "perpendicular")
        return std::abs(std::asin(dot(direction(entity(s, r[0])), direction(entity(s, r[1]))) /
                                  norm(direction(entity(s, r[0]))) / norm(direction(entity(s, r[1])))));
    if (c.type == "tangent") {
        if (kind(0) == sketch::Shape::line)
            return std::abs(distance_to_line(centre(1), entity(s, r[0])) - radius(1));
        if (kind(1) == sketch::Shape::line)
            return std::abs(distance_to_line(centre(0), entity(s, r[1])) - radius(0));
        const double d = norm(centre(0) - centre(1));
        return std::min(std::abs(d - radius(0) - radius(1)), std::abs(d - std::abs(radius(0) - radius(1))));
    }
    if (c.type == "equal")
        return kind(0) == sketch::Shape::line
                   ? std::abs(norm(direction(entity(s, r[0]))) - norm(direction(entity(s, r[1]))))
                   : std::abs(radius(0) - radius(1));
    if (c.type == "symmetric") { // read as the solver reads it: points first, then the line, then the round shapes
        auto q = r;
        std::stable_sort(q.begin(), q.end(), [&](const auto &a, const auto &b) { return *sketch::shape_of(s, a) < *sketch::shape_of(s, b); });
        const auto point = [&](std::size_t i) { return sketch::shape_of(s, q[i]).value() == sketch::Shape::point; };
        if (point(2)) {
            const XY a = at(s, q[0]), b = at(s, q[1]);
            return norm(XY{(a.x + b.x) / 2, (a.y + b.y) / 2} - at(s, q[2]));
        }
        if (point(0)) {
            const auto &l = entity(s, q[2]);
            const XY a = at(s, q[0]), b = at(s, q[1]), mid{(a.x + b.x) / 2, (a.y + b.y) / 2};
            return std::max(distance_to_line(mid, l), std::abs(dot(b - a, direction(l))) / norm(direction(l)));
        }
        const auto &l = entity(s, q[0]), &a = entity(s, q[1]), &b = entity(s, q[2]);
        const XY m{a.numbers[0], a.numbers[1]}, n{b.numbers[0], b.numbers[1]}, mid{(m.x + n.x) / 2, (m.y + n.y) / 2};
        const double size = a.kind == Kind::ellipse ? std::abs(a.numbers[4] - b.numbers[4]) : std::abs(a.numbers[2] - b.numbers[2]);
        return std::max({distance_to_line(mid, l), std::abs(dot(n - m, direction(l))) / norm(direction(l)), size});
    }
    if (c.type == "midpoint") {
        const auto &l = entity(s, r[1]);
        const XY m{(l.numbers[0] + l.numbers[2]) / 2, (l.numbers[1] + l.numbers[3]) / 2};
        return norm(at(s, r[0]) - m);
    }
    if (c.type == "concentric")
        return norm(centre(0) - centre(1));
    if (c.type == "collinear")
        return std::max(distance_to_line(line_start(entity(s, r[1])), entity(s, r[0])),
                        distance_to_line(line_end(entity(s, r[1])), entity(s, r[0])));
    if (c.type == "on") {
        const XY p = at(s, r[0]);
        switch (kind(1)) {
        case sketch::Shape::line:
            return distance_to_line(p, entity(s, r[1]));
        case sketch::Shape::ellipse: {
            const auto &e = entity(s, r[1]).numbers;
            const XY m{e[0], e[1]}, f{e[2], e[3]}, g{2 * e[0] - e[2], 2 * e[1] - e[3]};
            const double a = std::hypot(e[4], norm(f - m));
            return std::abs(norm(p - f) + norm(p - g) - 2 * a);
        }
        default:
            return std::abs(norm(p - centre(1)) - radius(1));
        }
    }
    if (c.type == "lock") {
        const auto now = sketch::lockable(s, r[0]).value();
        double worst = 0;
        for (std::size_t i = 0; i < now.size(); ++i)
            worst = std::max(worst, std::abs(now[i] - c.locked[i]));
        return worst;
    }
    if (c.type == "length")
        return std::abs(norm(direction(entity(s, r[0]))) - v);
    if (c.type == "horizontal_distance" || c.type == "vertical_distance") { // one point is measured from the origin
        const XY d = r.size() == 1 ? (is_point(0) ? at(s, r[0]) : direction(entity(s, r[0]))) : at(s, r[1]) - at(s, r[0]);
        return std::abs((c.type == "horizontal_distance" ? d.x : d.y) - v);
    }
    if (c.type == "distance") {
        const std::size_t p = is_point(0) ? 0 : 1, o = 1 - p;
        if (is_point(o))
            return std::abs(norm(at(s, r[0]) - at(s, r[1])) - v);
        if (kind(o) == sketch::Shape::line)
            return std::abs(distance_to_line(at(s, r[p]), entity(s, r[o])) - v);
        return std::abs(std::abs(norm(at(s, r[p]) - centre(o)) - radius(o)) - v);
    }
    if (c.type == "radius")
        return std::abs(radius(0) - v);
    if (c.type == "diameter")
        return std::abs(2 * radius(0) - v);
    if (c.type == "turning_diameter")
        return std::abs(2 * distance_to_line(at(s, r[0]), entity(s, r[1])) - v);
    if (c.type == "overall_length")
        return std::abs(norm(centre(0) - centre(1)) + radius(0) + radius(1) - v);
    if (c.type == "minor_diameter")
        return std::abs(2 * entity(s, r[0]).numbers[4] - v);
    if (c.type == "major_diameter") {
        const auto &e = entity(s, r[0]).numbers;
        return std::abs(2 * std::hypot(e[4], e[2] - e[0], e[3] - e[1]) - v);
    }
    if (c.type == "angle" && is_point(0)) { // the way from the first point to the second
        const XY d = at(s, r[1]) - at(s, r[0]);
        return std::abs(std::remainder(std::atan2(d.y, d.x) - v, 2 * std::numbers::pi));
    }
    if (c.type == "angle" && r.size() == 2)
        return std::abs(std::remainder(
            angle_between(direction(entity(s, r[0])), direction(entity(s, r[1]))) - v + (c.turned % 3 ? std::numbers::pi : 0), 2 * std::numbers::pi));
    return std::nan("");
}

/** The worst miss of all driving rules. */
inline double worst_miss(const Sketch &s) {
    double worst = 0;
    for (const auto &c : s.constraints)
        if (c.driving)
            worst = std::max(worst, miss(s, c));
    return worst;
}

} // namespace fixtures
