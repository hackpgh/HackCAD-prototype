// What a section of the view hides, fills and leaves to point at, without a graphics device (R-VIEW-006).
#include "ball_mesh.h"
#include "cut.h"
#include "detail.h"
#include "meshes.h"
#include "scene.h"
#include "seams.h"
#include "solids.h"

#include "../core/timing.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <memory>
#include <numbers>
#include <utility>
#include <vector>

namespace {

using render::Body;
using render::Camera;
using render::Cut;
using render::Kind;
using render::Scene;
using render::Size;
using render::StandardView;
using render::Vec2;
using render::Vec3;

constexpr Size VIEW{1000, 800};

std::shared_ptr<const Body> body(const meshes::Mesh &mesh) { return std::make_shared<Body>(mesh.view()); }

// The closed box of TC-1: 40 mm on every side around the origin, with walls of 2 mm.
std::shared_ptr<const Body> hollow() {
    return body(solids::mesh(solids::cut(solids::block(-20, -20, -20, 40, 40, 40), solids::block(-18, -18, -18, 36, 36, 36))));
}

Vec3 at(const Body::Vertex &v) { return {v.position[0], v.position[1], v.position[2]}; }

// The surface of a cut face; every triangle has to turn the same way, or it would count against the others.
double area(const Body &face, const Vec3 &normal) {
    double sum = 0;
    for (std::size_t i = 0; i < face.triangles.size(); i += 3) {
        const Vec3 a = at(face.vertices[face.triangles[i]]);
        const double part = dot(cross(at(face.vertices[face.triangles[i + 1]]) - a, at(face.vertices[face.triangles[i + 2]]) - a), normal) / 2;
        EXPECT_GE(part, -1e-6);
        sum += part;
    }
    return sum;
}

Scene cut_scene(const std::shared_ptr<const Body> &shape, const Vec3 &through, const Vec3 &normal) {
    Scene scene;
    scene.set("part", shape);
    scene.set_cut(Cut::through(through, normal));
    return scene;
}

const Vec3 FRONT{0, -1, 0}; // hides what is before the plane, seen from the front

} // namespace

TEST(Cut, TheCutFaceOfAHollowBoxIsItsWall) {
    const auto box = hollow();
    for (const Vec3 &normal : {FRONT, Vec3{0, 1, 0}, Vec3{1, 0, 0}, Vec3{0, 0, 1}, normalized(Vec3{0, 0.6, 0.8})}) {
        const auto face = render::cap(*box, Cut::through({0, 0, 0}, normal));
        ASSERT_TRUE(face);
        if (std::max({std::abs(normal.x), std::abs(normal.y), std::abs(normal.z)}) == 1) {
            EXPECT_NEAR(area(*face, normal), 40 * 40 - 36 * 36, 0.01);
        }
        for (const auto &v : face->vertices)
            EXPECT_NEAR(dot(at(v), normal), 0, 0.0011);
    }
}

TEST(Cut, TheCutFaceOfARoundPartHasItsHoles) {
    const auto tube = body(solids::mesh(solids::cut(solids::cylinder(0, 0, 0, 20, 30), solids::cylinder(5, 0, -1, 8, 40))));
    const auto face = render::cap(*tube, Cut::through({0, 0, 11}, {0, 0, 1}));
    ASSERT_TRUE(face);
    EXPECT_NEAR(area(*face, {0, 0, 1}), std::numbers::pi * (400 - 64), 6); // the circles are polygons
}

// A plane in a flat face of the model: a step is cut there, the end of the body is not.
TEST(Cut, APlaneInAFace) {
    const auto stair = body(solids::mesh(solids::join(solids::block(0, 0, 0, 40, 20, 10), solids::block(0, 0, 10, 15, 20, 10))));
    const Scene step = cut_scene(stair, {0, 0, 10}, {0, 0, 1});
    ASSERT_TRUE(step.slice());
    ASSERT_EQ(step.slice()->caps.size(), 1U);
    EXPECT_NEAR(area(*step.slice()->caps.at("part"), {0, 0, 1}), 800, 0.1);
    for (const Vec3 &normal : {Vec3{0, 0, 1}, Vec3{0, 0, -1}}) {
        EXPECT_FALSE(cut_scene(stair, {0, 0, 20}, normal).slice());
        EXPECT_FALSE(cut_scene(stair, {0, 0, 0}, normal).slice());
    }
}

// SCR-SHELL-07 S2.
TEST(Cut, APlaneBesideTheModelLeavesItWhole) {
    const Camera camera{{0, 0, 0}, 0, 0, 100, false};
    for (const double y : {-30.0, 30.0}) {
        const Scene scene = cut_scene(hollow(), {0, y, 0}, FRONT);
        EXPECT_FALSE(scene.slice());
        EXPECT_TRUE(scene.cut());
        const auto hit = scene.pick(camera, VIEW, {500, 400});
        ASSERT_TRUE(hit);
        EXPECT_NEAR(hit->point.y, -20, 1e-3);
    }
}

// C6: from the front one points through what is hidden at the inside of the wall behind; the cut face is nothing to point at.
TEST(Cut, OnlyWhatIsSeenIsFound) {
    Scene scene = cut_scene(hollow(), {0, 0, 0}, FRONT);
    scene.set("hidden", body(meshes::block(-5, -15, -5, 10, 5, 10)));
    const Camera camera{{0, 0, 0}, 0, 0, 100, false};
    const auto pixel = [&](double x, double z) { return camera.project({x, 0, z}, VIEW).at; };
    const auto inside = scene.pick(camera, VIEW, pixel(8, 8));
    ASSERT_TRUE(inside);
    EXPECT_EQ(inside->item.body, "part");
    EXPECT_NEAR(inside->point.y, 18, 1e-3);
    const auto behind = scene.pick(camera, VIEW, pixel(0, 0));
    ASSERT_TRUE(behind);
    EXPECT_EQ(behind->item.body, "part");
    EXPECT_FALSE(scene.pick(camera, VIEW, pixel(19, 3)));
    scene.set_cut(std::nullopt);
    EXPECT_EQ(scene.pick(camera, VIEW, pixel(0, 0))->point.y, -20);
}

// R-VIEW-003.C9: nor does one point through a cut face between two of its triangles.
TEST(Cut, NothingIsSeenBetweenTheTrianglesOfACutFace) {
    const auto shape = solids::cut(solids::block(-20, -20, -20, 40, 40, 40), solids::cylinder(4, 3, -30, 9, 60));
    const std::pair<Vec3, StandardView> cuts[] = {{FRONT, StandardView::front}, {{0, 0, 1}, StandardView::top}, {{1, 0, 0}, StandardView::right}};
    for (const auto &[normal, view] : cuts) {
        const Scene scene = cut_scene(body(solids::mesh(shape)), {0, 0, 0}, normal);
        ASSERT_TRUE(scene.slice());
        const auto found = seams::of(*scene.slice()->caps.at("part").body);
        EXPECT_FALSE(found.sides.empty());
        for (const bool perspective : {false, true}) {
            const Camera camera{{0, 0, 0}, render::direction(view).azimuth, render::direction(view).elevation, 100, perspective};
            for (const auto &[from, to] : found.sides)
                for (const double part : {0.25, 0.5, 0.7})
                    EXPECT_FALSE(scene.pick(camera, VIEW, camera.project(from + (to - from) * part, VIEW).at, 0));
        }
    }
}

TEST(Cut, AnEdgeIsFoundOnlyWhereItIsLeft) {
    Scene scene = cut_scene(body(meshes::block(0, 0, 0, 40, 40, 40)), {0, 20, 0}, FRONT);
    const Camera camera{{20, 20, 20}, 45, 35, 100, false};
    const auto kind = [&](const Vec3 &place) {
        const auto hit = scene.pick(camera, VIEW, camera.project(place, VIEW).at, 3);
        return hit ? std::optional(hit->item.kind) : std::nullopt;
    };
    EXPECT_EQ(kind({40, 30, 40}), Kind::edge);
    EXPECT_NE(kind({40, 10, 40}), Kind::edge);
    EXPECT_NE(kind({40, 0, 40}), Kind::vertex);
    EXPECT_EQ(kind({40, 40, 40}), Kind::vertex);
}

TEST(Cut, ARectangleTakesWhatIsLeftOfABody) {
    Scene scene = cut_scene(body(meshes::block(0, 0, 0, 40, 40, 40)), {10, 0, 0}, {1, 0, 0});
    scene.set("hidden", body(meshes::block(50, 0, 0, 5, 5, 5)));
    const Camera camera{{20, 20, 20}, 0, 0, 200, false};
    const auto rectangle = [&](double from, double to, double low, double high) {
        return render::Rectangle{{camera.project({from, 0, 0}, VIEW).at.x, camera.project({0, 0, high}, VIEW).at.y},
                                 {camera.project({to, 0, 0}, VIEW).at.x, camera.project({0, 0, low}, VIEW).at.y}};
    };
    EXPECT_EQ(scene.inside(camera, VIEW, rectangle(-5, 12, -5, 45), false).size(), 1U); // all that is left
    EXPECT_TRUE(scene.inside(camera, VIEW, rectangle(-5, 8, -5, 45), false).empty());
    EXPECT_EQ(scene.inside(camera, VIEW, rectangle(-5, 8, -5, 45), true).size(), 1U);
    EXPECT_TRUE(scene.inside(camera, VIEW, rectangle(12, 60, -5, 45), true).empty());
}

TEST(Cut, LighterMeshesKeepTheCut) {
    Scene scene = cut_scene(std::make_shared<const Body>(meshes::ball(20, 60, 0, 0, 0).view()), {0, 0, 0}, FRONT);
    const auto light = render::lighten(scene, Camera{{0, 0, 0}, 0, 0, 4000, false}, VIEW, 1000);
    ASSERT_TRUE(light.scene.slice());
    EXPECT_EQ(light.scene.slice(), scene.slice());
}

// C3: what a frame of the drag costs before the graphics device draws it, with 500,000 triangles.
TEST(Cut, TheCutFacesAreQuick) {
    Scene scene = render::ball_scene(100);
    const auto box = *scene.bounds();
    std::vector<double> took;
    for (int i = 0; i < 40; ++i) {
        double x = box.low.x + (box.high.x - box.low.x) * (i + 0.5) / 40;
        took.push_back(timing::best_within(25, [&] {
            const auto begin = std::chrono::steady_clock::now();
            scene.set_cut(Cut::through({x += 0.001, 0, 0}, {1, 0, 0})); // a further try cuts at a place of its own
            EXPECT_TRUE(scene.slice());
            return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
        }));
    }
    const double worst = *std::ranges::max_element(took);
    std::cout << "slowest cut: " << worst << " ms\n";
    if (timing::SLOW_BUILD.empty() && !timing::SIMULATOR)
        EXPECT_LT(worst, 25); // of the 33 ms of a frame
}
