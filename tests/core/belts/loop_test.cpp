// The way of a belt round its pulleys (R-MOT-006 C1, C3, C8), against cases worked out by hand and lengths measured along the drawn way.
#include "core/features/belt_loop.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>

namespace {

using namespace features::belt;

Wheel toothed(double x, double y, double teeth) { return {{x, y}, pitch_radius(teeth, 2)}; }

Loop round(const std::vector<Wheel> &wheels) {
    const auto found = loop_round(wheels);
    EXPECT_TRUE(std::holds_alternative<Loop>(found));
    return std::holds_alternative<Loop>(found) ? std::get<Loop>(found) : Loop{};
}

/** Walks along the drawn way in small steps and adds up the chords. */
double walked(const std::vector<Wheel> &wheels, const Loop &loop) {
    std::vector<Point> points;
    for (std::size_t i = 0; i < loop.arcs.size(); ++i) {
        const auto &arc = loop.arcs[i];
        const auto &wheel = wheels[arc.wheel];
        for (int k = 0; k <= 2000; ++k) {
            const double angle = arc.from + arc.wrap * k / 2000;
            points.push_back({wheel.at.x + wheel.radius * std::cos(angle), wheel.at.y + wheel.radius * std::sin(angle)});
        }
        points.push_back(loop.runs[i].end);
    }
    double all = 0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const auto &a = points[i], &b = points[(i + 1) % points.size()];
        all += std::hypot(b.x - a.x, b.y - a.y);
    }
    return all;
}

/** The length of a rope pulled tight round circles: that of the convex hull of many points on them. It knows nothing of tangents. */
double pulled_tight(const std::vector<Wheel> &wheels) {
    std::vector<Point> points;
    for (const auto &wheel : wheels)
        for (int k = 0; k < 6000; ++k) {
            const double angle = 2 * std::numbers::pi * k / 6000;
            points.push_back({wheel.at.x + wheel.radius * std::cos(angle), wheel.at.y + wheel.radius * std::sin(angle)});
        }
    std::ranges::sort(points, [](const Point &a, const Point &b) { return a.x != b.x ? a.x < b.x : a.y < b.y; });
    const auto left = [](const Point &a, const Point &b, const Point &c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0; };
    double all = 0;
    for (int half = 0; half < 2; ++half) {
        std::vector<Point> hull;
        for (const auto &point : points) {
            while (hull.size() > 1 && !left(hull[hull.size() - 2], hull.back(), point))
                hull.pop_back();
            hull.push_back(point);
        }
        for (std::size_t i = 1; i < hull.size(); ++i)
            all += std::hypot(hull[i].x - hull[i - 1].x, hull[i].y - hull[i - 1].y);
        std::ranges::reverse(points);
    }
    return all;
}

} // namespace

TEST(BeltLoop, EqualPulleysTakeTwiceTheDistanceAndOneTurn) {
    EXPECT_NEAR(round({toothed(0, 0, 20), toothed(665, 0, 20)}).length, 1370, 1e-9);
    EXPECT_NEAR(round({toothed(0, 0, 20), toothed(0, -98, 20)}).length, 236, 1e-9);
    // Nearly touching, and nearly equal: no jump in the length.
    EXPECT_NEAR(round({toothed(0, 0, 20), toothed(12.7325, 0, 20)}).length, 2 * 12.7325 + 40, 1e-9);
    EXPECT_NEAR(round({toothed(0, 0, 20), toothed(100, 0, 20.000001)}).length, 240, 1e-5);
}

TEST(BeltLoop, TwentyAndFortyTeethByHand) {
    // r = 6.3662 and 12.7324 mm; asin(6.3662 / 100) = 0.063705; straight 2 * 99.79715; arcs 6.3662 * (pi - 0.12741) + 12.7324 * (pi + 0.12741).
    EXPECT_NEAR(round({toothed(0, 0, 20), toothed(100, 0, 40)}).length, 260.4054, 1e-3);
    EXPECT_NEAR(round({toothed(3, 4, 40), toothed(63, 84, 20)}).length, 260.4054, 1e-3);
}

TEST(BeltLoop, ThreeEqualPulleysTakeTheirTriangleAndOneTurn) {
    const auto loop = round({toothed(0, 0, 20), toothed(0, 40, 20), toothed(30, 0, 20)});
    EXPECT_NEAR(loop.length, 30 + 40 + 50 + 40, 1e-9);
    EXPECT_EQ(loop.arcs.size(), 3U);
}

TEST(BeltLoop, AgreesWithLengthsMeasuredAlongTheWay) {
    std::mt19937 random(110);
    std::uniform_real_distribution<double> place(-300, 300);
    std::uniform_int_distribution<int> teeth(12, 80), count(2, 5);
    int measured = 0;
    for (int i = 0; i < 400; ++i) {
        std::vector<Wheel> wheels;
        for (int k = count(random); k > 0; --k)
            wheels.push_back(toothed(place(random), place(random), teeth(random)));
        const auto found = loop_round(wheels);
        const auto *loop = std::get_if<Loop>(&found);
        if (!loop)
            continue;
        ++measured;
        EXPECT_NEAR(loop->length, walked(wheels, *loop), 1e-3);
        EXPECT_NEAR(loop->length, pulled_tight(wheels), 1e-2);
    }
    EXPECT_GT(measured, 100);
}

TEST(BeltLoop, SaysWhichPulleyIsInTheWayOrNotReached) {
    const auto close = loop_round({toothed(0, 0, 20), toothed(10, 0, 20)});
    EXPECT_EQ(std::get<Fault>(close).kind, Fault::Kind::overlap);
    const auto inside = loop_round({toothed(0, 0, 20), toothed(200, 0, 20), toothed(100, 30, 20), toothed(100, 200, 20)});
    ASSERT_TRUE(std::holds_alternative<Fault>(inside));
    EXPECT_EQ(std::get<Fault>(inside).kind, Fault::Kind::inside);
    EXPECT_EQ(std::get<Fault>(inside).first, 2U);
    EXPECT_EQ(std::get<Fault>(loop_round({toothed(0, 0, 20)})).kind, Fault::Kind::few);
}

TEST(BeltLoop, TakesTheStockLengthThatNeedsTheShortestMove) {
    const auto at = [](double distance) { return std::vector{toothed(0, 0, 20), toothed(distance, 0, 20)}; };
    const auto best = nearest(at(98), 1, {200, 240, 280});
    ASSERT_TRUE(best);
    EXPECT_EQ(best->length, 240);
    EXPECT_NEAR(best->move, 2, 1e-6);
    EXPECT_NEAR(std::abs(nearest(at(110), 1, {200, 240, 280})->move), 10, 1e-6);
    EXPECT_NEAR(*move_for(at(100), 1, 240, 50), 0, 1e-6);
    EXPECT_FALSE(move_for(at(100), 1, 400, 50));
    EXPECT_FALSE(move_for(at(100), 1, 42, 500)); // the pulleys would meet first
    EXPECT_FALSE(nearest(at(100), 1, {}));
}

TEST(BeltLoop, AMoveMakesTheLoopThatLong) {
    std::mt19937 random(6);
    std::uniform_real_distribution<double> change(-60, 60);
    for (int i = 0; i < 200; ++i) {
        std::vector<Wheel> wheels{toothed(0, 0, 16), toothed(120, 40, 60)};
        const double wanted = round(wheels).length + change(random);
        const auto move = move_for(wheels, 1, wanted, 100);
        ASSERT_TRUE(move);
        const double distance = std::hypot(120, 40);
        wheels[1].at = {120 + 120 / distance * *move, 40 + 40 / distance * *move};
        EXPECT_NEAR(round(wheels).length, wanted, 1e-6);
    }
}

TEST(BeltLoop, CountsTheTeethInContact) {
    const auto loop = round({toothed(0, 0, 20), toothed(40, 0, 60)});
    EXPECT_NEAR(teeth_in_contact(loop.arcs[0], 20), 20 * (0.5 - std::asin(12.7324 / 40) / std::numbers::pi), 1e-3);
    EXPECT_NEAR(teeth_in_contact(round({toothed(0, 0, 20), toothed(200, 0, 20)}).arcs[0], 20), 10, 1e-9);
}
