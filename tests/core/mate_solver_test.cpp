#include "core/assembly/solver.h"

#include "core/kernel/motion.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

#include "timing.h"

namespace {

using assembly::solver::Assembly;
using assembly::solver::Drive;
using assembly::solver::Link;
using assembly::solver::Solved;
using assembly::solver::Type;
using assembly::solver::Values;
using kernel::Motion;
using kernel::Vec3;

constexpr double DEGREE = std::numbers::pi / 180;

Motion at(double x, double y, double z, double turned = 0) {
    const double c = std::cos(turned * DEGREE), s = std::sin(turned * DEGREE);
    return {.turn = {c, -s, 0, s, c, 0, 0, 0, 1}, .shift = {x, y, z}};
}
Link link_of(std::size_t still, std::size_t moving, Type type, const Motion &on_still, const Motion &on_moving, const Values &values = {}) {
    Link result;
    result.still = still;
    result.moving = moving;
    result.type = type;
    result.on_still = on_still;
    result.on_moving = on_moving;
    result.values = values;
    return result;
}
/** The assembly after a solve, to go on from. */
Assembly after(Assembly before, const Solved &solved) {
    before.bodies = solved.bodies;
    for (std::size_t i = 0; i < before.links.size(); ++i)
        before.links[i].values = solved.values[i];
    return before;
}
Vec3 point(const Motion &motion, const Vec3 &p) {
    const auto &t = motion.turn;
    return {t[0] * p.x + t[1] * p.y + t[2] * p.z + motion.shift.x, t[3] * p.x + t[4] * p.y + t[5] * p.z + motion.shift.y,
            t[6] * p.x + t[7] * p.y + t[8] * p.z + motion.shift.z};
}
double between(const Vec3 &a, const Vec3 &b) { return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z); }

TEST(mate_solver, each_joint_moves_only_as_it_allows) {
    // One block that stays still and a cube, joined 10 mm above the origin; the cube is drawn to a place it cannot reach whole.
    const Vec3 corner{5, 5, 5};
    const Vec3 to{25, -10, 40};
    for (const auto type : {Type::fastened, Type::slider, Type::revolute, Type::cylindrical, Type::planar, Type::ball}) {
        const Assembly block{.bodies = {at(0, 0, 0), at(0, 0, 10)}, .links = {link_of(0, 1, type, at(0, 0, 10), at(0, 0, 0))}};
        const auto solved = pull(block, {{.body = 1, .point = corner, .to = to}});
        ASSERT_TRUE(solved.holds);
        auto moved = solved.bodies[1];
        moved.shift.z -= 10;
        const auto miss = miss_at(block.links[0], moved);
        EXPECT_LT(miss.way, 1e-6) << static_cast<int>(type);
        EXPECT_LT(miss.turn, 1e-6) << static_cast<int>(type);
        const auto grabbed = point(solved.bodies[1], corner);
        const double left = between(grabbed, to), before = between(point(block.bodies[1], corner), to);
        if (type == Type::fastened)
            EXPECT_NEAR(left, before, 1e-9);
        else
            EXPECT_LT(left, before - 1);
        if (type == Type::slider)
            EXPECT_NEAR(solved.values[0][0], 25, 1e-6);
        if (type == Type::cylindrical)
            EXPECT_NEAR(grabbed.z, 40, 1e-6);
        if (type == Type::planar)
            EXPECT_NEAR(std::hypot(grabbed.x - to.x, grabbed.y - to.y), 0, 1e-6);
    }
}

TEST(mate_solver, free_movements_are_counted) {
    const std::vector<std::pair<Type, std::size_t>> all{{Type::fastened, 0}, {Type::slider, 1}, {Type::revolute, 1},
                                                        {Type::cylindrical, 2}, {Type::planar, 3}, {Type::ball, 3}};
    for (const auto &[type, count] : all) {
        const Assembly block{.bodies = {at(0, 0, 0), at(0, 0, 10), at(0, 0, 0)}, .links = {link_of(0, 1, type, at(0, 0, 10), at(0, 0, 0))}};
        EXPECT_EQ(free_movements(block), (std::vector<std::size_t>{0, count, 6}));
    }
}

TEST(mate_solver, a_joint_works_from_either_side) {
    // The still body is the one that the joint calls moving.
    Assembly drawer{.bodies = {at(0, 0, 0), at(3, 0, 0)}, .links = {link_of(1, 0, Type::slider, at(0, 0, 0), at(3, 0, 0))}};
    drawer.links[0].ranges[0] = {-20, 0};
    const auto solved = pull(drawer, {{.body = 1, .point = {}, .to = {50, 0, 100}}});
    ASSERT_TRUE(solved.holds);
    EXPECT_NEAR(solved.bodies[1].shift.z, 20, 1e-9);
    EXPECT_NEAR(solved.bodies[1].shift.x, 3, 1e-9);
    EXPECT_NEAR(solved.values[0][0], -20, 1e-9);
    EXPECT_NEAR(solved.bodies[0].shift.z, 0, 1e-12);
}

TEST(mate_solver, a_drag_stops_at_the_limits_in_one_step) {
    Assembly rail{.bodies = {at(0, 0, 0), at(0, 0, 100), at(7, 0, 100)}, .links = {link_of(0, 1, Type::slider, at(0, 0, 0), at(0, 0, 0), {100}), link_of(1, 2, Type::fastened, at(7, 0, 0), at(0, 0, 0))}};
    rail.links[0].ranges[0] = {0, 500};
    const auto down = pull(rail, {{.body = 2, .point = {}, .to = {7, 0, -300}}});
    EXPECT_EQ(down.values[0][0], 0);
    EXPECT_NEAR(down.bodies[2].shift.z, 0, 1e-9);
    const auto up = pull(after(rail, down), {{.body = 2, .point = {}, .to = {7, 0, 2000}}});
    EXPECT_EQ(up.values[0][0], 500);
    EXPECT_NEAR(up.bodies[1].shift.z, 500, 1e-9);
    // Limits that leave the part outside bring it to the nearest one.
    auto shorter = after(rail, up);
    shorter.links[0].ranges[0].highest = 300;
    EXPECT_EQ(settle(shorter).values[0][0], 300);
    // A drive past a limit stops at it as well.
    EXPECT_EQ(drive(shorter, {Drive{0, 0, 450}}).values[0][0], 300);
}

TEST(mate_solver, a_ball_joint_keeps_its_limits) {
    Assembly ball{.bodies = {at(0, 0, 0), at(0, 0, 0)}, .links = {link_of(0, 1, Type::ball, at(0, 0, 0), at(0, 0, 0))}};
    ball.links[0].ranges[0] = {-30, 30};
    ball.links[0].ranges[1] = {-30, 30};
    const auto solved = pull(ball, {{.body = 1, .point = {0, 0, 50}, .to = {0, -100, 0}}});
    ASSERT_TRUE(solved.holds);
    EXPECT_NEAR(solved.values[0][0], 30, 1e-4);
    EXPECT_NEAR(solved.values[0][1], 0, 1e-4);
    const auto tip = point(solved.bodies[1], {0, 0, 50});
    EXPECT_NEAR(tip.y, -25, 1e-3);
    EXPECT_NEAR(std::hypot(tip.x, tip.y, tip.z), 50, 1e-9);
}

/** A crank of 6, a coupler of 30, a rocker of 18 and a ground of 28 mm, closed at a crank angle of 60 degrees. */
Assembly four_bar() {
    const double x = 6 * std::cos(60 * DEGREE), y = 6 * std::sin(60 * DEGREE);
    const double dx = 28 - x, dy = -y, d = std::hypot(dx, dy);
    const double coupler = std::atan2(dy, dx) + std::acos((30. * 30 + d * d - 18. * 18) / (2 * 30 * d));
    const double px = x + 30 * std::cos(coupler), py = y + 30 * std::sin(coupler);
    const double rocker = std::atan2(py, px - 28) / DEGREE;
    return {.bodies = {at(0, 0, 0), at(0, 0, 0, 60), at(x, y, 0, coupler / DEGREE), at(28, 0, 0, rocker)},
            .links = {link_of(0, 1, Type::revolute, at(0, 0, 0), at(0, 0, 0), {60}),
                      link_of(1, 2, Type::revolute, at(6, 0, 0), at(0, 0, 0), {coupler / DEGREE - 60}),
                      link_of(0, 3, Type::revolute, at(28, 0, 0), at(0, 0, 0), {rocker}),
                      link_of(2, 3, Type::revolute, at(30, 0, 0), at(18, 0, 0), {rocker - coupler / DEGREE})}};
}

TEST(mate_solver, a_four_bar_goes_round_on_its_side) {
    auto bar = four_bar();
    const auto start = bar;
    double lowest = 1e9, highest = -1e9;
    for (const int way : {5, -5})
        for (int i = 0; i < 72; ++i) {
            const auto solved = drive(bar, {Drive{0, 0, bar.links[0].values[0] + way}});
            ASSERT_TRUE(solved.holds && solved.arrived);
            bar = after(bar, solved);
            EXPECT_LT(between(point(bar.bodies[2], {30, 0, 0}), point(bar.bodies[3], {18, 0, 0})), 1e-6);
            lowest = std::min(lowest, bar.links[2].values[0]);
            highest = std::max(highest, bar.links[2].values[0]);
        }
    EXPECT_GT(lowest, 60); // never to the other side, where the rocker hangs below the ground
    EXPECT_LT(highest, 150);
    for (std::size_t i = 0; i < bar.bodies.size(); ++i)
        EXPECT_LT(between(point(bar.bodies[i], {10, 0, 0}), point(start.bodies[i], {10, 0, 0})), 1e-6);
    EXPECT_EQ(free_movements(bar), (std::vector<std::size_t>{0, 1, 1, 1}));
    EXPECT_TRUE(not_needed(bar).empty());
}

TEST(mate_solver, a_mechanism_that_cannot_go_on_stops) {
    auto bar = four_bar();
    // The rocker swings between two ends; driven past one of them it stops there.
    const auto solved = drive(bar, {Drive{2, 0, 170}});
    EXPECT_TRUE(solved.holds);
    EXPECT_FALSE(solved.arrived);
    EXPECT_NEAR(solved.values[2][0], 121.855, 0.1);
    const auto closed = after(bar, solved);
    EXPECT_LT(between(point(closed.bodies[2], {30, 0, 0}), point(closed.bodies[3], {18, 0, 0})), 1e-3);
}

TEST(mate_solver, joints_that_contradict_are_named_and_nothing_else) {
    // Two bodies on sliders beside the matter, and a carriage that a fixed joint holds 10 mm beside its line.
    Assembly rail{.bodies = {at(0, 0, 0), at(0, 0, 0), at(50, 0, 0), at(60, 0, 0)},
                  .links = {link_of(0, 2, Type::slider, at(50, 0, 0), at(0, 0, 0)), link_of(0, 1, Type::slider, at(0, 0, 0), at(0, 0, 0)),
                            link_of(2, 3, Type::fastened, at(10, 0, 0), at(0, 0, 0)), link_of(0, 1, Type::fastened, at(10, 0, 0), at(0, 0, 0))}};
    const auto solved = settle(rail);
    EXPECT_FALSE(solved.holds);
    EXPECT_EQ(solved.bodies[1].shift.x, 0);
    EXPECT_EQ(contradiction(rail, 3), (std::vector<std::size_t>{1, 3}));
    // A second slider on the same line says nothing new.
    rail.links[3] = link_of(0, 1, Type::slider, at(0, 0, 0), at(0, 0, 0));
    EXPECT_TRUE(settle(rail).holds);
    EXPECT_TRUE(contradiction(rail, 3).empty());
    EXPECT_EQ(not_needed(rail), (std::vector<std::size_t>{3}));
    EXPECT_EQ(free_movements(rail), (std::vector<std::size_t>{0, 1, 1, 1}));
}

TEST(mate_solver, a_contradiction_round_a_loop_names_each_joint_of_it) {
    // Three blocks in a ring of fixed joints that ends 5 mm beside where it began.
    const Assembly ring{.bodies = {at(0, 0, 0), at(10, 0, 0), at(20, 0, 0), at(90, 0, 0)},
                        .links = {link_of(0, 1, Type::fastened, at(10, 0, 0), at(0, 0, 0)), link_of(1, 2, Type::fastened, at(10, 0, 0), at(0, 0, 0)),
                                  link_of(0, 3, Type::planar, at(0, 0, 0), at(0, 0, 0)), link_of(0, 2, Type::fastened, at(25, 0, 0), at(0, 0, 0))}};
    EXPECT_FALSE(settle(ring).holds);
    EXPECT_EQ(contradiction(ring, 3), (std::vector<std::size_t>{0, 1, 3}));
}

TEST(mate_solver, limits_can_contradict_too) {
    Assembly rail{.bodies = {at(0, 0, 0), at(0, 0, 0)}, .links = {link_of(0, 1, Type::slider, at(0, 0, 0), at(0, 0, 0)), link_of(0, 1, Type::slider, at(0, 0, 0), at(0, 0, 0))}};
    rail.links[0].ranges[0] = {0, 10};
    rail.links[1].ranges[0] = {20, 30};
    EXPECT_FALSE(settle(rail).holds);
    EXPECT_EQ(contradiction(rail, 1), (std::vector<std::size_t>{0, 1}));
    rail.links[1].ranges[0] = {5, 30};
    const auto solved = settle(rail);
    EXPECT_TRUE(solved.holds);
    EXPECT_NEAR(solved.values[0][0], 5, 1e-6);
    EXPECT_TRUE(not_needed(rail).empty()); // it has limits of its own
}

TEST(mate_solver, bodies_that_do_not_hang_on_the_still_one_have_a_root) {
    const Assembly loose{.bodies = {at(0, 0, 0), at(5, 0, 0), at(5, 0, 9), at(0, 0, 0)}, .links = {link_of(2, 1, Type::slider, at(0, 0, -9), at(0, 0, 0))}};
    EXPECT_EQ(roots(loose), (std::vector<std::size_t>{0, 2, 2, 3}));
    EXPECT_EQ(joined_to(loose, 1, false), (std::vector<std::size_t>{1, 2}));
    EXPECT_EQ(joined_to(loose, 1, true), (std::vector<std::size_t>{1}));
    const auto solved = pull(loose, {{.body = 1, .point = {}, .to = {50, 0, 30}}});
    EXPECT_NEAR(solved.bodies[1].shift.x, 5, 1e-9);
    EXPECT_NEAR(solved.bodies[1].shift.z, 30, 1e-7);
    EXPECT_NEAR(solved.bodies[2].shift.z, 9, 1e-12);
}

TEST(mate_solver, five_hundred_parts_follow_a_drag) {
    using Clock = std::chrono::steady_clock;
    // A chain of hinges is the hardest: its end hangs on every joint.
    Assembly chain;
    for (std::size_t i = 0; i < 500; ++i) {
        chain.bodies.push_back(at(10 * static_cast<double>(i), 0, 0));
        if (i > 0)
            chain.links.push_back(link_of(i - 1, i, Type::revolute, at(10, 0, 0), at(0, 0, 0)));
    }
    Solved solved;
    const double took = timing::best_within(200, [&] {
        const auto start = Clock::now();
        solved = pull(chain, {{.body = 499, .point = {}, .to = {4000, 300, 0}}});
        return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    });
    ASSERT_TRUE(solved.holds);
    EXPECT_LT(between(solved.bodies[499].shift, {4000, 300, 0}), 0.01);
    RecordProperty("milliseconds", std::to_string(took));
    EXPECT_LT(took, 200) << "a drag has 33 ms for a step";
}

} // namespace
