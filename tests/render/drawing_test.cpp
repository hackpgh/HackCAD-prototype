// The grid and the shapes of a sketch as lines in space (SCR-SKETCH-01.E3), without a window or a graphics device.
#include "camera.h"
#include "drawing.h"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace {

using render::Drawing;
using render::GridSteps;
using render::Plane;
using render::Vec2;
using render::Vec3;

// The right side of a block: seen from +X, with +Y to the right and +Z up.
const Plane RIGHT{{40, 10, 5}, {0, 1, 0}, {1, 0, 0}};

TEST(drawing, a_plane_has_its_own_directions) {
    EXPECT_EQ(RIGHT.y(), (Vec3{0, 0, 1}));
    EXPECT_EQ(RIGHT.at({3, 4}), (Vec3{40, 13, 9}));
    EXPECT_EQ(RIGHT.from({99, 13, 9}), (Vec2{3, 4}));
}

TEST(drawing, a_line_meets_a_plane) {
    const auto point = render::meet({{100, 1, 2}, {-1, 0, 0}}, RIGHT);
    ASSERT_TRUE(point);
    EXPECT_EQ(*point, (Vec3{40, 1, 2}));
    EXPECT_FALSE(render::meet({{100, 1, 2}, {0, 1, 0}}, RIGHT));
}

TEST(drawing, shapes_are_in_the_plane) {
    Drawing drawing(RIGHT);
    EXPECT_TRUE(drawing.empty());
    EXPECT_EQ(drawing.body(), nullptr);
    drawing.line({{0, 0}, {10, 0}, {10, 5}});
    drawing.arc({0, 0}, {2, 0}, 2, 0, 2 * std::numbers::pi);
    const auto body = drawing.body();
    ASSERT_TRUE(body);
    EXPECT_TRUE(body->triangles.empty());
    ASSERT_EQ(body->edges.size(), 3U); // and number 0, which no edge has
    EXPECT_EQ(body->edges[1].count, 2U);
    EXPECT_GE(body->edges[2].count, 48U);
    EXPECT_DOUBLE_EQ(body->bounds.low.x, 40);
    EXPECT_DOUBLE_EQ(body->bounds.high.x, 40);
    EXPECT_NEAR(body->bounds.low.y, 8, 1e-5);
    EXPECT_NEAR(body->bounds.high.y, 20, 1e-5);
    EXPECT_NEAR(body->bounds.high.z, 10, 1e-5);
}

TEST(drawing, an_arc_goes_counter_clockwise_from_its_start) {
    Drawing drawing(Plane{});
    drawing.arc({0, 0}, {10, 0}, 4, 0, std::numbers::pi / 2); // a quarter of an ellipse
    const auto body = drawing.body();
    ASSERT_TRUE(body);
    const auto &first = body->segments.front(), &last = body->segments.back();
    EXPECT_NEAR(first.from[0], 10, 1e-5);
    EXPECT_NEAR(first.from[1], 0, 1e-5);
    EXPECT_NEAR(last.to[0], 0, 1e-5);
    EXPECT_NEAR(last.to[1], 4, 1e-5);
}

TEST(drawing, a_rectangle_is_filled) {
    Drawing drawing(RIGHT);
    drawing.rectangle({-5, -2}, {5, 2});
    drawing.rectangle({6, -2}, {8, 2});
    const auto body = drawing.body();
    ASSERT_TRUE(body);
    EXPECT_EQ(body->triangles.size(), 12U);
    EXPECT_EQ(body->faces.size(), 3U);
    EXPECT_EQ(body->edges.size(), 3U);
}

TEST(drawing, the_steps_of_a_grid_are_round_numbers) {
    using enum GridSteps;
    EXPECT_DOUBLE_EQ(render::grid_step(3.2, millimetres), 5);
    EXPECT_DOUBLE_EQ(render::grid_step(5, millimetres), 5);
    EXPECT_DOUBLE_EQ(render::grid_step(5.1, millimetres), 10);
    EXPECT_NEAR(render::grid_step(0.011, millimetres), 0.02, 1e-12);
    EXPECT_DOUBLE_EQ(render::grid_step(130, millimetres), 200);
    EXPECT_DOUBLE_EQ(render::grid_step(3.2, inches), 25.4 * 0.2);
    EXPECT_DOUBLE_EQ(render::grid_step(3.2, inch_fractions), 25.4 / 4);
    EXPECT_DOUBLE_EQ(render::grid_step(20, inch_fractions), 25.4);
    EXPECT_DOUBLE_EQ(render::grid_step(30, inch_fractions), 50.8);
}

TEST(drawing, a_grid_goes_through_the_origin) {
    const auto grid = render::grid(Plane{{1, 2, 3}, {1, 0, 0}, {0, 0, 1}}, 10, {1004, -996}, 3);
    ASSERT_TRUE(grid);
    EXPECT_EQ(grid->segments.size(), 14U);
    EXPECT_DOUBLE_EQ(grid->bounds.low.x, 1 + 1000 - 30);
    EXPECT_DOUBLE_EQ(grid->bounds.high.x, 1 + 1000 + 30);
    EXPECT_DOUBLE_EQ(grid->bounds.low.y, 2 - 1000 - 30);
    EXPECT_DOUBLE_EQ(grid->bounds.low.z, 3);
}

} // namespace
