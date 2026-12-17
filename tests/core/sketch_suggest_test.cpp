// The rules that come with a shape while it is drawn (R-SKT-010), without a window.
#include "core/sketch/spline.h"
#include "core/sketch/suggest.h"
#include "sketch_drawing.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <variant>
#include <utility>
#include <vector>

using namespace fixtures;

namespace {

/** A place at an angle in degrees and a distance from another. */
sketch::Vec away(sketch::Vec from, double degrees, double by) {
    const double angle = degrees * std::numbers::pi / 180;
    return {from.x + by * std::cos(angle), from.y + by * std::sin(angle)};
}
double degrees_of(const Entity &l) {
    return std::atan2(direction(l).y, direction(l).x) * 180 / std::numbers::pi;
}

} // namespace

// R-SKT-010 TC-1 and TC-2, without the window.
TEST(SketchSuggest, a_line_nearly_level_or_upright_is_made_so) {
    const sketch::Vec from{100, 100};
    const auto level = drawn({}, helped("line", {from, away(from, 2.9, 60)}));
    EXPECT_EQ(added(level), Types{"horizontal"});
    EXPECT_NEAR(at(level.sketch, end("line-1")).y, 100, 1e-6);
    EXPECT_NEAR(level.rules[0].at.x, 130, 0.1);
    EXPECT_EQ(added(drawn({}, helped("line", {from, away(from, 180 - 2.9, 60)}))), Types{"horizontal"});
    EXPECT_EQ(added(drawn({}, helped("line", {from, away(from, -92.9, 60)}))), Types{"vertical"});
    const auto kept = drawn({}, helped("line", {from, away(from, 3.1, 60)}));
    EXPECT_TRUE(kept.rules.empty());
    EXPECT_NEAR(degrees_of(*kept.sketch.find("line-1")), 3.1, 1e-9);
    const auto plainly = drawn({}, plain("line", {from, away(from, 1, 60)}));
    EXPECT_TRUE(plainly.sketch.constraints.empty());
    EXPECT_NEAR(degrees_of(*plainly.sketch.find("line-1")), 1, 1e-9);
    const auto typed = drawn({}, helped("line", {from, away(from, 2.9, 60)}, {80}));
    EXPECT_EQ(added(typed), Types{"horizontal"});
    EXPECT_NEAR(at(typed.sketch, end("line-1")).x, 180, 1e-6);
}

// R-SKT-010 TC-3.
TEST(SketchSuggest, a_point_prefers_an_end_to_the_middle_to_the_curve) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 40, 0)};
    const sketch::Vec from{60, 50};
    const auto to = [&](sketch::Vec end) { return drawn(s, helped("line", {from, end})); };
    const auto joined = to({40.5, 0.3});
    EXPECT_EQ(added(joined), Types{"coincident"});
    EXPECT_EQ(joined.rules[0].rule.refs[1], end("line-1"));
    EXPECT_EQ(added(to({20.4, 0.2})), Types{"midpoint"});
    const auto on = to({10, 0.5});
    EXPECT_EQ(added(on), Types{"on"});
    EXPECT_NEAR(at(on.sketch, end("line-2")).y, 0, 1e-6);
    EXPECT_TRUE(to({10, 1}).rules.empty());
    EXPECT_TRUE(to({41, 0.3}).rules.empty()); // past the end: not on the line
    EXPECT_EQ(s.entities[0].numbers, joined.sketch.entities[0].numbers);
}

TEST(SketchSuggest, the_origin_takes_a_point_that_no_other_point_does) {
    const auto first = drawn({}, helped("line", {{0.3, -0.2}, {20, 30}}));
    EXPECT_EQ(added(first), Types{"lock"});
    EXPECT_NEAR(at(first.sketch, start("line-1")).x, 0, 1e-9);
    EXPECT_EQ(added(drawn(first.sketch, helped("line", {{30, 30}, {0.3, 0.1}}))), Types{"coincident"});
}

TEST(SketchSuggest, circles_and_arcs_go_through_points) {
    Sketch s;
    s.entities = {point("point-1", 30, 0)};
    const auto circle = drawn(s, helped("circle", {{10, 10}, {29.5, 0.2}}));
    EXPECT_EQ(added(circle), Types{"on"});
    const auto arc = drawn(s, helped("arc", {{10, 10}, {29.6, 0.1}, {30, 30}}));
    EXPECT_EQ(added(arc), Types{"on"});
    EXPECT_EQ(added(drawn(s, helped("circle", {{30.2, 0.1}, {40, 10}}))), Types{"coincident"});
}

// R-SKT-010 TC-4.
TEST(SketchSuggest, an_arc_is_tangent_and_a_line_square_to_the_line_it_starts_on) {
    Sketch s;
    const sketch::Vec corner = away({100, 100}, 30, 50);
    s.entities = {line("line-1", 100, 100, corner.x, corner.y)};
    // An arc that leaves at 31 degrees, through points of a circle of 40 mm on its left.
    const auto middle = away(corner, 121, 40);
    const auto arc = drawn(s, helped("arc", {corner, away(middle, 331, 40), away(middle, 371, 40)}));
    EXPECT_EQ(added(arc), (Types{"coincident", "tangent"}));
    const auto off = away(corner, 125, 40); // at 35 degrees
    EXPECT_EQ(added(drawn(s, helped("arc", {corner, away(off, 335, 40), away(off, 375, 40)}))), Types{"coincident"});

    const auto square = drawn(s, helped("line", {corner, away(corner, 119, 30)}));
    EXPECT_EQ(added(square), (Types{"coincident", "perpendicular"}));
    EXPECT_NEAR(degrees_of(*square.sketch.find("line-2")), 120, 1e-6);
    const auto along = drawn(s, helped("line", {corner, away(corner, 31, 30)}));
    EXPECT_EQ(added(along), (Types{"coincident", "parallel"}));
    EXPECT_EQ(added(drawn(s, helped("line", {away(corner, 119, 30), corner}))), (Types{"coincident", "perpendicular"}));
    EXPECT_EQ(added(drawn(s, helped("line", {corner, away(corner, 116, 30)}))), Types{"coincident"});
}

// R-SKT-010 TC-5.
TEST(SketchSuggest, nothing_is_proposed_twice_or_against_the_others) {
    Sketch s;
    s.entities = {line("line-1", 100, 100, 140, 100)};
    rule(s, "horizontal", {whole("line-1")});
    const auto second = drawn(s, helped("line", {{140, 100}, away({140, 100}, 1, 40)}));
    EXPECT_EQ(added(second), (Types{"coincident", "horizontal"}));

    const auto distant = away({100, 200}, 1, 50);
    Sketch locked;
    locked.entities = {point("point-1", 100, 200), point("point-2", distant.x, distant.y)};
    hold(locked, whole("point-1"));
    hold(locked, whole("point-2"));
    EXPECT_EQ(added(drawn(locked, helped("line", {{100, 200}, distant}))), (Types{"coincident", "coincident"}));
    locked.entities[1].numbers[1] = 200; // level already
    locked.constraints[1].locked[1] = 200;
    EXPECT_EQ(added(drawn(locked, helped("line", {{100, 200}, {distant.x, 200}}))), (Types{"coincident", "coincident"}));
}

// R-SKT-010 C6: with Alt a chain still holds together, and the geometry stays as it is drawn.
TEST(SketchSuggest, without_them_only_the_joins_are_added) {
    Sketch s;
    s.entities = {line("line-1", 100, 100, 140, 100)};
    auto request = plain("line", {{0, 0}, {140.1, 130}});
    request.from = end("line-1");
    const auto next = drawn(s, request);
    EXPECT_EQ(added(next), Types{"coincident"});
    EXPECT_NEAR(at(next.sketch, end("line-2")).x, 140.1, 1e-9);
    const auto box = drawn(s, plain("rectangle", {{140.1, 100.1}, {160, 130}}));
    EXPECT_TRUE(box.rules.empty());
    EXPECT_EQ(box.sketch.constraints.size(), 8u);
}

// R-SKT-010 TC-10
TEST(SketchSuggest, a_typed_size_is_not_pulled_to_a_point) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 40, 0)};
    const std::vector<sketch::Vec> points{{0, 30}, {39.9, 0.1}};
    EXPECT_EQ(added(drawn(s, helped("line", points))), Types{"coincident"});
    const auto typed = drawn(s, helped("line", points, {49.8}));
    EXPECT_TRUE(typed.rules.empty());
    const auto &made = typed.sketch.find("line-2")->numbers;
    EXPECT_NEAR(std::hypot(made[2] - made[0], made[3] - made[1]), 49.8, 1e-6);
    ASSERT_EQ(typed.sketch.constraints.size(), 1u);
    EXPECT_EQ(typed.sketch.constraints[0].type, "length");
}

// The last side of a four-sided outline by hand: what was there gives way a little, so that all sides are level or upright.
TEST(SketchSuggest, the_last_side_closes_the_outline) {
    auto s = drawn({}, helped("line", {{100, 100}, {160, 100.5}})).sketch;
    const auto next = [&](sketch::Vec to) {
        auto request = helped("line", {{0, 0}, to});
        request.from = end("line-" + std::to_string(s.entities.size()));
        auto made = drawn(s, request);
        s = made.sketch;
        return added(made);
    };
    EXPECT_EQ(next({160.4, 140}), (Types{"coincident", "vertical"}));
    EXPECT_EQ(next({100.9, 140.3}), (Types{"coincident", "horizontal"}));
    EXPECT_EQ(next({100.3, 100.2}), (Types{"coincident", "coincident", "vertical"}));
    EXPECT_EQ(sketch::analyse(s).freedoms, 4);
}

// A shape is joined to a large sketch as fast as to a small one, because only what hangs together is solved.
TEST(SketchSuggest, an_unsolvable_corner_elsewhere_does_not_matter) {
    Sketch s;
    s.entities = {line("line-1", 0, 50, 40, 50)};
    rule(s, "length", {whole("line-1")}, 10);
    rule(s, "length", {whole("line-1")}, 20);
    auto result = sketch::draw(s, helped("line", {{100, 100}, {140, 100}}));
    ASSERT_TRUE(std::holds_alternative<sketch::Drawn>(result));
    EXPECT_EQ(added(std::get<sketch::Drawn>(result)), Types{"horizontal"});
    // Joined to it the line stays, without any move of what cannot be solved.
    result = sketch::draw(s, helped("line", {{40, 50}, {60, 90}}));
    ASSERT_TRUE(std::holds_alternative<sketch::Drawn>(result));
    EXPECT_EQ(std::get<sketch::Drawn>(result).sketch.entities[0].numbers, s.entities[0].numbers);
}

// R-SKT-012 TC-8, R-SKT-012.C8: a spline that leaves the end of a line within 3 degrees of its direction becomes tangent to it.
TEST(SketchSuggest, a_spline_leaving_a_line_within_three_degrees_becomes_tangent) {
    Sketch s;
    s.entities = {line("line-1", -30, 0, 0, 0)}; // ends at (0,0), along the X axis
    for (const auto [off, tangent] : {std::pair{2.0, true}, std::pair{5.0, false}}) {
        // Three points on a ray, so that the spline is straight and leaves exactly `off` degrees from the line.
        // Not through `drawn`: the fixture measures a tangent rule by the centre and radius of a circle, which a spline has none of.
        auto result = sketch::draw(s, helped("spline", {{0, 0}, away({0, 0}, off, 40), away({0, 0}, off, 80)}));
        ASSERT_TRUE(std::holds_alternative<sketch::Drawn>(result)) << std::get<std::string>(result);
        const auto made = std::get<sketch::Drawn>(std::move(result));
        const auto analysis = sketch::analyse(made.sketch);
        EXPECT_TRUE(analysis.conflicting.empty() && analysis.redundant.empty());
        // The points lie `off` degrees from the line; with the rule the curve itself is bent to leave along the line.
        const auto &first = *made.sketch.find("point-2"), &second = *made.sketch.find("point-3");
        EXPECT_NEAR(std::atan2(second.numbers[1] - first.numbers[1], second.numbers[0] - first.numbers[0]) * 180 / std::numbers::pi, off, 1e-6);
        const auto tangents = std::count_if(made.sketch.constraints.begin(), made.sketch.constraints.end(), [](const auto &c) {
            return c.type == "tangent";
        });
        EXPECT_EQ(tangents, tangent ? 1 : 0) << off << " degrees off: " << ::testing::PrintToString(added(made));
        if (tangent) {
            EXPECT_EQ(added(made), (Types{"coincident", "tangent"}));
        } else {
            EXPECT_EQ(added(made), Types{"coincident"});
        }
    }
}
