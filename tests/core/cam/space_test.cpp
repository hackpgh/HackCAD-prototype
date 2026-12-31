// The contours that keep a distance from the edge of an area (R-CAM-010 C1, C6; R-CAM-011 C1).
#include "random_shapes.h"

#include <gtest/gtest.h>

#include <numbers>

using namespace core::cam;
using namespace random_shapes;

namespace {

double area_of(const std::vector<Ring> &rings) {
    double sum = 0;
    for (const auto &ring : rings)
        sum += core::cutting::area(core::cutting::trace(ring, 1e-4));
    return sum;
}

} // namespace

TEST(Space, ARectangleKeepsItsCornersSharpOnTheInside) {
    const Space space({rectangle({0, 0}, {60, 40})});
    const auto rings = space.inset(3);
    ASSERT_TRUE(rings);
    ASSERT_EQ(rings->size(), 1U);
    EXPECT_EQ(rings->front().size(), 4U);
    EXPECT_NEAR(area_of(*rings), 54 * 34, 1e-6);
}

TEST(Space, RoundCornersShrinkAndIslandsGrow) {
    const Space space({rounded({{0, 0}, {60, 0}, {60, 40}, {0, 40}}, 5), island(circle({30, 20}, 5)), island(rectangle({8, 8}, {12, 12}))});
    const auto rings = space.inset(1);
    ASSERT_TRUE(rings);
    ASSERT_EQ(rings->size(), 3U);
    const double pi = std::numbers::pi;
    EXPECT_NEAR(area_of(*rings), 58 * 38 - (4 - pi) * 16 - pi * 36 - (16 + 4 * 4 + pi), 0.01);
}

TEST(Space, ANarrowNeckParts) {
    // Two chambers of 20 mm with a neck of 5 mm between them.
    const Space space({polygon({{0, 0}, {20, 0}, {20, 8}, {30, 8}, {30, 0}, {50, 0}, {50, 20}, {30, 20}, {30, 13}, {20, 13}, {20, 20}, {0, 20}})});
    EXPECT_EQ(space.inset(2.4)->size(), 1U);
    EXPECT_EQ(space.inset(2.6)->size(), 2U);
    EXPECT_TRUE(space.inset(10.1)->empty());
    EXPECT_GE(space.widest(), 20 - 0.01);
}

TEST(Space, ASlotJustAsWideAsTwiceTheDistanceIsStillPassed) {
    const Space space({rectangle({0, 0}, {30, 6})});
    EXPECT_NEAR(space.widest(), 6, 0.01);
    EXPECT_EQ(space.inset(2.998)->size(), 1U);
    EXPECT_TRUE(space.inset(3.01)->empty());
}

TEST(Space, AStretchOfAContourPassesItsStart) {
    const auto ring = rectangle({0, 0}, {60, 40});
    EXPECT_NEAR(place_on(ring, {20, -3}), 20, 1e-9);
    const auto way = stretch(ring, 190, 270);
    ASSERT_EQ(way.size(), 3U);
    EXPECT_NEAR(way.front().from.y, 10, 1e-9);
    EXPECT_NEAR(way.back().to.y, 10, 1e-9);
    EXPECT_NEAR(way.back().to.x, 60, 1e-9);
    EXPECT_NEAR(length_of(stretch(ring, 20, 420)), 400, 1e-9);
    const auto round = circle({0, 0}, 5);
    const double quarter = 2.5 * std::numbers::pi;
    EXPECT_NEAR(place_on(round, {0, 9}), quarter, 1e-9);
    EXPECT_NEAR(point_at(round, quarter).y, 5, 1e-9);
    const auto back = backwards(stretch(round, quarter, 3 * quarter));
    EXPECT_NEAR(back.front().from.y, -5, 1e-9);
    EXPECT_NEAR(back.back().to.y, 5, 1e-9);
}

TEST(Space, AStraightWayKnowsHowNearItComes) {
    const Space space({rectangle({0, 0}, {60, 40}), island(circle({30, 20}, 5))});
    EXPECT_NEAR(space.clearance({10, 20}, {10, 30}), 10, 1e-3);
    EXPECT_LT(space.clearance({10, 20}, {50, 20}), 0.01);
    EXPECT_NEAR(space.clearance({10, 28}, {50, 28}), 3, 2e-3);
}

// What is enclosed is exactly what is far enough from the edge, in any shape and at any distance.
TEST(Space, OnRandomShapesItEnclosesAllThatIsFarEnoughAndNothingElse) {
    int parted = 0, gone = 0;
    for (unsigned seed = 1; seed <= 400; ++seed) {
        SCOPED_TRACE("shape " + std::to_string(seed));
        const Space space(area(seed));
        Source random(seed + 10000);
        const double distance = random.from(0.3, 7);
        const auto rings = space.inset(distance);
        ASSERT_TRUE(rings);
        const Space inside(*rings);
        parted += rings->size() > 1;
        gone += rings->empty();
        for (const auto &ring : *rings) {
            for (std::size_t i = 0; i < ring.size(); ++i) {
                EXPECT_LT(apart(ring[i].to, ring[(i + 1) % ring.size()].from), 1e-3);
                for (const double t : {0.0, 0.2, 0.5, 0.7, 1.0}) {
                    const auto p = at(ring[i], t);
                    EXPECT_GT(space.nearest(p).distance, distance - 2.5e-4);
                    EXPECT_TRUE(space.holds(p));
                }
            }
        }
        for (int i = 0; i < 400; ++i) {
            const Point p{random.from(-50, 80), random.from(-50, 80)};
            const double off = space.nearest(p).distance;
            if (std::abs(off - distance) < 0.01)
                continue;
            EXPECT_EQ(inside.holds(p), space.holds(p) && off > distance) << p.x << ", " << p.y;
        }
        if (::testing::Test::HasFailure())
            break;
    }
    EXPECT_GT(parted, 60);
    EXPECT_GT(gone, 3);
}
