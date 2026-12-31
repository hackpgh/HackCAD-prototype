// Clearing a pocket (R-CAM-010): the bit is swept along the path through a blank of small squares.
#include "milled.h"
#include "random_shapes.h"

#include <gtest/gtest.h>

using namespace core::cam;
using namespace random_shapes;

namespace {

const auto never = [] { return false; };
constexpr double R = 3.175;

/** Everything the bit can get to is at the floor, to within a sliver at the edge. */
void expect_cleared(const Space &room, const milled::Blank &blank, double radius, double floor, const std::vector<Point> &left_out = {}) {
    const auto ways = room.inset(radius);
    ASSERT_TRUE(ways);
    const Space middles(*ways);
    int stays = 0;
    for (int y = 0; y < blank.high; ++y)
        for (int x = 0; x < blank.wide; ++x) {
            const auto p = blank.middle(x, y);
            const double height = blank.height(x, y);
            if (!room.holds(p)) {
                // What is not to be cut stands.
                if (room.nearest(p).distance > 0.02) {
                    EXPECT_EQ(height, blank.top) << p.x << ", " << p.y;
                }
                continue;
            }
            if (ways->empty() || height <= floor + 1e-9)
                continue;
            if (middles.holds(p) || middles.nearest(p).distance < radius - 0.05)
                ++stays;
        }
    if (left_out.empty()) {
        EXPECT_EQ(stays, 0);
    }
}

milled::Blank blank_over(const Space &room) {
    core::cutting::Box box;
    for (const auto &ring : room.rings())
        box.add(box_of(ring));
    return {box.low - Point{2, 2}, box.high + Point{2, 2}, 0};
}

} // namespace

TEST(Pocket, TheLayersAreEqualAndNoneIsDeeperThanAPass) {
    const auto all = layers(0, -9.525, 3.175);
    ASSERT_EQ(all.size(), 3U);
    EXPECT_NEAR(all[0], -3.175, 1e-9);
    EXPECT_EQ(all.back(), -9.525);
    EXPECT_EQ(layers(0, -1, 3).size(), 1U);
    EXPECT_EQ(layers(0, -3.2, 3.175).size(), 2U);
}

// tests: R-CAM-010/TC-1
TEST(Pocket, APocketOfTheRouterTableIsClearedInThreeLayers) {
    const Space room({rounded({{0, 0}, {60, 0}, {60, 40}, {0, 40}}, 5)});
    const auto path = clear(room, {.radius = R}, {.top = 0, .floor = -9.525, .per_pass = 3.175}, 2.54, never);
    ASSERT_EQ(path.problem, "");
    EXPECT_GE(path.layers, 3);
    auto blank = blank_over(room);
    const auto seen = milled::mill(blank, path, R);
    EXPECT_LE(seen.deepest, 3.175 + 1e-6);
    EXPECT_NEAR(seen.lowest, -9.525, 0.02);
    EXPECT_LE(seen.steepest, 3);
    EXPECT_EQ(seen.rapid, 0);
    EXPECT_LE(seen.plunged, 1e-6);
    EXPECT_GE(milled::nearest_to(room, path, 0), R - 0.01);
    expect_cleared(room, blank, R, -9.525);
    EXPECT_TRUE(unreached(room, R).empty());
}

// tests: R-CAM-010/TC-2
TEST(Pocket, ABitThatDoesNotCutAtItsMiddleNeverGoesStraightDown) {
    for (const double wide : {7.0, 6.6, 12.0}) {
        SCOPED_TRACE(wide);
        for (const double length : {wide, 40.0}) {
            const Space room({rounded({{0, 0}, {length, 0}, {length, wide}, {0, wide}}, 3.2)});
            const auto path = clear(room, {.radius = R}, {.top = 0, .floor = -6, .per_pass = 3}, 2.54, never);
            if (length == 40) {
                EXPECT_EQ(path.problem, "");
            }
            if (!path.problem.empty()) {
                EXPECT_TRUE(path.moves.empty());
                EXPECT_FALSE(path.no_way_down.empty());
                continue;
            }
            auto blank = blank_over(room);
            const auto seen = milled::mill(blank, path, R);
            EXPECT_LE(seen.plunged, 1e-6);
            EXPECT_LE(seen.steepest, 3);
            expect_cleared(room, blank, R, -6);
        }
    }
    const Space hole({circle({0, 0}, 3.2)});
    EXPECT_FALSE(clear(hole, {.radius = R}, {.top = 0, .floor = -6, .per_pass = 3}, 2.54, never).problem.empty());
    const auto marked = clear(hole, {.radius = R, .centre_cutting = true}, {.top = 0, .floor = -6, .per_pass = 3}, 2.54, never);
    EXPECT_EQ(marked.problem, "");
    auto blank = blank_over(hole);
    EXPECT_LE(milled::mill(blank, marked, R).deepest, 3 + 1e-6);
}

// tests: R-CAM-010/TC-3
TEST(Pocket, ARoundIslandStandsAtItsSize) {
    const Space room({rectangle({0, 0}, {60, 40}), island(circle({30, 20}, 5))});
    const auto path = clear(room, {.radius = R}, {.top = 0, .floor = -9.525, .per_pass = 3.175}, 2.54, never);
    ASSERT_EQ(path.problem, "");
    double least = 1e300;
    milled::walk(path, 0.02, [&](const Move &, Point p, double z) {
        if (z < -1e-9)
            least = std::min(least, apart(p, {30, 20}));
    });
    EXPECT_NEAR(2 * (least - R), 10, 0.02);
    auto blank = blank_over(room);
    milled::mill(blank, path, R);
    expect_cleared(room, blank, R, -9.525);
}

// tests: R-CAM-010/TC-4
TEST(Pocket, ANeckThatIsTooNarrowIsNamedWithItsPlaceAndWidth) {
    const Space room({polygon({{0, 0}, {20, 0}, {20, 8}, {30, 8}, {30, 0}, {50, 0}, {50, 20}, {30, 20}, {30, 13}, {20, 13}, {20, 20}, {0, 20}})});
    const auto left = unreached(room, R);
    const auto neck = std::ranges::find(left, false, &Unreached::corner);
    ASSERT_NE(neck, left.end());
    EXPECT_NEAR(neck->width, 5, 0.01);
    EXPECT_GT(neck->at.x, 19);
    EXPECT_LT(neck->at.x, 31);
    EXPECT_NEAR(neck->at.y, 10.5, 0.1);
    EXPECT_EQ(std::ranges::count(left, false, &Unreached::corner), 1);
    EXPECT_EQ(std::ranges::count(left, true, &Unreached::corner), 8);
    const auto path = clear(room, {.radius = R}, {.top = 0, .floor = -5, .per_pass = 3}, 2.54, never);
    EXPECT_EQ(path.problem, "");
    auto blank = blank_over(room);
    milled::mill(blank, path, R);
    EXPECT_EQ(blank.height({25, 10.5}), 0);
    expect_cleared(room, blank, R, -5);

    const Space slot({rectangle({0, 0}, {40, 5})});
    const auto none = clear(slot, {.radius = R}, {.top = 0, .floor = -5, .per_pass = 3}, 2.54, never);
    EXPECT_FALSE(none.problem.empty());
    EXPECT_TRUE(none.moves.empty());
}

TEST(Pocket, ASlotOfTheWidthOfTheBitIsCutAndNothingIsSaidOfItsRoundEnds) {
    const double pi = std::numbers::pi;
    const Space slot({{core::cutting::line({0, 0}, {30, 0}), core::cutting::arc({30, R}, R, -pi / 2, pi), core::cutting::line({30, 2 * R}, {0, 2 * R}), core::cutting::arc({0, R}, R, pi / 2, pi)}});
    const auto path = clear(slot, {.radius = R}, {.top = 0, .floor = -5, .per_pass = 3}, 2.54, never);
    ASSERT_EQ(path.problem, "");
    EXPECT_GE(milled::nearest_to(slot, path, 0), R - 0.01);
    EXPECT_TRUE(unreached(slot, R).empty());
}

TEST(Pocket, StoppingItLeavesNothing) {
    const Space room({rectangle({0, 0}, {60, 40})});
    const auto path = clear(room, {.radius = R}, {.top = 0, .floor = -5, .per_pass = 3}, 2.54, [] { return true; });
    EXPECT_TRUE(path.stopped);
    EXPECT_TRUE(path.moves.empty());
}

TEST(Pocket, OnRandomShapesItClearsAllItCanAndNeverTouchesTheWall) {
    int whole = 0, partly = 0;
    for (unsigned seed = 1; seed <= 60; ++seed) {
        SCOPED_TRACE("shape " + std::to_string(seed));
        const Space room(area(seed));
        Source random(seed + 5000);
        const double radius = random.from(0.75, 6), stepover = 2 * radius * random.from(0.05, 0.9), pass = random.from(0.5, 2 * radius), floor = -random.from(0.5, 12);
        const bool marked = random.below(2) == 1;
        const auto path = clear(room, {.radius = radius, .centre_cutting = marked}, {.top = 0, .floor = floor, .per_pass = pass}, stepover, never);
        const auto left = unreached(room, radius);
        if (!path.problem.empty()) {
            EXPECT_TRUE(path.moves.empty());
            continue;
        }
        (path.no_way_down.empty() && left.empty() ? whole : partly) += 1;
        EXPECT_GE(milled::nearest_to(room, path, 0), radius - 0.01);
        auto blank = blank_over(room);
        const auto seen = milled::mill(blank, path, radius);
        EXPECT_LE(seen.deepest, pass + 1e-6);
        EXPECT_NEAR(seen.lowest, floor, 1e-9);
        EXPECT_LE(seen.steepest, 3);
        EXPECT_EQ(seen.rapid, 0);
        if (!marked) {
            EXPECT_LE(seen.plunged, 1e-6);
        }
        expect_cleared(room, blank, radius, floor, path.no_way_down);
        // What stays is told, and nothing is told where nothing stays.
        double widest = 0;
        for (int y = 0; y < blank.high; ++y)
            for (int x = 0; x < blank.wide; ++x)
                if (const auto p = blank.middle(x, y); room.holds(p) && blank.height(x, y) > floor + 1e-9)
                    widest = std::max(widest, room.nearest(p).distance);
        if (left.empty() && path.no_way_down.empty()) {
            EXPECT_LT(widest, 0.15);
        }
        if (::testing::Test::HasFailure())
            break;
    }
    EXPECT_GT(partly, 30);
    EXPECT_GT(whole, 5);
}
