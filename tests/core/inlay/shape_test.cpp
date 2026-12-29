/**
 * @file
 * The outlines of an inlay and the bit for it (R-WOOD-015 C2 to C5), without a kernel.
 */
#include "core/inlay/rings.h"
#include "core/inlay/shape.h"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>
#include <vector>

namespace {

using namespace inlay;
using kernel::Arc;
using kernel::Bezier;
using kernel::Circle;
using kernel::Line;
using kernel::Outline;
using kernel::Profile;
constexpr double PI = std::numbers::pi, INCH = 25.4;

Outline polygon(const std::vector<Point2> &points) {
    Outline all;
    for (std::size_t i = 0; i < points.size(); ++i)
        all.emplace_back(Line{points[i], points[(i + 1) % points.size()]});
    return all;
}

/** A star of `tips` tips; `other` is the radius of every second one. */
Profile star(int tips, double radius, double other, double notch) {
    std::vector<Point2> points;
    for (int i = 0; i < 2 * tips; ++i) {
        const double r = i % 2 ? notch : i % 4 ? other : radius, angle = PI * i / tips;
        points.push_back({r * std::cos(angle), r * std::sin(angle)});
    }
    return {polygon(points), {}, {}};
}

Outline box(double x, double y, double w, double h) { return polygon({{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}); }

/** A piece of a ring, `wide` wide, with square ends. */
Profile ring_segment(double wide) {
    const double in = 40, out = 40 + wide;
    const auto at = [](double r, double angle) { return Point2{r * std::cos(angle), r * std::sin(angle)}; };
    return {{Arc{at(out, 0), at(out, 0.6), at(out, 1.2)}, Line{at(out, 1.2), at(in, 1.2)}, Arc{at(in, 1.2), at(in, 0.6), at(in, 0)}, Line{at(in, 0), at(out, 0)}}, {}, {}};
}

/** Two squares of 20 mm joined by a neck. */
Profile necked(double wide, double length = 12) {
    const double h = wide / 2, l = length / 2;
    return {polygon({{-l - 20, -10}, {-l, -10}, {-l, -h}, {l, -h}, {l, -10}, {l + 20, -10}, {l + 20, 10}, {l, 10}, {l, h}, {-l, h}, {-l, 10}, {-l - 20, 10}}), {}, {}};
}

double smallest_inside(const core::artwork::Shapes &shapes) {
    double least = 1e300;
    for (const auto &ring : rings_of(shapes.front()))
        for (const auto &piece : ring)
            if (piece.turn && piece.turn->by > 0)
                least = std::min(least, piece.turn->radius);
    return least;
}

/** The least and the most distance of points of the insert's outline from the pocket's. */
std::pair<double, double> gaps(const Pair &pair) {
    double least = 1e300, most = 0;
    const auto outside = rings_of(pair.pocket.front());
    for (const auto &ring : rings_of(pair.insert.front()))
        for (const auto &piece : ring)
            for (int i = 0; i < 10; ++i) {
                const double away = nearest(outside, piece.at(i / 10.0)).away;
                least = std::min(least, away);
                most = std::max(most, away);
            }
    return {least, most};
}

// trace: R-WOOD-015.TC-1
TEST(InlayShape, a_star_gets_round_corners_and_an_even_gap) {
    const auto pair = pair_of(star(4, 76.2, 76.2, 25), INCH / 8, 0.127);
    ASSERT_TRUE(pair);
    ASSERT_EQ(pair->pocket.size(), 1U);
    ASSERT_EQ(pair->insert.size(), 1U);
    EXPECT_EQ(pair->pocket.front().outer.size(), 16U); // eight sides, four tips and four notches
    EXPECT_NEAR(smallest_inside(pair->pocket), INCH / 16, 0.001);
    const auto [least, most] = gaps(*pair);
    EXPECT_NEAR(least, 0.127, 1e-4);
    EXPECT_NEAR(most, 0.127, 1e-4);
    EXPECT_LT(core::artwork::area_of(pair->insert), core::artwork::area_of(pair->pocket));
    EXPECT_EQ(reached(star(4, 76.2, 76.2, 25), INCH / 8)->corners.size(), 8U);
}

// trace: R-WOOD-015.TC-2
TEST(InlayShape, the_largest_bit_that_reaches_everything) {
    EXPECT_EQ(best_bit(ring_segment(INCH)), 6.35);
    EXPECT_EQ(best_bit(necked(INCH * 3 / 32)), 1.5875);
    EXPECT_EQ(best_bit(necked(INCH / 8)), 3.175) << "a neck as wide as the bit";
    EXPECT_EQ(best_bit(star(8, 76.2, 48.3, 24.1)), 3.175) << "the compass rose of the design";
    const auto found = reached(necked(INCH * 3 / 32), 3.175);
    ASSERT_TRUE(found);
    ASSERT_EQ(found->missed.size(), 2U) << "both sides of the neck";
    for (const auto &line : found->missed)
        for (const auto &point : line)
            EXPECT_LT(std::abs(point.x), 6.5);
    EXPECT_EQ(found->corners.size(), 12U) << "eight of the squares, four at the ends of the neck";
    EXPECT_TRUE(reached(necked(INCH * 3 / 32), 1.5875)->missed.empty());
}

TEST(InlayShape, thin_places_that_leave_one_piece_are_found_too) {
    // A ring with a thin place, a slot in a block and a hole too small for the bit.
    EXPECT_FALSE(reached({{Circle{{0, 0}, 20}}, {{Circle{{4, 0}, 15}}}, {}}, 3.175)->missed.empty());
    EXPECT_TRUE(reached({{Circle{{0, 0}, 20}}, {{Circle{{0, 0}, 15}}}, {}}, 3.175)->missed.empty());
    EXPECT_FALSE(reached({polygon({{0, 0}, {40, 0}, {40, 10}, {22, 10}, {22, 4}, {20, 4}, {20, 10}, {0, 10}}), {}, {}}, 3.175)->missed.empty());
    EXPECT_FALSE(reached({box(0, 0, 40, 40), {{Circle{{20, 20}, 1}}}, {}}, 3.175)->missed.empty());
    EXPECT_FALSE(reached({box(0, 0, 40, 2), {}, {}}, 3.175)->missed.empty());
}

TEST(InlayShape, holes_and_free_curves) {
    const Outline egg{Bezier{{{{0, 0}, {0, 16}, {30, 16}, {30, 0}}}}, Bezier{{{{30, 0}, {30, -10}, {0, -10}, {0, 0}}}}};
    const auto rings = rings_of({egg, {}, {}});
    ASSERT_EQ(rings.size(), 1U);
    for (int i = 0; i <= 100; ++i)
        EXPECT_LT(nearest(rings, kernel::point_on(std::get<Bezier>(egg[0]), i / 100.0)).away, CLOSE * 1.5);
    const auto pair = pair_of({egg, {box(12, 0, 6, 4)}, {}}, 1.5875, 0.254);
    ASSERT_TRUE(pair);
    ASSERT_EQ(pair->insert.size(), 1U);
    EXPECT_EQ(pair->insert.front().holes.size(), 1U);
    const auto [least, most] = gaps(*pair);
    EXPECT_NEAR(least, 0.254, 1e-3);
    EXPECT_NEAR(most, 0.254, 1e-3);
}

TEST(InlayShape, a_round_hole_keeps_its_wall) {
    const auto pair = pair_of({{Circle{{0, 0}, 20}}, {{Circle{{2, 0}, 10}}}, {}}, 6.35, 0.254);
    ASSERT_TRUE(pair);
    ASSERT_EQ(pair->insert.size(), 1U);
    EXPECT_NEAR(core::artwork::area_of(pair->pocket), PI * (400 - 100), 0.01);
    EXPECT_NEAR(core::artwork::area_of(pair->insert), PI * (19.746 * 19.746 - 10.254 * 10.254), 0.01);
}

TEST(InlayShape, a_shape_that_the_bit_does_not_fit_in) {
    const auto pair = pair_of({box(0, 0, 20, 1), {}, {}}, 3.175, 0.127);
    ASSERT_TRUE(pair);
    EXPECT_TRUE(pair->pocket.empty());
    const auto two = pair_of(necked(1), 3.175, 0.127);
    ASSERT_TRUE(two);
    EXPECT_EQ(two->pocket.size(), 2U);
    EXPECT_EQ(two->insert.size(), 2U);
}

TEST(InlayShape, letters_are_followed) {
    for (const double angle : {0.0, 0.3, 1.0}) {
        // A plus sign with wide and narrow arms, turned, so that no edge is level.
        auto shape = Profile{polygon({{-3, -20}, {3, -20}, {3, -2}, {20, -2}, {20, 2}, {3, 2}, {3, 20}, {-3, 20}, {-3, 2}, {-20, 2}, {-20, -2}, {-3, -2}}), {}, {}};
        shape.outer = core::artwork::moved(shape.outer, core::artwork::turned(angle * 57));
        for (const double bit : {6.35, 3.175, 1.5875}) {
            const auto pair = pair_of(shape, bit, 0.0508);
            ASSERT_TRUE(pair) << angle << " " << bit;
            EXPECT_EQ(pair->pocket.size(), 1U) << angle << " " << bit;
        }
    }
}

} // namespace
