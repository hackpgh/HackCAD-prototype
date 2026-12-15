// The grid and the shapes of a sketch as lines in space (SCR-SKETCH-01.E3), without a window or a graphics device.
#include "camera.h"
#include "drawing.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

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

TEST(drawing, a_line_can_be_dashed) {
    Drawing drawing(Plane{});
    drawing.dashed({{0, 0}, {10, 0}, {10, 10}}, 3); // 3 drawn, 2 left out, also round the corner
    const auto body = drawing.body();
    ASSERT_TRUE(body);
    double drawn = 0;
    for (const auto &part : body->segments)
        drawn += std::hypot(part.to[0] - part.from[0], part.to[1] - part.from[1]);
    EXPECT_NEAR(drawn, 12, 1e-4);
    EXPECT_TRUE(body->triangles.empty());
}

TEST(drawing, a_surface_fills_an_outline_with_corners_that_go_in) {
    const std::vector<Vec2> outline{{0, 0}, {10, 0}, {10, 10}, {5, 2}, {0, 10}, {0, 0}};
    for (const bool is_turned : {false, true}) { // whichever way round it goes
        Drawing drawing(RIGHT);
        auto points = outline;
        if (is_turned)
            std::reverse(points.begin(), points.end());
        drawing.fill(points);
        EXPECT_FALSE(drawing.empty());
        const auto body = drawing.body();
        ASSERT_TRUE(body);
        double area = 0;
        for (std::size_t i = 0; i + 2 < body->triangles.size(); i += 3) {
            const auto corner = [&](std::size_t of) {
                const auto &at = body->vertices[body->triangles[i + of]].position;
                return RIGHT.from({at[0], at[1], at[2]});
            };
            const auto a = corner(0), b = corner(1), c = corner(2);
            area += std::abs((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)) / 2;
        }
        EXPECT_NEAR(area, 60, 1e-3);
    }
}

TEST(drawing, nothing_is_filled_without_three_corners) {
    Drawing drawing(Plane{});
    drawing.fill({{0, 0}, {10, 0}, {0, 0}});
    EXPECT_TRUE(drawing.empty());
}

TEST(drawing, the_points_of_an_arc_are_on_it) {
    const auto points = render::arc_points({1, 2}, {3, 0}, 3, 0, -std::numbers::pi); // clockwise
    ASSERT_GE(points.size(), 8U);
    for (const auto &point : points)
        EXPECT_NEAR(std::hypot(point.x - 1, point.y - 2), 3, 1e-9);
    EXPECT_NEAR(points.back().x, -2, 1e-9);
    EXPECT_LT(points[points.size() / 2].y, 0);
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
