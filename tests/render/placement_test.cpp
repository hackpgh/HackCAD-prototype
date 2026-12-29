// Bodies that share one mesh and stand in several places: the scene must answer as if each had a mesh of its own there (R-ASM-003 C1).
#include "detail.h"
#include "ghosts.h"
#include "meshes.h"
#include "scene.h"

#include <gtest/gtest.h>

#include <atomic>
#include <cmath>
#include <memory>
#include <numbers>
#include <set>

namespace {

using render::Body;
using render::Placed;
using render::Placement;
using render::Scene;
using render::Vec3;

constexpr render::Size SIZE{800, 600};

/** Turned about X by 90 degrees and about Z by 30, then shifted. */
Placement slanted(const Vec3 &shift) {
    const double c = std::cos(std::numbers::pi / 6), s = std::sin(std::numbers::pi / 6);
    return {{c, 0, s, s, 0, -c, 0, 1, 0}, shift};
}

struct Pair {
    std::shared_ptr<const Body> body = std::make_shared<Body>(meshes::block(0, 0, 0, 40, 20, 10, 4).view());
    Scene shared, copied; ///< The same three blocks, as one mesh and as three.

    Pair() {
        const Placement places[] = {{}, slanted({80, 10, 5}), {{-1, 0, 0, 0, -1, 0, 0, 0, 1}, {60, 70, 0}}};
        for (int i = 0; i < 3; ++i) {
            shared.set("b" + std::to_string(i), body, places[i]);
            copied.set("b" + std::to_string(i), render::moved(*body, places[i]));
        }
    }
};

void expect_near(const Vec3 &a, const Vec3 &b, double off) {
    EXPECT_NEAR(a.x, b.x, off);
    EXPECT_NEAR(a.y, b.y, off);
    EXPECT_NEAR(a.z, b.z, off);
}

render::Camera camera() {
    render::Camera made;
    made.centre = {50, 35, 5};
    made.height = 160;
    return made;
}

} // namespace

TEST(Placement, GoesThereAndBackAndNests) {
    const auto at = slanted({3, -4, 5});
    const Vec3 p{1, 2, 3};
    expect_near(at.back(at.point(p)), p, 1e-12);
    const auto inner = slanted({-7, 8, 9});
    expect_near(at.then_inside(inner).point(p), at.point(inner.point(p)), 1e-12);
    EXPECT_TRUE(Placement().then_inside({}).stays());
}

TEST(Placement, OfAPlaneHidesTheSamePoints) {
    const auto at = slanted({3, -4, 5});
    const auto cut = render::Cut::through({10, 0, 2}, {0.6, 0, 0.8});
    for (const Vec3 &p : {Vec3{0, 0, 0}, Vec3{40, 1, 2}, Vec3{-9, 30, 60}})
        EXPECT_NEAR(at.back(cut).ahead(p), cut.ahead(at.point(p)), 1e-9);
}

// trace: R-ASM-003.C1
TEST(SharedMesh, IsPickedWhereEachOneStands) {
    const Pair pair;
    int hits = 0, bodies = 0;
    std::set<std::string> seen;
    for (double x = 5; x < SIZE.width; x += 13)
        for (double y = 5; y < SIZE.height; y += 13) {
            const auto a = pair.shared.pick(camera(), SIZE, {x, y}), b = pair.copied.pick(camera(), SIZE, {x, y});
            ASSERT_EQ(a.has_value(), b.has_value()) << x << ' ' << y;
            if (!a)
                continue;
            ++hits;
            EXPECT_EQ(a->item, b->item) << x << ' ' << y;
            expect_near(a->point, b->point, 1e-3);
            seen.insert(a->item.body);
        }
    bodies = int(seen.size());
    EXPECT_GT(hits, 100);
    EXPECT_EQ(bodies, 3);
}

TEST(SharedMesh, HasTheBoundsAndTheBoxOfEachOne) {
    const Pair pair;
    const auto a = pair.shared.bounds(), b = pair.copied.bounds();
    ASSERT_TRUE(a && b);
    expect_near(a->low, b->low, 1e-3);
    expect_near(a->high, b->high, 1e-3);
    for (const bool crossed : {false, true})
        for (const render::Rectangle &area : {render::Rectangle{{100, 100}, {500, 450}}, render::Rectangle{{300, 200}, {420, 330}}})
            EXPECT_EQ(pair.shared.inside(camera(), SIZE, area, crossed), pair.copied.inside(camera(), SIZE, area, crossed));
}

TEST(SharedMesh, IsCutWhereEachOneStands) {
    Pair pair;
    const auto cut = render::Cut::through({50, 38, 5}, {0, 0, 1});
    pair.shared.set_cut(cut);
    pair.copied.set_cut(cut);
    const auto *a = pair.shared.slice(), *b = pair.copied.slice();
    ASSERT_TRUE(a && b);
    ASSERT_EQ(a->caps.size(), b->caps.size());
    ASSERT_GE(a->caps.size(), 2U);
    for (const auto &[id, cap] : a->caps) {
        const auto there = render::box_of(cap), expected = render::box_of(b->caps.at(id));
        expect_near(there.low, expected.low, 1e-3);
        expect_near(there.high, expected.high, 1e-3);
    }
}

TEST(SharedMesh, HidesItsOutlinesLikeCopies) {
    const Pair pair;
    const std::atomic<bool> stop = false;
    const auto length = [](const render::Lines &lines) {
        double all = 0;
        for (const auto &line : lines)
            for (std::size_t i = 1; i < line.size(); ++i)
                all += render::length(line[i] - line[i - 1]);
        return all;
    };
    const auto a = length(render::find_ghosts(pair.shared, stop).outlines), b = length(render::find_ghosts(pair.copied, stop).outlines);
    EXPECT_GT(b, 1);
    EXPECT_NEAR(a, b, b * 1e-3);
}

// trace: R-ASM-003.C1
TEST(SharedMesh, IsLightenedOnceForAll) {
    const auto ball = std::make_shared<Body>(meshes::ball(20, 200).view());
    Scene scene;
    for (int i = 0; i < 50; ++i)
        scene.set("ball" + std::to_string(i), ball, {{1, 0, 0, 0, 1, 0, 0, 0, 1}, {i * 50.0, 0, 0}});
    ASSERT_GT(ball->levels().size(), 1U);
    std::set<const Body *> meshes;
    for (const auto &[id, placed] : scene.bodies())
        for (const auto &level : placed->levels())
            meshes.insert(level.body.get());
    EXPECT_EQ(meshes.size(), ball->levels().size());
}

TEST(SharedMesh, MovedCopyKeepsEveryPieceOfItsCurves) {
    const Body body(meshes::block(0, 0, 0, 40, 20, 10, 4).view());
    const auto copy = render::moved(body, slanted({5, 5, 5}));
    ASSERT_EQ(copy->segments.size(), body.segments.size());
    for (std::size_t edge = 0; edge < body.edges.size(); ++edge)
        EXPECT_EQ(copy->edges[edge].count, body.edges[edge].count) << edge;
}
