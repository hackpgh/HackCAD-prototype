// What is under the pointer, without a window or a graphics device (R-VIEW-003).
#include "meshes.h"
#include "scene.h"
#include "seams.h"

#include "../core/timing.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace {

using render::Body;
using render::Camera;
using render::Item;
using render::Kind;
using render::Scene;
using render::Size;
using render::StandardView;
using render::Vec2;
using render::Vec3;

constexpr Size VIEW{1000, 800};

std::shared_ptr<const Body> body(const meshes::Mesh &mesh) { return std::make_shared<Body>(mesh.view()); }

Scene with(const meshes::Mesh &mesh) {
    Scene scene;
    scene.set("block", body(mesh));
    return scene;
}

TEST(scene, a_box_has_its_faces_edges_and_corners) {
    const auto box = body(meshes::block(0, 0, 0, 40, 20, 10));
    EXPECT_EQ(box->corners.size(), 8U);
    EXPECT_EQ(box->segments.size(), 12U);
    ASSERT_EQ(box->faces.size(), 7U); // and number 0, which no face has
    for (std::size_t face = 1; face < 7; ++face) {
        EXPECT_EQ(box->faces[face].count, 6U);
        EXPECT_EQ(box->face_edges[face].size(), 4U);
    }
    EXPECT_EQ(box->bounds.high, (Vec3{40, 20, 10}));
}

TEST(scene, a_seam_is_no_edge) {
    // A tube of one face that closes on itself, with the line where it does.
    meshes::Mesh tube;
    const float ring[][2] = {{1, 0}, {0, 1}, {-1, -1}, {1, 0}};
    for (const auto &[x, y] : ring) {
        for (const float z : {0.0F, 5.0F}) {
            tube.positions.insert(tube.positions.end(), {x, y, z});
            tube.normals.insert(tube.normals.end(), {x, y, 0});
        }
    }
    for (std::uint32_t i = 0; i < 6; i += 2) {
        tube.triangles.insert(tube.triangles.end(), {i, i + 2, i + 3, i, i + 3, i + 1});
        tube.faces.insert(tube.faces.end(), 2, 1);
    }
    tube.lines = {1, 0, 0, 1, 0, 5, 1, 0, 0, 0, 1, 0, -1, -1, 0, 1, 0, 0};
    tube.line_starts = {0, 2, 6};
    tube.line_edges = {1, 2};
    const Scene scene = with(tube);
    EXPECT_FALSE(scene.has({"block", Kind::edge, 1}));
    EXPECT_TRUE(scene.has({"block", Kind::edge, 2}));
    EXPECT_EQ(scene.find("block")->face_edges[1], std::vector<std::uint32_t>{2});
}

TEST(scene, a_vertex_comes_before_an_edge_and_an_edge_before_a_face) {
    const Scene scene = with(meshes::block(0, 0, 0, 40, 40, 40));
    for (const bool perspective : {true, false}) {
        Camera camera{{20, 20, 20}, 45, 35.26439, 100, perspective};
        const Vec2 corner = camera.project({40, 0, 40}, VIEW).at, middle = camera.project({40, 20, 40}, VIEW).at;
        const auto kind = [&](const Vec2 &at) {
            const auto hit = scene.pick(camera, VIEW, at);
            return hit ? std::optional(hit->item.kind) : std::nullopt;
        };
        EXPECT_EQ(kind(corner + Vec2{3, 4}), Kind::vertex);
        EXPECT_EQ(kind(corner + Vec2{0, 7}), Kind::edge); // the upright edge goes down from there
        EXPECT_EQ(kind(middle), Kind::edge);
        EXPECT_EQ(kind(middle - Vec2{0, 20}), Kind::face);
        EXPECT_EQ(kind({5, 5}), std::nullopt);
        const auto hit = scene.pick(camera, VIEW, middle);
        EXPECT_LT(length(hit->point - Vec3{40, 20, 40}), 0.01);
    }
}

// R-VIEW-003 TC-6
TEST(scene, the_middle_of_a_narrow_face_is_the_face) {
    const Scene scene = with(meshes::block(0, 0, 0, 40, 40, 1));
    for (const double height : {4.0, 6.0, 9.0, 11.0, 15.0}) { // pixels between the lower and the upper edge of the face in front
        const Camera camera{{20, 0, 0.5}, 0, 0, VIEW.height / height, false};
        const Vec2 low = camera.project({20, 0, 0}, VIEW).at, high = camera.project({20, 0, 1}, VIEW).at;
        ASSERT_NEAR(low.y - high.y, height, 1e-6);
        const auto kind = [&](double share) {
            const auto hit = scene.pick(camera, VIEW, high + (low - high) * share);
            return hit ? std::optional(hit->item.kind) : std::nullopt;
        };
        EXPECT_EQ(kind(0.5), Kind::face) << height;
        EXPECT_EQ(kind(0.38), Kind::face) << height;
        EXPECT_EQ(kind(0.62), Kind::face) << height;
        EXPECT_EQ(kind(0.28), Kind::edge) << height;
        EXPECT_EQ(kind(0.72), Kind::edge) << height;
        EXPECT_EQ(kind(-0.3), Kind::edge) << height; // beside the face the reach is what it was
    }
}

TEST(scene, what_is_hidden_is_not_found) {
    Scene scene = with(meshes::block(0, 0, 0, 40, 40, 40));
    scene.set("behind", body(meshes::block(10, 60, 10, 20, 20, 20)));
    for (const bool perspective : {true, false}) {
        Camera camera{{20, 20, 20}, 0, 0, 100, perspective};
        for (double x = 320; x < 680; x += 7) {
            for (double y = 260; y < 540; y += 7) {
                const auto hit = scene.pick(camera, VIEW, {x, y});
                if (hit) {
                    EXPECT_EQ(hit->item.body, "block");
                    EXPECT_LT(hit->point.y, 1);
                }
            }
        }
    }
}

TEST(scene, faces_have_the_numbers_of_the_mesh) {
    const Scene scene = with(meshes::block(0, 0, 0, 40, 40, 40));
    const std::pair<StandardView, std::uint32_t> views[] = {{StandardView::bottom, 1}, {StandardView::top, 2}, {StandardView::front, 3},
                                                            {StandardView::right, 4},  {StandardView::back, 5}, {StandardView::left, 6}};
    Camera camera{{20, 20, 20}};
    for (const auto &[view, face] : views) {
        camera.turn_to(direction(view), camera.centre);
        const auto hit = scene.pick(camera, VIEW, {520, 410});
        ASSERT_TRUE(hit);
        EXPECT_EQ(hit->item, (Item{"block", Kind::face, face}));
    }
}

TEST(scene, a_chain_goes_on_through_round_corners) {
    const Scene scene = with(meshes::block(0, 0, 0, 40, 30, 20, 5));
    const auto numbers = [&](std::uint32_t edge) {
        std::vector<std::uint32_t> found;
        for (const Item &item : scene.chain({"block", Kind::edge, edge}))
            found.push_back(item.number);
        return found;
    };
    EXPECT_EQ(numbers(9), (std::vector<std::uint32_t>{9, 10, 11, 12, 13, 14, 15, 16})); // the top outline
    EXPECT_EQ(numbers(12), numbers(9));
    EXPECT_EQ(numbers(17), std::vector<std::uint32_t>{17}); // an upright one
    EXPECT_EQ(with(meshes::block(0, 0, 0, 40, 30, 20)).chain({"block", Kind::edge, 5}).size(), 1U);
    EXPECT_TRUE(scene.chain({"block", Kind::face, 1}).empty());
    EXPECT_TRUE(scene.chain({"gone", Kind::edge, 1}).empty());
    const Scene coarse = with(meshes::block(0, 0, 0, 40, 30, 20, 5, 3)); // arcs in pieces of 30 degrees
    EXPECT_EQ(coarse.chain({"block", Kind::edge, 9}).size(), 8U);
}

TEST(scene, a_rectangle_takes_bodies) {
    Scene scene = with(meshes::block(0, 0, 0, 40, 40, 40));
    scene.set("right", body(meshes::block(60, 0, 0, 40, 40, 40)));
    Camera camera{{50, 20, 20}, 0, 0, 120, false}; // 6.67 pixels per millimetre
    const auto ids = [&](const render::Rectangle &area, bool crossed) {
        std::vector<std::string> found;
        for (const Item &item : scene.inside(camera, VIEW, area, crossed)) {
            EXPECT_EQ(item.kind, Kind::body);
            found.push_back(item.body);
        }
        return found;
    };
    const double half = camera.project({80, 0, 0}, VIEW).at.x;
    EXPECT_EQ(ids({{100, 100}, {half, 700}}, false), std::vector<std::string>{"block"});
    EXPECT_EQ(ids({{100, 100}, {half, 700}}, true), (std::vector<std::string>{"block", "right"}));
    EXPECT_EQ(ids({{240, 350}, {250, 360}}, true), std::vector<std::string>{"block"}); // inside one face
    EXPECT_TRUE(ids({{490, 100}, {510, 700}}, true).empty());                          // between the two
}

TEST(scene, the_nearest_point_of_one_body) {
    Scene scene = with(meshes::block(0, 0, 0, 40, 40, 40));
    scene.set("other", body(meshes::block(60, 0, 0, 40, 40, 40)));
    const Camera camera{{20, 20, 20}, 0, 0, 120, false}; // from the front, so that two corners lie at each place
    const auto corner = camera.project({40, 0, 40}, VIEW).at;
    const auto found = scene.nearest_point("block", camera, VIEW, {corner.x + 3, corner.y - 2});
    ASSERT_TRUE(found);
    EXPECT_NEAR(length(*found - Vec3{40, 0, 40}), 0, 1e-6); // the front one of the two
    EXPECT_FALSE(scene.nearest_point("block", camera, VIEW, {corner.x + 30, corner.y}));
    EXPECT_TRUE(scene.nearest_point("block", camera, VIEW, {corner.x + 30, corner.y}, 40));
    EXPECT_FALSE(scene.nearest_point("other", camera, VIEW, corner));
    EXPECT_FALSE(scene.nearest_point("gone", camera, VIEW, corner));
    const Camera inside{{20, 20, 20}, 0, 0, 1, true}; // the front corners are behind the eye
    for (const Vec3 &hidden : {Vec3{40, 0, 40}, Vec3{0, 0, 0}})
        EXPECT_FALSE(scene.nearest_point("block", inside, VIEW, inside.project(hidden, VIEW).at, 1));
}

TEST(scene, numbers_that_are_not_there) {
    const Scene scene = with(meshes::block(0, 0, 0, 1, 1, 1));
    EXPECT_FALSE(scene.has({"block", Kind::face, 0}));
    EXPECT_FALSE(scene.has({"block", Kind::face, 7}));
    EXPECT_FALSE(scene.has({"block", Kind::edge, 13}));
    EXPECT_FALSE(scene.has({"block", Kind::vertex, 9}));
    EXPECT_TRUE(scene.has({"block", Kind::vertex, 8}));
    EXPECT_FALSE(scene.has({"gone", Kind::body, 0}));
    EXPECT_FALSE(Scene{}.bounds());
    EXPECT_FALSE(Scene{}.pick({}, VIEW, {1, 1}));
    const hc_mesh empty{};
    Scene nothing;
    nothing.set("empty", std::make_shared<Body>(empty));
    EXPECT_FALSE(nothing.pick({}, VIEW, {500, 400}));
}

// A flat square face of n * n squares, each of two triangles, in the plane z = 0 with its middle at the origin.
meshes::Mesh sheet(double side, std::uint32_t n) {
    meshes::Mesh mesh;
    for (std::uint32_t row = 0; row <= n; ++row) {
        for (std::uint32_t column = 0; column <= n; ++column) {
            for (const double v : {side * column / n - side / 2, side * row / n - side / 2, 0.0})
                mesh.positions.push_back(static_cast<float>(v));
            mesh.normals.insert(mesh.normals.end(), {0, 0, 1});
        }
    }
    for (std::uint32_t row = 0; row < n; ++row) {
        for (std::uint32_t column = 0; column < n; ++column) {
            const std::uint32_t at = row * (n + 1) + column, above = at + n + 1;
            mesh.triangles.insert(mesh.triangles.end(), {at, at + 1, above + 1, at, above + 1, above});
            mesh.faces.insert(mesh.faces.end(), 2, 1);
        }
    }
    return mesh;
}

// The corners where triangles of a face meet, and three points on each side that two of them share.
std::vector<Vec3> points_between(const seams::Seams &found) {
    std::vector<Vec3> points = found.corners;
    for (const auto &[from, to] : found.sides)
        for (const double part : {0.25, 0.5, 0.7})
            points.push_back(from + (to - from) * part);
    return points;
}

// R-VIEW-003 TC-5
TEST(scene, a_point_between_two_triangles_is_on_the_face) {
    Scene scene = with(meshes::block(-20, -20, -20, 40, 40, 40));
    scene.set("inside", body(meshes::block(-5, -5, -5, 10, 10, 10)));
    const auto &box = *scene.find("block");
    const std::tuple<StandardView, bool, std::uint32_t> views[] = {
        {StandardView::front, false, 3}, {StandardView::top, false, 2}, {StandardView::right, false, 4}, {StandardView::isometric, true, 2},
        {StandardView::isometric, false, 2}};
    for (const auto &[view, perspective, face] : views) {
        Camera camera{{}, 0, 0, 100, perspective};
        camera.turn_to(direction(view), {});
        const auto shared = seams::of(box, box.faces[face]).sides;
        ASSERT_EQ(shared.size(), 1U);
        const auto &[from, to] = shared.front();
        for (int i = 0; i <= 10; ++i) {
            const Vec3 point = from + (to - from) * (0.25 + 0.05 * i);
            const Vec2 pixel = camera.project(point, VIEW).at;
            const auto hit = scene.pick(camera, VIEW, pixel);
            ASSERT_TRUE(hit) << "view " << static_cast<int>(view) << ", point " << i;
            EXPECT_EQ(hit->item, (Item{"block", Kind::face, face}));
            EXPECT_LT(length(hit->point - point), 1e-6);
            const auto all = scene.pick_all(camera, VIEW, pixel); // corners and edges come first, also those behind the face
            const auto first = std::ranges::find(all, Kind::face, [](const render::Hit &h) { return h.item.kind; });
            ASSERT_NE(first, all.end());
            EXPECT_EQ(first->item, hit->item);
        }
    }
}

// R-VIEW-003 TC-5: corners in a face with a hole, and a body behind it.
TEST(scene, a_corner_of_triangles_beside_a_hole_is_on_the_face) {
    auto mesh = sheet(40, 8);
    for (std::size_t i = mesh.triangles.size(); i > 0; i -= 3) { // the hole, 10 mm wide
        const auto *corners = &mesh.triangles[i - 3];
        const bool is_in_hole = std::all_of(corners, corners + 3, [&](std::uint32_t point) {
            return std::abs(mesh.positions[point * 3]) <= 5 && std::abs(mesh.positions[point * 3 + 1]) <= 5;
        });
        if (is_in_hole) {
            mesh.triangles.erase(mesh.triangles.begin() + static_cast<std::ptrdiff_t>(i - 3), mesh.triangles.begin() + static_cast<std::ptrdiff_t>(i));
            mesh.faces.pop_back();
        }
    }
    const auto face = body(mesh);
    Scene scene;
    scene.set("face", face);
    scene.set("behind", body(meshes::block(-20, -20, -30, 40, 40, 10)));
    const auto found = seams::of(*face);
    ASSERT_EQ(found.corners.size(), 49U - 9);
    for (const bool perspective : {false, true}) {
        const Camera camera{{}, direction(StandardView::top).azimuth, direction(StandardView::top).elevation, 60, perspective};
        for (const Vec3 &point : points_between(found)) {
            const auto hit = scene.pick(camera, VIEW, camera.project(point, VIEW).at);
            ASSERT_TRUE(hit) << point.x << ", " << point.y;
            EXPECT_EQ(hit->item, (Item{"face", Kind::face, 1})) << point.x << ", " << point.y;
        }
        const auto through = scene.pick(camera, VIEW, camera.project({0, 0, 0}, VIEW).at);
        ASSERT_TRUE(through);
        EXPECT_EQ(through->item.body, "behind");
    }
}

// The same for each corner and side in a face of many triangles, also small ones, wherever it is and however it is turned.
TEST(scene, no_ray_slips_through_a_face) {
    std::vector<Camera> cameras;
    for (const bool perspective : {false, true}) {
        for (const auto view : {StandardView::top, StandardView::isometric})
            cameras.push_back({{}, direction(view).azimuth, direction(view).elevation, 60, perspective});
        cameras.push_back({{1, 2, 3}, 17, 62, 45, perspective, 31});
        cameras.push_back({{0, 0, 0}, -128.3, 8, 45, perspective});
    }
    const double c = std::cos(0.7), s = std::sin(0.7);
    const render::Placement places[] = {{}, {{1, 0, 0, 0, 1, 0, 0, 0, 1}, {300, -200, 50}}, {{c, -s, 0, s, c, 0, 0, 0, 1}, {0.1, 0.2, 0.3}}};
    for (const double side : {40.0, 1.0, 0.1}) {
        const auto face = body(sheet(side, 16));
        const auto points = points_between(seams::of(*face));
        for (const auto &place : places) {
            Scene scene;
            scene.set("sheet", face, place);
            for (Camera camera : cameras) {
                camera.centre = camera.centre + place.shift;
                camera.height *= side / 40;
                std::size_t missed = 0, missed_in_all = 0;
                for (const Vec3 &point : points) {
                    const Vec2 pixel = camera.project(place.point(point), VIEW).at;
                    missed += !scene.pick(camera, VIEW, pixel, 0);
                    missed_in_all += scene.pick_all(camera, VIEW, pixel, 0).size() != 1;
                }
                EXPECT_EQ(missed, 0U) << side << " mm, seen from " << camera.azimuth << ", " << camera.elevation << (camera.perspective ? " in perspective" : "");
                EXPECT_EQ(missed_in_all, 0U) << side << " mm, seen from " << camera.azimuth << ", " << camera.elevation;
            }
        }
    }
}

// What lets no ray through takes nothing beside a face either.
TEST(scene, beside_a_face_there_is_nothing) {
    const Scene scene = with(sheet(40, 16));
    const Camera camera{{}, 0, 90, 80, false}; // 0.1 mm per pixel
    for (int i = -20; i <= 20; ++i) {
        const double along = i;
        for (const auto &[x, y] : {std::pair{20.0, along}, {-20.0, along}, {along, 20.0}, {along, -20.0}}) {
            const bool upright = std::abs(x) == 20;
            const Vec3 out{upright ? std::copysign(1e-6, x) : 0, upright ? 0 : std::copysign(1e-6, y), 0};
            EXPECT_FALSE(scene.pick(camera, VIEW, camera.project(Vec3{x, y, 0} + out, VIEW).at, 0));
        }
    }
}

// Prints times for the documents. Only a limit far above them fails, because these computers are shared.
TEST(scene, half_a_million_triangles) {
    const auto time = [](const auto &work) {
        const auto start = std::chrono::steady_clock::now();
        work();
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    };
    const auto mesh = meshes::ball(50, 354);
    ASSERT_GT(mesh.faces.size(), 500000U);
    Scene scene;
    const double load = time([&] { scene = with(mesh); });
    const Camera camera{{}, 30, 20, 120};
    const double first = time([&] { EXPECT_TRUE(scene.pick(camera, VIEW, {500, 400})); });
    const double next = time([&] {
        for (int i = 0; i < 1000; ++i)
            EXPECT_TRUE(scene.pick(camera, VIEW, {400.0 + i % 100, 300.0 + i / 10.0}));
    }) / 1000;
    std::cout << "500,000 triangles: copied in " << load << " ms, first search " << first << " ms, next " << next << " ms\n";
    if constexpr (!timing::SIMULATOR)
        EXPECT_LT(next, 50);
}

} // namespace
