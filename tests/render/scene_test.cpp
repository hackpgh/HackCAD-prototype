// What is under the pointer, without a window or a graphics device (R-VIEW-003).
#include "meshes.h"
#include "scene.h"

#include "../core/timing.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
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
