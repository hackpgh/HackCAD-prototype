// The camera of the view, without a window (R-VIEW-002).
#include "camera.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace {

using render::Camera;
using render::Size;
using render::StandardView;
using render::Vec2;
using render::Vec3;

constexpr Size VIEW{1000, 800};

double degrees(const Vec3 &a, const Vec3 &b) { return std::atan2(length(cross(a, b)), dot(a, b)) * 57.29577951308232; }

std::vector<Camera> several() {
    std::vector<Camera> cameras;
    for (const bool perspective : {true, false})
        for (const double azimuth : {-170.0, 0.0, 33.0, 120.0})
            for (const double elevation : {-90.0, -20.0, 0.0, 47.0, 90.0})
                cameras.push_back({{10, -20, 5}, azimuth, elevation, 150, perspective});
    return cameras;
}

TEST(camera, standard_views_look_along_their_axes) {
    const std::pair<StandardView, Vec3> views[] = {
        {StandardView::front, {0, 1, 0}}, {StandardView::top, {0, 0, -1}},    {StandardView::right, {-1, 0, 0}},
        {StandardView::isometric, normalized(Vec3{-1, 1, -1})},               {StandardView::back, {0, -1, 0}},
        {StandardView::bottom, {0, 0, 1}}, {StandardView::left, {1, 0, 0}}};
    Camera camera{{}, 77, 12};
    for (const auto &[view, towards] : views) {
        camera.turn_to(direction(view), {1, 2, 3});
        EXPECT_LT(degrees(-camera.back(), towards), 0.01) << static_cast<int>(view);
    }
    camera.turn_to(direction(StandardView::bottom), {}); // a flip about the X axis: right stays right, the front comes to the top
    EXPECT_LT(degrees(camera.right(), {1, 0, 0}), 0.01);
    EXPECT_LT(degrees(camera.up(), {0, -1, 0}), 0.01);
}

TEST(camera, a_point_and_its_pixel_agree) {
    for (const Camera &camera : several()) {
        const Vec3 point{25, 3, -12};
        const auto seen = camera.project(point, VIEW);
        const auto ray = camera.ray(seen.at, VIEW);
        EXPECT_LT(length(cross(point - ray.from, ray.direction)), 1e-5);
        EXPECT_LT(length(camera.unproject(seen.at, point, VIEW) - point), 1e-9);
        const auto beside = camera.project(point + camera.right() * camera.pixel(point, VIEW), VIEW);
        EXPECT_NEAR(beside.at.x - seen.at.x, 1, 1e-9);
        EXPECT_NEAR(beside.at.y, seen.at.y, 1e-9);
    }
}

TEST(camera, matrix_agrees_with_project) {
    for (const Camera &camera : several()) {
        const auto matrix = camera.matrix(VIEW, 50, 900);
        for (const Vec3 &p : {Vec3{25, 3, -12}, Vec3{-40, -30, 20}}) {
            double clip[4];
            for (std::size_t i = 0; i < 4; ++i)
                clip[i] = matrix[i] * p.x + matrix[4 + i] * p.y + matrix[8 + i] * p.z + matrix[12 + i];
            const auto seen = camera.project(p, VIEW);
            EXPECT_NEAR((clip[0] / clip[3] + 1) / 2 * VIEW.width, seen.at.x, 0.01);
            EXPECT_NEAR((1 - clip[1] / clip[3]) / 2 * VIEW.height, seen.at.y, 0.01);
            const double nearness = clip[2] / clip[3]; // 1 at the near depth and 0 at the far one
            EXPECT_NEAR(nearness, camera.perspective ? 50 * (900 - seen.depth) / 850 / seen.depth : (900 - seen.depth) / 850, 1e-5);
        }
    }
}

TEST(camera, orbit_keeps_its_point_and_the_horizon) {
    for (Camera camera : several()) {
        const Vec3 pivot{30, 10, -5};
        const Vec2 before = camera.project(pivot, VIEW).at;
        camera.orbit(pivot, 35, 20);
        EXPECT_LT(length(camera.project(pivot, VIEW).at - before), 1e-6);
        EXPECT_EQ(camera.right().z, 0);
        EXPECT_GE(camera.up().z, -1e-12);
        EXPECT_LE(camera.elevation, 90);
    }
}

TEST(camera, pan_and_zoom_keep_the_point_under_the_pointer) {
    for (Camera camera : several()) {
        const Vec3 point{30, 10, -5};
        const Vec2 before = camera.project(point, VIEW).at;
        camera.pan(point, before, before + Vec2{40, -25}, VIEW);
        EXPECT_LT(length(camera.project(point, VIEW).at - before - Vec2{40, -25}), 1e-6);
        const double pixel = camera.pixel(point, VIEW);
        camera.zoom(point, 1.7);
        EXPECT_LT(length(camera.project(point, VIEW).at - before - Vec2{40, -25}), 1e-6);
        EXPECT_NEAR(camera.pixel(point, VIEW) * 1.7, pixel, 1e-9);
    }
}

TEST(camera, zoom_has_limits) {
    Camera camera;
    for (int i = 0; i < 500; ++i)
        camera.zoom({1, 2, 3}, 2);
    EXPECT_GT(camera.height, 1e-4);
    for (int i = 0; i < 500; ++i)
        camera.zoom({1, 2, 3}, 0.5);
    EXPECT_LT(camera.height, 1e9);
}

TEST(camera, projection_keeps_the_size_at_a_point) {
    for (Camera camera : several()) {
        const Vec3 point{30, 10, -5};
        const double pixel = camera.pixel(point, VIEW);
        for (const bool on : {false, true, false}) {
            camera.set_perspective(on, point);
            EXPECT_NEAR(camera.pixel(point, VIEW), pixel, 1e-9);
        }
    }
}

TEST(camera, fit_fills_the_smaller_side) {
    const std::vector<Vec3> points{{0, 0, 0}, {100, 0, 0}, {100, 30, 0}, {0, 30, 40}};
    for (Camera camera : several()) {
        for (const Size &size : {Size{1000, 800}, Size{500, 900}}) {
            camera.fit(points, size);
            Vec2 low{1e9, 1e9}, high{-1e9, -1e9};
            for (const Vec3 &p : points) {
                const auto at = camera.project(p, size);
                EXPECT_GT(at.depth, 0);
                low = {std::min(low.x, at.at.x), std::min(low.y, at.at.y)};
                high = {std::max(high.x, at.at.x), std::max(high.y, at.at.y)};
            }
            const double filled = std::max(high.x - low.x, high.y - low.y) / std::min(size.width, size.height);
            EXPECT_GT(filled, 0.83);
            EXPECT_LT(filled, 0.87);
            EXPECT_NEAR(low.x + high.x, size.width, 2);
            EXPECT_NEAR(low.y + high.y, size.height, 2);
        }
    }
    Camera camera;
    const Camera before = camera;
    camera.fit({}, VIEW);
    EXPECT_EQ(camera, before);
    camera.fit(std::vector<Vec3>{{5, 5, 5}}, VIEW);
    EXPECT_EQ(camera.centre, (Vec3{5, 5, 5}));
}

TEST(camera, the_way_between_two_views_is_the_shorter_one) {
    const Camera from{{}, 170, 0, 100}, to{{10, 0, 0}, -170, 40, 400};
    const Camera half = between(from, to, 0.5);
    EXPECT_DOUBLE_EQ(half.azimuth, 180);
    EXPECT_DOUBLE_EQ(half.elevation, 20);
    EXPECT_DOUBLE_EQ(half.height, 200);
    EXPECT_EQ(between(from, to, 1), to);
}

// R-VIEW-014, from here on: any orientation, which the axis widget gives.

double apart(const Camera &a, const Camera &b) { // how far two orientations are apart at most, in one of their axes
    return std::max({degrees(a.right(), b.right()), degrees(a.up(), b.up()), degrees(a.back(), b.back())});
}

// The angle of the one turn that leads from one orientation to another.
double turned_by(const Camera &a, const Camera &b) {
    const double trace = dot(a.right(), b.right()) + dot(a.up(), b.up()) + dot(a.back(), b.back());
    const Vec3 skew = cross(a.right(), b.right()) + cross(a.up(), b.up()) + cross(a.back(), b.back());
    return std::atan2(length(skew), trace - 1) * 57.29577951308232;
}

TEST(camera, a_tilt_turns_the_picture_only) {
    for (Camera camera : several()) {
        const Camera before = camera;
        const Vec3 pivot{30, 10, -5};
        const Vec2 at = camera.project(pivot, VIEW).at;
        camera.rotate(camera.back(), 30, pivot);
        EXPECT_LT(degrees(camera.back(), before.back()), 1e-5);
        EXPECT_NEAR(degrees(camera.right(), before.right()), 30, 1e-5);
        EXPECT_LT(length(camera.project(pivot, VIEW).at - at), 1e-6);
        EXPECT_NEAR(dot(cross(camera.right(), camera.up()), camera.back()), 1, 1e-12);
        EXPECT_EQ(camera.is_upright(), std::abs(before.elevation) == 90); // from above and below it is the same as an orbit
        // counter-clockwise: what was to the right of the middle is now above it
        const Vec2 middle{VIEW.width / 2, VIEW.height / 2};
        EXPECT_LT(camera.project(camera.centre + before.right() * 10, VIEW).at.y, middle.y);

        const Vec3 direction = camera.back();
        const bool tilted = !camera.is_upright();
        camera.make_upright(pivot);
        EXPECT_TRUE(camera.is_upright());
        EXPECT_LT(degrees(camera.back(), direction), 1e-5);
        EXPECT_LT(length(camera.project(pivot, VIEW).at - at), 1e-6);
        if (tilted)
            EXPECT_LT(apart(camera, before), 1e-5);
    }
}

TEST(camera, tilted_cameras_pan_zoom_and_project_as_others) {
    for (Camera camera : several()) {
        camera.rotate(normalized(Vec3{1, -2, 0.5}), 130, {3, 4, 5});
        const Vec3 point{30, 10, -5};
        const auto seen = camera.project(point, VIEW);
        if (camera.perspective && seen.depth <= 0)
            continue;
        EXPECT_LT(length(camera.unproject(seen.at, point, VIEW) - point), 1e-9);
        camera.pan(point, seen.at, seen.at + Vec2{40, -25}, VIEW);
        camera.zoom(point, 1.7);
        EXPECT_LT(length(camera.project(point, VIEW).at - seen.at - Vec2{40, -25}), 1e-6);
        const auto tilt = camera.tilt;
        camera.fit(std::vector<Vec3>{{0, 0, 0}, {100, 30, 40}}, VIEW);
        EXPECT_EQ(camera.tilt, tilt);
    }
}

// The model follows the hand by the same small turn at every step, over the poles and upside down too.
TEST(camera, no_jump_past_the_poles) {
    for (const Vec2 &by : {Vec2{0, 0.02}, Vec2{0, -0.02}, Vec2{0.0001, 0.02}, Vec2{0.013, -0.017}, Vec2{0.02, 0}}) {
        Camera camera{{1, 2, 3}, 0, 0, 150};
        for (int i = 0; i < 300; ++i) { // three times round
            const Camera before = camera;
            camera.roll_ball({}, by, false, camera.centre);
            ASSERT_NEAR(turned_by(before, camera), length(by) * 90, 1e-4) << "step " << i << ", elevation " << camera.elevation;
            ASSERT_LT(length(camera.centre - Vec3{1, 2, 3}), 1e-9);
        }
    }
}

TEST(camera, the_full_width_of_the_ball_is_half_a_turn) {
    for (const bool at_rim : {false, true}) {
        Camera camera{{}, 0, 0};
        for (int i = 0; i < 20; ++i)
            camera.roll_ball({0, -1 + i * 0.1}, {0, -0.9 + i * 0.1}, at_rim, {});
        EXPECT_LT(degrees(camera.back(), {0, 1, 0}), 1e-5); // seen from the back
        EXPECT_LT(degrees(camera.up(), {0, 0, -1}), 1e-5);  // with the top down
        EXPECT_FALSE(camera.is_upright());
        Camera level{{}, 0, 0};
        level.roll_ball({-1, 0}, {1, 0}, at_rim, {}); // the front goes to the right, as with an orbit
        level.roll_ball({-1, 0}, {0, 0}, at_rim, {});
        EXPECT_LT(degrees(level.back(), {1, 0, 0}), 1e-5);
        EXPECT_TRUE(level.is_upright());
    }
}

TEST(camera, along_the_rim_the_picture_turns) {
    Camera camera{{}, 20, 30};
    const Camera before = camera;
    const auto place = [](double angle) { return Vec2{std::cos(angle), std::sin(angle)}; };
    constexpr double QUARTER = 1.5707963267948966;
    for (int i = 0; i < 9; ++i)
        camera.roll_ball(place(QUARTER * i / 9), place(QUARTER * (i + 1) / 9), true, {});
    EXPECT_LT(degrees(camera.back(), before.back()), 1e-5);
    EXPECT_LT(degrees(camera.up(), before.right()), 1e-4); // what was on the right is now at the top
    EXPECT_NEAR(camera.tilt, -90, 1e-4);
}

TEST(camera, standard_views_are_upright_again) {
    for (int view = 0; view < 7; ++view) {
        Camera camera{{4, 5, 6}, 10, 20};
        camera.rotate(normalized(Vec3{1, 2, 3}), 160, {});
        const Vec3 pivot{7, 8, 9};
        const Vec2 at = camera.project(pivot, VIEW).at;
        camera.turn_to(direction(StandardView(view)), pivot);
        EXPECT_TRUE(camera.is_upright());
        EXPECT_EQ(camera.azimuth, direction(StandardView(view)).azimuth);
        EXPECT_EQ(camera.elevation, direction(StandardView(view)).elevation);
        EXPECT_LT(length(camera.project(pivot, VIEW).at - at), 1e-6);
    }
}

TEST(camera, the_way_to_upright_has_no_detour) {
    const Vec3 pivot{30, 10, -5};
    for (const Camera &upright : several()) {
        for (const double angle : {12.0, 95.0, 179.0, 180.0}) {
            for (const bool about_the_view : {true, false}) {
                Camera from = upright;
                from.rotate(about_the_view ? from.back() : normalized(Vec3{1, 1, 0.2}), angle, pivot);
                const double whole = turned_by(from, upright);
                Camera last = from;
                for (int i = 1; i <= 10; ++i) {
                    const Camera now = between(from, upright, i / 10.0, pivot);
                    ASSERT_NEAR(turned_by(last, now), whole / 10, 1e-4);
                    const auto seen = now.project(pivot, VIEW);
                    ASSERT_LT(length(seen.at - upright.project(pivot, VIEW).at), 1e-6);
                    last = now;
                }
                EXPECT_EQ(between(from, upright, 1, pivot), upright);
            }
        }
    }
}

} // namespace
