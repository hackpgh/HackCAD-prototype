// The camera of the view, without a window (R-VIEW-002).
#include "camera.h"

#include <gtest/gtest.h>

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

} // namespace
