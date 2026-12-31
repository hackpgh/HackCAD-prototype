// Carving and engraving with a pointed bit: never outside the drawing, never too deep, never a fast move through material.
#include "core/cam/pen.h"
#include "core/cam/v_cut.h"
#include "milled.h"
#include "random_shapes.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace core::cam;
using core::cutting::Point;
using random_shapes::circle;
using random_shapes::island;
using random_shapes::polygon;
using random_shapes::rectangle;
using random_shapes::Source;

namespace {

const std::function<bool()> never = [] { return false; };

Cone pointed(double angle, double radius = 6, double tip = 0) { return {.angle = angle, .tip = tip, .radius = radius}; }

/** How far the cut reaches over the edge of the drawing at the surface; below 0 when it stays inside. */
double outside(const Space &shape, const Path &path, const Cone &cone, double surface) {
    double worst = -1e300;
    milled::walk(path, 0.05, [&](const Move &, Point p, double z) {
        if (z < surface - 1e-6)
            worst = std::max(worst, cone.tip + (surface - z) * cone.slope() - (shape.holds(p) ? 1 : -1) * shape.nearest(p).distance);
    });
    return worst;
}

double lowest(const Path &path) {
    double z = 1e300;
    for (const auto &move : path.moves)
        z = std::min(z, move.z);
    return z;
}

milled::Blank blank_for(const Space &shape, double top, double cell) {
    core::cutting::Box box;
    for (const auto &ring : shape.rings())
        box.add(box_of(ring));
    milled::Blank blank(box.low - Point{3, 3}, box.high + Point{3, 3}, top);
    if (cell != blank.cell) {
        blank.cell = cell;
        blank.wide = static_cast<int>((box.width() + 6) / cell) + 1;
        blank.high = static_cast<int>((box.height() + 6) / cell) + 1;
        blank.heights.assign(static_cast<std::size_t>(blank.wide * blank.high), top);
    }
    return blank;
}

/** A small area like a letter: a random shape made smaller. */
Space small_shape(unsigned seed, double by) {
    auto rings = random_shapes::area(seed);
    for (auto &ring : rings)
        for (auto &piece : ring) {
            piece.from = piece.from * by, piece.to = piece.to * by, piece.centre = piece.centre * by;
            piece.radius *= by;
        }
    return Space(std::move(rings));
}

} // namespace

// tests: R-CAM-014/TC-1
TEST(engraving, lines_as_wide_as_drawn) {
    // An L of lines, each 0.508 mm wide.
    const double w = 0.508;
    const Space shape({polygon({{0, 0}, {30, 0}, {30, 20}, {30 - w, 20}, {30 - w, w}, {0, w}})});
    ASSERT_NEAR(line_width(shape).value_or(0), w, 0.002);
    const auto path = engrave(shape, pointed(60, 3.175), {.top = 0, .surface = 0, .deepest = -2, .per_pass = 1}, w, never);
    ASSERT_EQ(path.problem, "");
    EXPECT_NEAR(-lowest(path), 0.440, 0.005);
    // Once it is down it stays at that depth, all along both lines.
    std::vector<Point> at;
    bool down = false;
    milled::walk(path, 0.1, [&](const Move &move, Point p, double z) {
        down = down || z < -0.4399;
        if (down && move.motion == Motion::cut && z < 0) {
            EXPECT_NEAR(-z, 0.440, 0.005) << p.x << ", " << p.y;
            at.push_back(p);
        }
    });
    for (const Point wanted : {Point{0.3, w / 2}, Point{15, w / 2}, Point{30 - w / 2, 10}, Point{30 - w / 2, 19.7}})
        EXPECT_TRUE(std::ranges::any_of(at, [&](Point p) { return apart(p, wanted) < 0.1; })) << wanted.x << ", " << wanted.y;
}

// tests: R-CAM-014/TC-4
TEST(engraving, line_narrower_than_the_tip) {
    const Space shape({rectangle({0, 0}, {20, 0.1})});
    const auto path = engrave(shape, pointed(60, 3.175, 0.1), {.top = 0, .surface = 0, .deepest = -2, .per_pass = 1}, 0.1, never);
    ASSERT_EQ(path.problem, "");
    ASSERT_FALSE(path.thin.empty());
    EXPECT_NEAR(path.thin.front().width, 0.1, 0.002);
    EXPECT_NEAR(lowest(path), -SCRATCH, 1e-9);
}

// tests: R-CAM-014/TC-3
TEST(carving, wide_stroke_gets_a_flat_floor) {
    const Space shape({rectangle({0, 0}, {100, 40})});
    // 12 mm of stock less 1 mm; the bit could cut 15 mm deep.
    const auto cone = pointed(60, 10);
    const auto path = v_carve(shape, cone, {.top = 0, .surface = 0, .deepest = -11, .per_pass = 4}, never);
    ASSERT_EQ(path.problem, "");
    EXPECT_TRUE(path.flat);
    EXPECT_NEAR(lowest(path), -11, 1e-9);
    EXPECT_LE(outside(shape, path, cone, 0), 0.02);
    auto blank = blank_for(shape, 0, 0.25);
    const auto seen = milled::mill(blank, path, milled::End::cone(cone));
    EXPECT_LT(seen.rapid, 1e-9);
    EXPECT_LT(seen.deepest, 4 + 0.3);
    const double side = 11 * cone.slope();
    for (double x = side + 0.5; x < 100 - side - 0.5; x += 0.7)
        for (double y = side + 0.5; y < 40 - side - 0.5; y += 0.7)
            ASSERT_LT(blank.height(Point{x, y}), -11 + 2 * RIDGE + 0.25) << x << ", " << y;
}

// tests: R-CAM-014
TEST(carving, touches_both_edges) {
    const Space shape({rectangle({0, 0}, {40, 6})});
    const auto cone = pointed(90);
    const auto path = v_carve(shape, cone, {.top = 0, .surface = 0, .deepest = -8, .per_pass = 10}, never);
    EXPECT_FALSE(path.flat);
    EXPECT_NEAR(lowest(path), -3, 0.02);
    // Into all four corners, where it ends at the surface.
    for (const Point corner : {Point{0, 0}, Point{40, 0}, Point{40, 6}, Point{0, 6}}) {
        double nearest = 1e300;
        milled::walk(path, 0.05, [&](const Move &move, Point p, double z) {
            if (move.motion != Motion::rapid && z < 1e-3 && z > -0.1)
                nearest = std::min(nearest, apart(p, corner));
        });
        EXPECT_LT(nearest, 0.05);
    }
}

// A line that is deep at both ends and just as deep as the first layer in its middle: that place is the only way down.
TEST(engraving, line_with_one_shallow_place_in_the_middle) {
    const Space shape({polygon({{0, 0}, {20, 0.25}, {40, 0}, {40, 1}, {20, 0.75}, {0, 1}})});
    const auto cone = pointed(60);
    const double twice = 1 / std::hypot(1, 0.25 / 20); // as wide as the middle two times, so the first of two layers just gets there
    for (int off = -12; off <= 12; ++off) {
        const auto path = engrave(shape, cone, {.top = 0, .surface = 0, .deepest = -8, .per_pass = 0.45}, twice + off * 2e-7, never);
        ASSERT_EQ(path.layers, 2);
        auto blank = blank_for(shape, 0, 0.1);
        const auto seen = milled::mill(blank, path, milled::End::cone(cone), 0.1);
        EXPECT_LT(seen.rapid, 1e-6) << off;
        EXPECT_LT(seen.plunged, 0.1) << off;
    }
}

// A dot has no way along which the bit could go down.
// tests: R-CAM-014
TEST(carving, dot_with_a_bit_that_does_not_cut_straight_down) {
    const Space shape({circle({5, 5}, 2)});
    const auto cone = pointed(60);
    const auto path = v_carve(shape, cone, {.top = 0, .surface = 0, .deepest = -8, .per_pass = 1}, never);
    ASSERT_EQ(path.problem, "");
    EXPECT_NEAR(lowest(path), -2 / cone.slope(), 0.15);
    EXPECT_LE(outside(shape, path, cone, 0), 0.02);
    auto blank = blank_for(shape, 0, 0.1);
    const auto seen = milled::mill(blank, path, milled::End::cone(cone), 0.05);
    EXPECT_LT(seen.plunged, 1e-9);
    EXPECT_LT(seen.rapid, 1e-9);
    EXPECT_LE(seen.steepest, RAMP + 0.01);
    EXPECT_LT(blank.height(Point{5 + 1.9, 5}), -0.05);
}

class RandomCarving : public testing::TestWithParam<unsigned> {};

// tests: R-CAM-014
TEST_P(RandomCarving, stays_in_the_drawing) {
    Source random(GetParam() + 5000);
    const double by = random.from(0.05, 0.6);
    const auto shape = small_shape(GetParam(), by);
    const auto cone = pointed(random.from(20, 120), random.from(1.5, 8), random.below(2) ? 0 : random.from(0.05, 0.4));
    const double top = random.from(0, 5), surface = top - (random.below(3) ? 0 : random.from(0, 2));
    const Carving carving{.top = top, .surface = surface, .deepest = surface - random.from(0.3, 9), .per_pass = random.from(0.4, 4)};
    const double line = random.from(0.3, 3);
    for (const bool drawn : {false, true}) {
        SCOPED_TRACE(drawn ? "engrave" : "v_carve");
        const auto path = drawn ? engrave(shape, cone, carving, line, never) : v_carve(shape, cone, carving, never);
        if (path.moves.empty()) {
            EXPECT_NE(path.problem, "");
            continue;
        }
        // Only a line narrower than the tip may be cut wider than it is, and that is told.
        if (!drawn || path.thin.empty())
            EXPECT_LE(outside(shape, path, cone, surface), 0.02);
        EXPECT_GE(lowest(path), carving.deepest - 1e-9);
        EXPECT_GE(lowest(path), surface - std::max(SCRATCH, (cone.radius - cone.tip) / cone.slope()) - 1e-9);
        if (drawn)
            EXPECT_GE(lowest(path), surface - std::max(SCRATCH, cone.depth_for(line)) - 1e-9);
        const double cell = std::max(0.08, by / 2);
        auto blank = blank_for(shape, top, cell);
        const auto seen = milled::mill(blank, path, milled::End::cone(cone), cell);
        const double grain = cell / cone.slope();
        EXPECT_LT(seen.rapid, 0.02 / cone.slope() + 0.01);
        EXPECT_LT(seen.plunged, 0.05 / cone.slope() + 0.01);
        EXPECT_LT(seen.deepest, carving.per_pass + 0.02 / cone.slope() + grain);
        EXPECT_EQ(path.moves.back().motion, Motion::rapid);
        EXPECT_NEAR(path.moves.back().z, top + CLEARANCE, 1e-9);
        // The same again, to the last move.
        const auto again = drawn ? engrave(shape, cone, carving, line, never) : v_carve(shape, cone, carving, never);
        ASSERT_EQ(again.moves.size(), path.moves.size());
        for (std::size_t i = 0; i < path.moves.size(); ++i)
            ASSERT_TRUE(path.moves[i].to.x == again.moves[i].to.x && path.moves[i].to.y == again.moves[i].to.y && path.moves[i].z == again.moves[i].z);
    }
}

// Where the shape is narrow enough, the cone reaches the edge everywhere.
// tests: R-CAM-014
TEST_P(RandomCarving, touches_the_edges) {
    const auto shape = small_shape(GetParam(), 0.2);
    const auto cone = pointed(90, 20);
    const auto path = v_carve(shape, cone, {.top = 0, .surface = 0, .deepest = -20, .per_pass = 30}, never);
    ASSERT_EQ(path.problem, "");
    EXPECT_FALSE(path.flat);
    for (const auto &ring : shape.rings())
        for (const auto &piece : ring)
            for (const double t : {0.25, 0.5, 0.75}) {
                const Point p = at(piece, t);
                double gap = 1e300;
                milled::walk(path, 0.1, [&](const Move &move, Point q, double z) {
                    if (move.motion != Motion::rapid && z < 0)
                        gap = std::min(gap, apart(p, q) + z * cone.slope());
                });
                ASSERT_LT(gap, 0.03) << p.x << ", " << p.y;
            }
}

INSTANTIATE_TEST_SUITE_P(Shapes, RandomCarving, testing::Range(0U, 60U));
