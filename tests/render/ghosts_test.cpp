// Which lines of the top of a model the bottom view shows through it (R-VIEW-004 C4), without a window or a graphics device.
#include "ghosts.h"
#include "solids.h"

#include "../core/timing.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <iostream>
#include <memory>
#include <thread>

namespace {

using render::Body;
using render::Ghosts;
using render::Lines;
using render::Scene;
using render::Vec3;
using solids::block;
using solids::cut;
using solids::cylinder;
using solids::join;

Scene with(const kernel::Shape &shape) {
    Scene scene;
    scene.set("part", std::make_shared<Body>(solids::mesh(shape).view()));
    return scene;
}

Ghosts ghosts(const Scene &scene) { return render::find_ghosts(scene, std::atomic<bool>(false)); }
Ghosts ghosts(const kernel::Shape &shape) { return ghosts(with(shape)); }

double total(const Lines &lines) {
    double all = 0;
    for (const auto &line : lines)
        for (std::size_t i = 0; i + 1 < line.size(); ++i)
            all += length(line[i + 1] - line[i]);
    return all;
}

render::Bounds around(const Lines &lines) {
    render::Bounds box{{1e9, 1e9, 1e9}, {-1e9, -1e9, -1e9}};
    for (const auto &line : lines) {
        for (const auto &p : line) {
            box.low = {std::min(box.low.x, p.x), std::min(box.low.y, p.y), std::min(box.low.z, p.z)};
            box.high = {std::max(box.high.x, p.x), std::max(box.high.y, p.y), std::max(box.high.z, p.z)};
        }
    }
    return box;
}

void expect_near(const Vec3 &a, const Vec3 &b, double by = 1e-3) {
    EXPECT_NEAR(a.x, b.x, by);
    EXPECT_NEAR(a.y, b.y, by);
    EXPECT_NEAR(a.z, b.z, by);
}

// A plate of 100 x 60 x 10 mm.
kernel::Shape plate() { return block(0, 0, 0, 100, 60, 10); }

TEST(ghosts, a_plain_plate_has_none) { EXPECT_TRUE(ghosts(plate()).empty()); }

TEST(ghosts, nothing_gives_none) { EXPECT_TRUE(ghosts(Scene{}).empty()); }

TEST(ghosts, a_block_on_the_top_is_an_outline_once) {
    const auto found = ghosts(join(plate(), block(10, 40, 10, 20, 10, 8)));
    EXPECT_TRUE(found.pockets.empty());
    EXPECT_NEAR(total(found.outlines), 60, 0.01); // its foot; the rim right above it would be the same lines again
    const auto box = around(found.outlines);
    expect_near(box.low, {10, 40, 10});
    expect_near(box.high, {30, 50, 10});
}

TEST(ghosts, a_slot_is_a_pocket_once) {
    const auto found = ghosts(cut(plate(), block(50, 10, 6, 40, 6, 10)));
    EXPECT_TRUE(found.outlines.empty());
    EXPECT_NEAR(total(found.pockets), 92, 0.01);
    const auto box = around(found.pockets);
    expect_near(box.low, {50, 10, 6}); // its floor, which is nearer to the eye than its rim
    expect_near(box.high, {90, 16, 6});
}

TEST(ghosts, a_blind_hole_is_a_pocket_and_a_through_hole_is_seen_anyway) {
    const auto blind = ghosts(cut(plate(), cylinder(20, 15, 4, 5, 10)));
    EXPECT_TRUE(blind.outlines.empty());
    EXPECT_NEAR(total(blind.pockets), 2 * 3.14159 * 5, 0.2);
    EXPECT_TRUE(ghosts(cut(plate(), cylinder(20, 15, -1, 5, 12))).empty());
}

TEST(ghosts, a_counterbore_is_hidden_around_its_hole) {
    const auto found = ghosts(cut(cut(plate(), cylinder(20, 15, -1, 3, 12)), cylinder(20, 15, 6, 6, 10)));
    EXPECT_TRUE(found.outlines.empty());
    EXPECT_NEAR(total(found.pockets), 2 * 3.14159 * 6, 0.2);
}

TEST(ghosts, what_is_on_the_bottom_is_none) {
    auto shape = cut(plate(), block(50, 10, -1, 40, 6, 5));  // a slot from below
    shape = join(shape, block(10, 40, -5, 20, 10, 5));       // a foot
    EXPECT_TRUE(ghosts(shape).empty());
}

TEST(ghosts, a_channel_across_is_a_pocket_and_a_step_an_outline) {
    const auto channel = ghosts(cut(plate(), block(-1, 20, 5, 102, 8, 10)));
    EXPECT_TRUE(channel.outlines.empty());
    EXPECT_NEAR(total(channel.pockets), 200, 0.1); // its ends lie on the outline of the plate, which can be seen
    const auto step = ghosts(cut(plate(), block(40, -1, 5, 61, 62, 10)));
    EXPECT_TRUE(step.pockets.empty());
    EXPECT_NEAR(total(step.outlines), 60, 0.1);
}

TEST(ghosts, only_the_hidden_part_of_an_edge) {
    // A ridge along the plate, over a window through which half of it can be seen.
    const auto ridge = block(0, 28, 10, 100, 4, 5);
    const auto found = ghosts(join(cut(plate(), block(50, 10, -1, 30, 40, 12)), ridge));
    double longest = 0;
    for (const auto &line : found.outlines) {
        for (std::size_t i = 0; i + 1 < line.size(); ++i) {
            const double from = std::min(line[i].x, line[i + 1].x), to = std::max(line[i].x, line[i + 1].x);
            EXPECT_TRUE(to <= 50.1 || from >= 79.9) << from << " to " << to; // the window is from 50 to 80
            longest = std::max(longest, to - from);
        }
    }
    EXPECT_NEAR(longest, 50, 0.1);
}

TEST(ghosts, a_body_on_another_is_a_ghost_too) {
    Scene scene = with(plate());
    scene.set("lid", std::make_shared<Body>(solids::mesh(block(10, 10, 12, 20, 20, 3)).view()));
    const auto found = ghosts(scene);
    EXPECT_TRUE(found.pockets.empty());
    EXPECT_NEAR(total(found.outlines), 80, 0.01);
}

TEST(ghosts, stops_when_nobody_wants_it) {
    EXPECT_TRUE(render::find_ghosts(with(cut(plate(), block(50, 10, 6, 40, 6, 10))), std::atomic<bool>(true)).empty());
}

TEST(ghosts, the_search_works_beside_the_view) {
    // The view may ask what is under the pointer while another thread looks for the ghosts of the same bodies.
    const Scene scene = with(cut(plate(), cylinder(20, 15, 4, 5, 10)));
    const Scene copy = scene;
    std::thread other([&copy] { (void)ghosts(copy); });
    for (int i = 0; i < 200; ++i)
        EXPECT_TRUE(scene.first_along({{50, 30, -5}, {0, 0, 1}}, 100));
    other.join();
}

TEST(ghosts, many_features_in_bounded_time) {
    auto shape = block(0, 0, 0, 400, 400, 10);
    auto tools = cylinder(20, 20, 4, 5, 10);
    for (int i = 1; i < 100; ++i)
        tools = join(tools, cylinder(20 + 40.0 * (i % 10), 20 + 40.0 * (i / 10), 4, 5, 10));
    const Scene scene = with(cut(shape, tools));
    auto found = ghosts(scene);
    const double took = timing::best_within(1000, [&] {
        const auto start = std::chrono::steady_clock::now();
        found = ghosts(scene);
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    });
    const auto dashed = std::chrono::steady_clock::now();
    const auto body = render::dashes(found.pockets, 1, 0.8);
    std::cout << "100 blind holes: " << took << " ms, dashes "
              << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - dashed).count() << " ms\n";
    EXPECT_EQ(found.pockets.size(), 100U);
    if (timing::SLOW_BUILD.empty() && !timing::SIMULATOR) // on a thread of its own, so a second would only be a late ghost
        EXPECT_LT(took, 1000);
}

double drawn(const Body &body) {
    double all = 0;
    for (const auto &s : body.segments)
        all += length(Vec3{s.to[0], s.to[1], s.to[2]} - Vec3{s.from[0], s.from[1], s.from[2]});
    return all;
}

TEST(dashes, begin_and_end_with_a_dash) {
    const auto body = render::dashes({{{0, 0, 0}, {100, 0, 0}}}, 5, 5);
    ASSERT_TRUE(body);
    EXPECT_EQ(body->bounds.low.x, 0);
    EXPECT_NEAR(body->bounds.high.x, 100, 1e-4);
    EXPECT_NEAR(double(body->segments.size()), 10, 1);
    EXPECT_NEAR(drawn(*body), 52, 2);
}

TEST(dashes, go_round_corners) {
    const auto body = render::dashes({{{0, 0, 0}, {7, 0, 0}, {7, 7, 0}}}, 2, 2);
    ASSERT_TRUE(body);
    EXPECT_NEAR(drawn(*body), 8, 1);
    EXPECT_NEAR(body->bounds.high.y, 7, 1e-4);
}

TEST(dashes, a_short_line_stays_whole_and_none_give_nothing) {
    EXPECT_NEAR(drawn(*render::dashes({{{0, 0, 0}, {1, 0, 0}}}, 5, 5)), 1, 1e-6);
    EXPECT_FALSE(render::dashes({}, 5, 5));
    EXPECT_FALSE(render::dashes({{{1, 1, 1}, {1, 1, 1}}}, 5, 5));
}

TEST(dashes, are_never_too_many) {
    EXPECT_LE(render::dashes({{{0, 0, 0}, {1000, 0, 0}}}, 1e-6, 1e-6)->segments.size(), 20001U);
}

} // namespace
