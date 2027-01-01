#include "core/cam/random_copper.h"

#include <gtest/gtest.h>

#include <chrono>
#include <numbers>

namespace {

using core::cam::Copper;
using core::cutting::Point;
using random_copper::off;

/** Cuts all contours of copper with a round bit and says what is left. */
random_copper::Picture isolated(const core::cam::Around &around, double size, double radius, double cell) {
    random_copper::Picture picture(-1, size + 2, cell);
    for (const auto &ring : around.rings)
        for (const auto &piece : ring) {
            const int steps = 1 + static_cast<int>(core::cam::length_of(piece) / (cell / 4));
            for (int i = 0; i <= steps; ++i)
                picture.cut(core::cutting::at(piece, static_cast<double>(i) / steps), radius);
        }
    return picture;
}

/** Which nets the narrow gaps leave joined. */
std::vector<std::size_t> joined(const Copper &copper, const std::vector<core::cam::CopperGap> &gaps) {
    auto nets = core::cam::nets_of(copper);
    for (const auto &gap : gaps) {
        const auto one = nets[gap.one], other = nets[gap.other];
        std::ranges::replace(nets, other, one);
    }
    return nets;
}

void expect_isolated(const Copper &copper, double size, double width, int number) {
    const auto around = core::cam::around(copper, width / 2);
    ASSERT_TRUE(around) << number;
    double nearest = 1e300;
    for (const auto &ring : around->rings) {
        for (std::size_t i = 0; i < ring.size(); ++i) {
            EXPECT_LT(core::cutting::apart(ring[i].to, ring[(i + 1) % ring.size()].from), 1e-3) << number;
            for (int k = 0; k <= 8; ++k)
                nearest = std::min(nearest, off(copper, core::cutting::at(ring[i], k / 8.0)));
        }
    }
    EXPECT_GT(nearest, width / 2 - 0.003) << number; // never into a trace
    const auto gaps = core::cam::narrow_gaps(copper, 2 * around->distance);
    const auto nets = joined(copper, gaps);
    const auto picture = isolated(*around, size, width / 2, 0.02);
    for (const auto &island : picture.islands(copper))
        for (const auto shape : island)
            EXPECT_EQ(nets[*island.begin()], nets[shape]) << number << ": " << *island.begin() << " hangs together with " << shape;
    for (const auto &gap : gaps) { // what is named is there
        EXPECT_LT(off(copper[gap.one], gap.at), gap.width / 2 + 1e-3) << number;
        EXPECT_LT(off(copper[gap.other], gap.at), gap.width / 2 + 1e-3) << number;
    }
}

} // namespace

// trace: R-CAM-035.V1, R-CAM-035.C5, R-CAM-035.C6, R-CAM-035.C7
TEST(copper, by_chance_is_separated_or_its_gap_is_named) {
    std::mt19937 chance(100);
    for (int number = 0; number < 200; ++number) {
        const auto copper = random_copper::make(chance, 14, 4 + number % 14, number % 2 == 0);
        expect_isolated(copper, 14, number % 3 == 0 ? 0.5 : 0.154, number);
        if (HasFailure())
            break;
    }
}

TEST(copper, touching_shapes_are_one_net_and_nested_ones_are_not) {
    const Copper copper{{.lines = {{{0, 0}, {5, 0}}}, .radius = 0.2}, {.lines = {{{5, 0}, {5, 4}}}, .radius = 0.2}, {.lines = {{{10, 0}, {16, 0}, {16, 6}, {10, 6}}, {{11, 1}, {11, 5}, {15, 5}, {15, 1}}}, .area = true}, {.lines = {{{13, 3}}}, .radius = 1}};
    const auto nets = core::cam::nets_of(copper);
    EXPECT_EQ(nets[0], nets[1]);
    EXPECT_NE(nets[1], nets[2]);
    EXPECT_NE(nets[2], nets[3]);
    EXPECT_TRUE(core::cam::narrow_gaps(copper, 0.9).empty());
    EXPECT_EQ(4, core::cam::narrow_gaps(copper, 1.05).size()); // the pad is 1 mm from each side of the window
}

TEST(copper, a_gap_as_wide_as_the_cut_is_cut) {
    const Copper copper{{.lines = {{{0, 0}, {10, 0}}}, .radius = 0.2}, {.lines = {{{0, 0.554}, {10, 0.554}}}, .radius = 0.2}};
    const auto around = core::cam::around(copper, 0.077);
    ASSERT_TRUE(around);
    EXPECT_TRUE(core::cam::narrow_gaps(copper, 2 * around->distance).empty());
    EXPECT_EQ(2, around->rings.size());
}

TEST(copper, a_large_board_is_quick) {
    std::mt19937 chance(7);
    const auto copper = random_copper::make(chance, 150, 1500, false);
    EXPECT_TRUE(core::cam::around(copper, 0.077));
}

/** Two traces as some programs write them to DXF: a thousand short lines each. */
TEST(copper, a_gap_between_traces_of_many_short_lines_is_found_quickly) {
    Copper copper;
    for (const double y : {0.0, 1.0})
        for (int i = 0; i < 1000; ++i)
            copper.push_back({.lines = {{{i * 0.02, y}, {(i + 1) * 0.02, y}}}, .radius = 0.3});
    const auto begin = std::chrono::steady_clock::now();
    const auto gaps = core::cam::narrow_gaps(copper, 1);
    EXPECT_LT(std::chrono::steady_clock::now() - begin, std::chrono::seconds(20)); // below 1 s alone; fails when each gap is compared with each other
    ASSERT_EQ(gaps.size(), 1U);
    EXPECT_NEAR(gaps.front().width, 0.4, 1e-6);
}
