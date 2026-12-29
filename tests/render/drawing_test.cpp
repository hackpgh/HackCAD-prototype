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
    const auto points = render::arc_points({0, 0}, {10, 0}, 4, 0, std::numbers::pi / 2); // a quarter of an ellipse
    EXPECT_NEAR(points.front().x, 10, 1e-5);
    EXPECT_NEAR(points.front().y, 0, 1e-5);
    EXPECT_NEAR(points.back().x, 0, 1e-5);
    EXPECT_NEAR(points.back().y, 4, 1e-5);
    Drawing drawing(Plane{});
    drawing.arc({0, 0}, {10, 0}, 4, 0, std::numbers::pi / 2);
    const auto body = drawing.body(); // which begins an edge at the end that comes first in space
    ASSERT_TRUE(body);
    EXPECT_EQ(body->segments.size(), points.size() - 1);
    EXPECT_NEAR(body->bounds.low.x, 0, 1e-5);
    EXPECT_NEAR(body->bounds.low.y, 0, 1e-5);
    EXPECT_NEAR(body->bounds.high.x, 10, 1e-5);
    EXPECT_NEAR(body->bounds.high.y, 4, 1e-5);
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

// The ground grid of R-VIEW-016: seen from the top, 20 px apart at least, and as wide as 1.5 times the diagonal (C3, C4).
TEST(drawing, a_grid_spans_the_view_about_the_point_seen) {
    const Plane ground;
    render::Camera camera;
    camera.centre = {12, 7, 0};
    camera.azimuth = 0;
    camera.elevation = 90;
    camera.height = 100; // a millimetre is 8 px
    camera.perspective = false;
    const render::Size size{1000, 800};
    const auto span = render::grid_span(camera, size, ground, camera.centre, 20, GridSteps::millimetres, 0.75);
    EXPECT_DOUBLE_EQ(span.step, 5); // 2.5 mm is 20 px
    EXPECT_DOUBLE_EQ(span.around.x, 10);
    EXPECT_DOUBLE_EQ(span.around.y, 5);
    const double half = 0.75 * std::hypot(1000.0, 800.0) / 8;
    EXPECT_EQ(span.lines, int(std::ceil(half / 5)));
    const auto inches = render::grid_span(camera, size, ground, camera.centre, 20, GridSteps::inch_fractions, 0.75);
    EXPECT_DOUBLE_EQ(inches.step, 25.4 / 8);
}

// The part of a line without ends that a view shows, with some room on both sides (R-SKT-054 C1).
TEST(drawing, a_line_goes_across_the_view) {
    const render::Size size{1000, 500};
    render::Camera camera{{0, 0, 0}, 0, 90, 100, false}; // from above, 200 x 100 mm
    const auto level = render::part_in_view(camera, size, {{7, 10, 0}, {1, 0, 0}});
    ASSERT_TRUE(level);
    EXPECT_NEAR(level->from.x, -150, 1e-6);
    EXPECT_NEAR(level->to.x, 150, 1e-6);
    EXPECT_DOUBLE_EQ(level->from.y, 10);
    EXPECT_FALSE(render::part_in_view(camera, size, {{0, 80, 0}, {1, 0, 0}})); // out of sight
    // Towards the eye it is a point in the picture, and has an end in front of and behind it.
    EXPECT_TRUE(render::part_in_view(camera, size, {{0, 10, 0}, {0, 0, 1}}));
    camera.perspective = true;
    camera.elevation = 0; // along the ground from the front, 20 mm over the line
    camera.centre = {0, 0, 20};
    const auto away = render::part_in_view(camera, size, {{0, 0, 0}, {0, 1, 0}});
    ASSERT_TRUE(away);
    EXPECT_GT(camera.project(away->from, size).depth, 0); // in front of the eye
    EXPECT_GT(camera.project(away->from, size).at.y, size.height);
    EXPECT_GT(away->to.y, 1000);
}

// Bands of a grid share no line, and the lines through the origin come apart (R-VIEW-016 C2, C4).
TEST(drawing, the_bands_of_a_grid_share_no_line) {
    const Plane ground;
    const auto whole = render::grid_band(ground, 10, {0, 0}, 0, 30);
    ASSERT_TRUE(whole.lines && whole.along_x && whole.along_y);
    EXPECT_EQ(whole.lines->segments.size(), 12U); // 6 lines each way, the two through the origin apart
    EXPECT_EQ(whole.along_x->segments.size(), 1U);
    EXPECT_FLOAT_EQ(whole.along_x->segments[0].from[1], 0);
    EXPECT_FLOAT_EQ(whole.along_x->segments[0].from[0], -30);
    EXPECT_FLOAT_EQ(whole.along_x->segments[0].to[0], 30);
    EXPECT_FLOAT_EQ(whole.along_y->segments[0].from[0], 0);
    const auto ring = render::grid_band(ground, 10, {0, 0}, 30, 50);
    ASSERT_TRUE(ring.lines && ring.along_x && ring.along_y);
    // Each way: 4 lines outside (+-40, +-50) whole, 7 inside cut into two, of which the one through the origin apart.
    EXPECT_EQ(ring.lines->segments.size(), 2U * (4 + 2 * 6));
    EXPECT_EQ(ring.along_x->segments.size(), 2U);
    for (const auto &segment : ring.along_x->segments)
        EXPECT_GE(std::min(std::abs(segment.from[0]), std::abs(segment.to[0])), 30 - 1e-6);
    EXPECT_DOUBLE_EQ(ring.lines->bounds.low.x, -50);
    EXPECT_DOUBLE_EQ(ring.lines->bounds.high.y, 50);
    EXPECT_DOUBLE_EQ(ring.lines->bounds.low.z, 0);
    // Away from the origin there is no line through it.
    const auto away = render::grid_band(ground, 10, {1000, 1000}, 0, 30);
    EXPECT_TRUE(away.lines);
    EXPECT_FALSE(away.along_x);
    EXPECT_FALSE(away.along_y);
}

} // namespace
