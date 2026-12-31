// The ways of a bit that makes holes (R-CAM-013, R-CAM-014 C1): on the examples of the test cases and over holes, bits and depths by chance.
#include "core/cam/feeds.h"
#include "core/cam/hole_path.h"
#include "core/cam/pen.h"
#include "core/cam/space.h"
#include "milled.h"
#include "random_shapes.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace core::cam;
using core::cutting::Point;
using milled::Blank;
using milled::End;

const auto never = [] { return false; };

/** The widest and the narrowest that the hole got at a height, measured from its middle in all directions; ways farther off are those of others. */
std::pair<double, double> measured(const Path &path, const End &end, Point centre, double z, double around = 1e3) {
    double most = 0, least = 1e300;
    for (int i = 0; i < 72; ++i) {
        const double angle = i * std::numbers::pi / 36;
        const Point way{std::cos(angle), std::sin(angle)};
        double reach = 0;
        milled::walk(path, 0.02, [&](const Move &, Point p, double tip) {
            if (tip > z || apart(p, centre) > around)
                return;
            const double wide = std::min(end.radius, end.tip + (z - tip) * end.slope);
            const Point off = p - centre;
            const double along = off.x * way.x + off.y * way.y, beside = off.x * way.y - off.y * way.x;
            if (std::abs(beside) < wide)
                reach = std::max(reach, along + std::sqrt(wide * wide - beside * beside));
        });
        most = std::max(most, reach);
        least = std::min(least, reach);
    }
    return {2 * least, 2 * most};
}

} // namespace

// tests: R-CAM-013/TC-3
TEST(hole_path, a_deep_hole_is_drilled_in_pecks) {
    const auto path = drill({{{5, 5}, -20}}, 0, 9, never);
    double bottom = 0;
    int out = 0;
    for (std::size_t i = 1; i < path.moves.size(); ++i) {
        const auto &from = path.moves[i - 1], &move = path.moves[i];
        if (move.motion == Motion::plunge) {
            EXPECT_LE(bottom - move.z, 9 + 1e-9);
            bottom = move.z;
        } else if (from.motion == Motion::plunge && i + 1 < path.moves.size()) {
            EXPECT_DOUBLE_EQ(move.z, 2) << "comes out to 2 mm above the blank";
            ++out;
        }
    }
    EXPECT_DOUBLE_EQ(bottom, -20);
    EXPECT_EQ(path.layers, 3);
    EXPECT_EQ(out, 2);
}

TEST(hole_path, a_short_hole_is_drilled_at_once) {
    const auto path = drill({{{0, 0}, -9}}, 0, 9, never);
    EXPECT_EQ(path.layers, 1);
    EXPECT_EQ(std::ranges::count(path.moves, Motion::plunge, &Move::motion), 1);
}

// tests: R-CAM-013/TC-2
TEST(hole_path, a_bored_hole_is_as_wide_as_asked) {
    const double wide = 22.0105;
    const Cutter bit{.radius = 3.175};
    const auto path = bore({{{0, 0}, -10}}, wide / 2, bit, 0, 2, 2.5, never);
    ASSERT_EQ(path.problem, "");
    const auto [least, most] = measured(path, End::flat(bit.radius), {0, 0}, -5);
    EXPECT_NEAR(least, wide, 0.005);
    EXPECT_NEAR(most, wide, 0.005);
    // The last way round has only 0.1 mm to take.
    auto before = path;
    const auto last = std::ranges::find_if(path.moves.rbegin(), path.moves.rend(), [](const Move &move) { return move.motion == Motion::plunge; });
    before.moves.resize(static_cast<std::size_t>(path.moves.rend() - last) - 1);
    EXPECT_NEAR(measured(before, End::flat(bit.radius), {0, 0}, -5).second, wide - 0.2, 0.006);
}

// tests: R-CAM-014/TC-2
TEST(hole_path, a_countersink_is_as_wide_as_the_head) {
    for (const auto &[angle, tip] : {std::pair{90.0, 4.90}, {82.0, 5.64}})
        for (const bool straight : {true, false}) {
            const Cone cone{.angle = angle, .radius = 6.35, .centre_cutting = straight};
            const double depth = cone.depth_for(9.8);
            EXPECT_NEAR(depth, tip, 0.005);
            const auto path = sink({{{0, 0}, 4.9, 0, -depth}}, cone, 0, never);
            const auto [least, most] = measured(path, End::cone(cone), {0, 0}, 0);
            EXPECT_NEAR(least, 9.8, 0.05) << angle << straight;
            EXPECT_NEAR(most, 9.8, 0.05) << angle << straight;
        }
}

TEST(hole_path, a_tap_comes_up_as_slowly_as_it_goes_down) {
    const auto path = tap({{{0, 0}, -12}, {{20, 0}, -12}}, 0, never);
    for (std::size_t i = 1; i < path.moves.size(); ++i)
        if (path.moves[i].motion == Motion::rapid)
            EXPECT_GE(std::min(path.moves[i].z, path.moves[i - 1].z), 2);
    EXPECT_EQ(std::ranges::count(path.moves, Motion::plunge, &Move::motion), 4);
}

TEST(hole_path, holes_follow_the_nearest_in_any_order_they_are_given) {
    std::vector<Down> places;
    for (int i = 0; i < 12; ++i)
        places.push_back({{static_cast<double>(i % 4) * 10, static_cast<double>(i / 4) * 10}, -5});
    const auto first = in_turn(places);
    random_shapes::Source chance(3);
    for (int i = 0; i < 20; ++i) {
        for (std::size_t k = places.size() - 1; k > 0; --k)
            std::swap(places[k], places[static_cast<std::size_t>(chance.below(static_cast<int>(k) + 1))]);
        const auto again = in_turn(places);
        for (std::size_t k = 0; k < again.size(); ++k)
            EXPECT_EQ(apart(again[k].at, first[k].at), 0);
    }
    for (std::size_t k = 1; k < first.size(); ++k)
        EXPECT_LE(apart(first[k].at, first[k - 1].at), 10 + 1e-9);
}

/** Holes by chance: no fast move meets material, a bit that cannot cut downwards is never pushed down, and the hole is as wide and deep as asked. */
class RandomHoles : public testing::TestWithParam<unsigned> {
  protected:
    random_shapes::Source chance{GetParam()};
    double pick(double low, double high) { return chance.from(low, high); }
    std::vector<Down> places(double apart_by, double deep) {
        std::vector<Down> result;
        for (int i = 0; i < 3; ++i)
            result.push_back({{(i + 0.5) * apart_by + pick(-0.2, 0.2), apart_by / 2}, -deep * pick(0.4, 1)});
        return in_turn(result);
    }
};

TEST_P(RandomHoles, drills_without_a_rapid_through_material) {
    const double diameter = pick(1, 10), deep = pick(1, 45);
    const auto holes = places(diameter + 3, deep);
    const auto path = drill(holes, 0, PECK * diameter, never);
    Blank blank({-2, -2}, {3 * (diameter + 3) + 2, diameter + 5}, 0);
    const auto seen = milled::mill(blank, path, End::point(diameter, 118));
    EXPECT_EQ(seen.rapid, 0);
    EXPECT_NEAR(seen.lowest, std::ranges::min_element(holes, {}, &Down::tip)->tip, 1e-9);
    double bottom = 0;
    for (const auto &move : path.moves) {
        if (move.motion == Motion::rapid && move.z >= CLEARANCE)
            bottom = 0;
        if (move.motion != Motion::plunge)
            continue;
        EXPECT_LE(bottom - move.z, 3 * diameter + 1e-6);
        bottom = move.z;
    }
}

TEST_P(RandomHoles, bores_without_pushing_the_bit_down) {
    const double radius = pick(0.5, 6);
    const double hole = radius + pick(0.15, 12), deep = pick(1, 20), per_pass = pick(0.5, 6);
    const bool centre = GetParam() % 3 == 0;
    const Cutter bit{.radius = radius, .centre_cutting = centre};
    const auto holes = places(2 * hole + 2, deep);
    const auto path = bore(holes, hole, bit, 0, per_pass, radius * pick(0.2, 1.7), never);
    if (!path.problem.empty()) {
        EXPECT_FALSE(centre) << path.problem;
        EXPECT_LT(2 * (hole - SPRING - radius), radius + 0.01) << "refused only where it has no room for a slope";
        return;
    }
    Blank blank({-1, -1}, {3 * (2 * hole + 2) + 1, 2 * hole + 3}, 0);
    const auto seen = milled::mill(blank, path, End::flat(radius));
    EXPECT_EQ(seen.rapid, 0);
    if (!centre)
        EXPECT_LT(seen.plunged, 1e-6);
    EXPECT_LE(seen.steepest, RAMP + 0.01);
    for (const auto &one : holes) {
        const auto [least, most] = measured(path, End::flat(radius), one.at, one.tip + 1e-6, hole);
        EXPECT_NEAR(least, 2 * hole, 0.01);
        EXPECT_NEAR(most, 2 * hole, 0.01);
        EXPECT_NEAR(blank.height(one.at), one.tip, 1e-9);
    }
}

TEST_P(RandomHoles, sinks_cones_no_wider_than_the_head) {
    const double head = pick(2, 14), above = GetParam() % 2 ? pick(0, 3) : 0;
    const Cone cone{.angle = pick(30, 120), .tip = GetParam() % 3 ? pick(0, 0.3) : 0, .radius = head / 2 + pick(0, 4) + 3 * above, .centre_cutting = GetParam() % 5 == 0};
    const double depth = cone.depth_for(head);
    const auto path = sink({{{0, 0}, head / 2, 0, -depth}}, cone, above, never);
    const auto [least, most] = measured(path, End::cone(cone), {0, 0}, 0);
    EXPECT_NEAR(least, head, 0.05);
    EXPECT_LE(most, head + 0.02);
    Blank blank({-15, -15}, {15, 15}, above);
    const auto seen = milled::mill(blank, path, End::cone(cone));
    EXPECT_EQ(seen.rapid, 0);
    if (!cone.centre_cutting)
        EXPECT_EQ(seen.plunged, 0);
    EXPECT_GE(seen.lowest, -depth - 1e-9);
}

INSTANTIATE_TEST_SUITE_P(hole_path, RandomHoles, testing::Range(1u, 61u));
