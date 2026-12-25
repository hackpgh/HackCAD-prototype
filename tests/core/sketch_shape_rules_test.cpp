// Rules chosen for a shape that has none (R-LIB-018 C5 to C7), and choosing those of a list that say nothing twice.
#include "core/sketch/shape_rules.h"
#include "core/sketch/solver.h"
#include "core/sketch/spline.h"
#include "sketch_fixtures.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

namespace {

using namespace fixtures;

long count(const Sketch &s, const std::string &type) {
    return std::count_if(s.constraints.begin(), s.constraints.end(), [&](const auto &rule) { return rule.type == type; });
}

// Its rules hold where it was drawn, none says what others say, and it has this many freedoms.
void expect_held(const Sketch &s, int freedoms) {
    ASSERT_EQ(sketch::problem(s), std::nullopt);
    const auto analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.freedoms, freedoms);
    EXPECT_TRUE(analysis.redundant.empty());
    EXPECT_TRUE(analysis.conflicting.empty());
    EXPECT_TRUE(sketch::unmet(s).empty());
}

} // namespace

// C5, C6: a slot at an angle gets ends that meet, tangents and two sizes.
TEST(shape_rules, a_slot_is_held_by_tangents_and_sizes) {
    const double turn = 0.3, c = std::cos(turn), s = std::sin(turn);
    const auto at = [&](double x, double y) { return XY{x * c - y * s, x * s + y * c}; };
    const auto a = at(-10, -4), b = at(10, -4), d = at(10, 4), e = at(-10, 4), right = at(10, 0), left = at(-10, 0);
    const double quarter = std::numbers::pi / 2;
    Sketch slot;
    slot.entities = {line("line-1", a.x, a.y, b.x, b.y), arc("arc-2", right.x, right.y, 4, turn - quarter, turn + quarter),
                     line("line-3", d.x, d.y, e.x, e.y), arc("arc-4", left.x, left.y, 4, turn + quarter, turn + 3 * quarter),
                     point("point-5", 0, 0)};
    const auto held = sketch::held_shape(slot, whole("point-5"));
    ASSERT_TRUE(held);
    EXPECT_FALSE(held->as_one);
    expect_held(held->sketch, 3);
    EXPECT_EQ(count(held->sketch, "coincident"), 4);
    EXPECT_GE(count(held->sketch, "tangent"), 2);
    EXPECT_EQ(count(held->sketch, "horizontal"), 0);
}

// C6: circles about one centre look the same however they are turned: two freedoms, and no rule for an angle that nobody sees.
TEST(shape_rules, circles_about_one_centre_keep_only_their_place_free) {
    Sketch rings;
    rings.entities = {circle("circle-1", 0, 0, 5), circle("circle-2", 0, 0, 8)};
    const auto held = sketch::held_shape(rings, center("circle-1"));
    ASSERT_TRUE(held);
    EXPECT_FALSE(held->as_one);
    expect_held(held->sketch, 2);
    EXPECT_EQ(count(held->sketch, "concentric"), 1);
    EXPECT_EQ(count(held->sketch, "diameter"), 2);
}

// C7: an ellipse has its two diameters and does not turn within the shape; the shape says that it is held together.
TEST(shape_rules, an_ellipse_is_held_as_one) {
    Sketch s;
    s.entities = {ellipse("ellipse-1", 0, 0, 6, 0, 8), line("line-2", -20, -15, 20, -15), line("line-3", 20, -15, 0, 25), line("line-4", 0, 25, -20, -15)};
    const auto held = sketch::held_shape(s, center("ellipse-1"));
    ASSERT_TRUE(held);
    EXPECT_TRUE(held->as_one);
    expect_held(held->sketch, 3);
    EXPECT_EQ(count(held->sketch, "major_diameter"), 1);
    EXPECT_EQ(count(held->sketch, "minor_diameter"), 1);
    sketch::Drag drag(held->sketch, center("ellipse-1"));
    const auto moved = drag.to(30, 5);
    ASSERT_EQ(moved.status, sketch::Status::solved);
    const auto &round = *moved.sketch.find("ellipse-1");
    EXPECT_NEAR(round.numbers[4], 8, 1e-6);
    EXPECT_NEAR(std::hypot(round.numbers[2] - round.numbers[0], round.numbers[3] - round.numbers[1]), 6, 1e-6);
}

// The first of rules that say the same stays, and it stops when enough is held.
TEST(shape_rules, independent_keeps_what_says_something_new) {
    auto s = rectangle(0, 0, 40, 20);
    rule(s, "length", {whole("line-1")}, 40);
    rule(s, "length", {whole("line-3")}, 40); // follows from the first
    rule(s, "length", {whole("line-2")}, 20);
    const auto kept = sketch::independent(s);
    EXPECT_EQ(kept.size(), 10U);
    EXPECT_EQ(std::count(kept.begin(), kept.end(), "c-10"), 0);
    EXPECT_EQ(std::count(kept.begin(), kept.end(), "c-11"), 1);
    const auto fewer = sketch::independent(s, 3);
    EXPECT_EQ(std::count(fewer.begin(), fewer.end(), "c-11"), 0) << "the first length leaves three";
    EXPECT_EQ(fewer.size(), 9U);
}
