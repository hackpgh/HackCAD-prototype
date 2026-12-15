// Splines: R-SKT-012 TC-1 to TC-3, and what encloses and refers to one.
#include "core/sketch/edit.h"
#include "core/sketch/regions.h"
#include "core/sketch/spline.h"
#include "sketch_drawing.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <variant>
#include <vector>

namespace {

using namespace fixtures;
using sketch::Vec;

const std::vector<Vec> FOUR{{0, 0}, {20, 15}, {45, 10}, {70, 30}};

const Entity &spline_of(const Sketch &s) {
    return *std::find_if(s.entities.begin(), s.entities.end(), [](const Entity &e) { return e.kind == Kind::spline; });
}
Vec place(const Sketch &s, const std::string &point) {
    const auto p = at(s, whole(point));
    return {p.x, p.y};
}
sketch::Edited done(const sketch::Edit &edit) {
    if (const auto *refused = std::get_if<sketch::Refused>(&edit)) {
        ADD_FAILURE() << refused->why;
        return {};
    }
    const auto &made = std::get<sketch::Edited>(edit);
    EXPECT_FALSE(sketch::problem(made.sketch)) << *sketch::problem(made.sketch);
    return made;
}
std::string why(const sketch::Edit &edit) {
    const auto *refused = std::get_if<sketch::Refused>(&edit);
    return refused ? refused->why : "";
}
/** The signed curvature of a spline's piece at t, from positions alone. */
double bend(const sketch::Curve &c, double t, double step) {
    const auto a = c.at(t - step), b = c.at(t), d = c.at(t + step);
    const auto first = (d - a) * (1 / (2 * step)), second = (d - b * 2 + a) * (1 / (step * step));
    return sketch::cross(first, second) / std::pow(sketch::length(first), 3);
}

} // namespace

// R-SKT-012 TC-1, R-SKT-012.C1, R-SKT-012.C2
TEST(sketch_spline, passes_through_its_points_with_one_curvature) {
    const auto made = drawn({}, plain("spline", FOUR)).sketch;
    const auto curves = sketch::curves_of(made, spline_of(made));
    ASSERT_EQ(curves.size(), 3u);
    std::vector<double> nearest(FOUR.size(), 1e9);
    for (int i = 0; i <= 1000; ++i) {
        // 1000 places, and the ends of the pieces among them
        const double all = 3.0 * i / 1000;
        for (std::size_t piece = 0; piece < 3; ++piece) {
            const double t = std::clamp(all - static_cast<double>(piece), 0.0, 1.0);
            const auto &c = curves[piece];
            const auto p = c.at(c.from + t * (c.to - c.from));
            for (std::size_t k = 0; k < FOUR.size(); ++k)
                nearest[k] = std::min(nearest[k], sketch::length(p - FOUR[k]));
        }
    }
    for (const double miss : nearest)
        EXPECT_LE(miss, 1e-6);
    for (std::size_t i = 0; i + 1 < curves.size(); ++i) {
        // A cubic's second difference is exact; the step only has to be small for the slope.
        const double before = bend(curves[i], curves[i].to, 1e-4), after = bend(curves[i + 1], curves[i + 1].from, 1e-4);
        EXPECT_NEAR(before, after, 1e-6);
        EXPECT_GT(std::abs(before), 1e-4) << "it bends there";
        const auto in = sketch::unit(curves[i].towards(curves[i].to)), out = sketch::unit(curves[i + 1].towards(curves[i + 1].from));
        EXPECT_NEAR(in.x, out.x, 1e-9);
        EXPECT_NEAR(in.y, out.y, 1e-9);
    }
}

// R-SKT-012 TC-2, R-SKT-012.C3
TEST(sketch_spline, stays_tangent_to_a_line_at_its_end) {
    Sketch s;
    s.entities = {line("line-1", -30, 0, 0, 0)};
    rule(s, "horizontal", {whole("line-1")});
    hold(s, end("line-1"));
    auto made = drawn(s, plain("spline", FOUR)).sketch;
    const auto spline = spline_of(made);
    if (!std::any_of(made.constraints.begin(), made.constraints.end(), [](const auto &c) { return c.type == "coincident"; }))
        rule(made, "coincident", {end("line-1"), whole(spline.through[0])});
    rule(made, "tangent", {whole("line-1"), whole(spline.id)});
    ASSERT_FALSE(sketch::problem(made)) << *sketch::problem(made);
    sketch::Drag drag(made, whole(spline.through[1]));
    const auto moved = drag.to(10, 25);
    ASSERT_EQ(moved.status, sketch::Status::solved) << moved.reason;
    EXPECT_NEAR(place(moved.sketch, spline.through[1]).x, 10, 1e-6);
    EXPECT_NEAR(place(moved.sketch, spline.through[1]).y, 25, 1e-6);
    const auto first = sketch::curves_of(moved.sketch, spline_of(moved.sketch)).front();
    const auto way = first.towards(first.from);
    EXPECT_NEAR(std::atan2(way.y, way.x), 0, 1e-6);
}

// R-SKT-012 TC-3, R-SKT-012.C4
TEST(sketch_spline, gains_and_loses_points_down_to_two) {
    auto now = drawn({}, plain("spline", FOUR)).sketch;
    const auto id = spline_of(now).id;
    EXPECT_EQ(spline_of(now).through.size(), 4u);
    now = done(sketch::edit(now, {"add_point", {id}, {{32, 14}}, {}, 5})).sketch;
    ASSERT_EQ(spline_of(now).through.size(), 5u);
    const auto between = place(now, spline_of(now).through[2]);
    EXPECT_GT(between.x, 20);
    EXPECT_LT(between.x, 45);
    for (const std::size_t left : {4u, 3u, 2u}) {
        const auto gone = spline_of(now).through[1];
        now = done(sketch::edit(now, {"remove_point", {gone}, {}, {}, 0})).sketch;
        EXPECT_EQ(spline_of(now).through.size(), left);
        EXPECT_FALSE(now.find(gone)) << "the point itself goes too";
    }
    EXPECT_EQ(why(sketch::edit(now, {"remove_point", {spline_of(now).through[0]}, {}, {}, 0})), "A spline needs at least two points");
    EXPECT_EQ(why(sketch::edit(now, {"remove_point", {id}, {}, {}, 0})), "Select a point of a spline to take it away");
}

// R-SKT-012.C2: a point takes a dimension like any other.
TEST(sketch_spline, its_points_take_dimensions) {
    auto made = drawn({}, plain("spline", FOUR)).sketch;
    const auto through = spline_of(made).through;
    rule(made, "horizontal_distance", {whole(through[0]), whole(through[1])}, 24);
    const auto solved = sketch::solve(made);
    ASSERT_EQ(solved.status, sketch::Status::solved) << solved.reason;
    const auto a = place(solved.sketch, through[0]), b = place(solved.sketch, through[1]);
    EXPECT_NEAR(b.x - a.x, 24, 1e-6);
    const auto curves = sketch::curves_of(solved.sketch, spline_of(solved.sketch));
    EXPECT_NEAR(sketch::length(curves[0].at(curves[0].to) - b), 0, 1e-9);
}

// R-SKT-012.C1: the last point on the first one closes it, as smooth there as anywhere, and it encloses a region.
TEST(sketch_spline, closes_on_its_first_point) {
    const auto made = drawn({}, plain("spline", {{10, 0}, {0, 10}, {-10, 0}, {0, -10}, {10, 0}})).sketch;
    const auto &spline = spline_of(made);
    ASSERT_EQ(spline.through.size(), 5u);
    EXPECT_EQ(spline.through.front(), spline.through.back());
    const auto curves = sketch::curves_of(made, spline);
    EXPECT_NEAR(bend(curves.back(), curves.back().to, 1e-4), bend(curves.front(), curves.front().from, 1e-4), 1e-6);
    const auto found = sketch::regions(made);
    ASSERT_EQ(found.list.size(), 1u);
    EXPECT_EQ(found.list[0].name, spline.id);
    EXPECT_GT(found.list[0].area, 290); // a circle of 10 mm has 314
    EXPECT_LT(found.list[0].area, 330);
}

// R-SKT-011 with R-SKT-012: a spline across a rectangle divides it.
TEST(sketch_spline, divides_a_region) {
    const auto made = drawn(rectangle(0, 0, 40, 20), plain("spline", {{-5, 5}, {10, 14}, {30, 6}, {45, 15}})).sketch;
    const auto found = sketch::regions(made);
    ASSERT_EQ(found.list.size(), 2u);
    EXPECT_NEAR(found.list[0].area + found.list[1].area, 800, 1e-6);
}

// C1: one point is no spline.
TEST(sketch_spline, needs_two_points) {
    EXPECT_NE(refusal({}, plain("spline", {{0, 0}})), "");
    EXPECT_NE(refusal({}, plain("spline", {{0, 0}, {0, 0}})), "");
}
