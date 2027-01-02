/**
 * @file
 * The heights of a relief from a depth picture (R-CAM-031 C4, C5, C8), before a body is made of them.
 */
#include "pictures.h"

#include "core/carving/depths.h"
#include "core/carving/poles.h"
#include "core/kernel/spline_grid.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace {

using core::carving::Depths;
using core::carving::Poles;
using core::carving::poles_of;
using core::carving::problem_of;
using core::carving::Sizes;
using core::carving::WHITE;

/** The height of the surface at a place from 0 to 1 from the left and from below. */
double height_at(const Poles &poles, double x, double y) {
    const auto across = kernel::spline_shares(poles.columns, x), up = kernel::spline_shares(poles.rows, y);
    double sum = 0;
    for (std::size_t j = 0; j < 4; ++j)
        for (std::size_t i = 0; i < 4; ++i)
            if (across.shares.at(i) * up.shares.at(j) != 0)
                sum += across.shares.at(i) * up.shares.at(j) * poles.heights[(up.first + j) * poles.columns + across.first + i];
    return sum;
}

Depths random_picture(std::size_t columns, std::size_t rows, std::uint32_t seed) {
    std::mt19937 random(seed);
    Depths made{.columns = columns, .rows = rows, .samples = {}, .across = static_cast<double>(columns), .down = static_cast<double>(rows)};
    for (std::size_t i = 0; i < columns * rows; ++i)
        made.samples.push_back(static_cast<std::uint16_t>(10'000 + random() % 40'000));
    return made;
}

Depths ramp(std::size_t columns, std::size_t rows, std::uint32_t levels, double from, double to) {
    Depths made{.columns = columns, .rows = rows, .samples = {}, .across = static_cast<double>(columns), .down = static_cast<double>(rows), .levels = levels};
    for (std::size_t y = 0; y < rows; ++y)
        for (std::size_t x = 0; x < columns; ++x) {
            const double grey = from + (to - from) * static_cast<double>(x) / static_cast<double>(columns - 1);
            made.samples.push_back(static_cast<std::uint16_t>(std::lround(std::round(grey * (levels - 1)) * WHITE / (levels - 1))));
        }
    return made;
}

/** The largest difference of the slope along a row from the even one, as a share of it; `margin` is the share left out at both ends. */
double unevenness(const Poles &poles, double rise, double margin = 0) {
    double worst = 0;
    const int parts = 2000;
    for (int i = static_cast<int>(margin * parts); i < parts - static_cast<int>(margin * parts); ++i) {
        const double slope = (height_at(poles, (i + 1.0) / parts, 0.4) - height_at(poles, static_cast<double>(i) / parts, 0.4)) * parts;
        worst = std::max(worst, std::abs(slope / rise - 1));
    }
    return worst;
}

} // namespace

// trace: R-CAM-031.C4, V1
TEST(carving_heights, a_ramp_is_an_even_slope) {
    for (const std::size_t columns : {4U, 64U, 256U, 1500U}) {
        const auto poles = poles_of(ramp(columns, 64, 65'536, 0, 1), {.width = 100, .height = 25, .depth = 10, .base = 3});
        for (int i = 0; i <= 100; ++i)
            ASSERT_NEAR(height_at(poles, i / 100.0, 0.3), -10 + i / 10.0, 0.0003) << columns << " at " << i;
        EXPECT_LT(poles.off, 0.0003);
        EXPECT_EQ(poles.share_off, 0);
    }
}

// trace: R-CAM-031.C3, F-CAM-7.AC1
TEST(carving_heights, sixteen_bits_make_a_slope_where_eight_make_steps) {
    const Sizes sizes{.width = 200, .height = 50, .depth = 10, .base = 3};
    const auto fine = poles_of(ramp(800, 200, 65'536, 0.4, 0.5), sizes), coarse = poles_of(ramp(800, 200, 256, 0.4, 0.5), sizes);
    EXPECT_LT(unevenness(fine, 1), 0.1);
    EXPECT_GT(unevenness(coarse, 1), 3);
    double largest = 0;
    for (std::size_t x = 1; x < fine.columns; ++x)
        largest = std::max(largest, std::abs(fine.heights[x] - fine.heights[x - 1]));
    EXPECT_LE(largest, 10.0 / 1000);
}

// trace: R-CAM-031.C8
TEST(carving_heights, smoothing_and_fading_stay_between_the_lowest_and_the_highest_point) {
    for (const bool raised : {false, true})
        for (const double smoothing : {0.0, 0.7, 6.0})
            for (const double fade : {0.0, 2.0, 12.5}) {
                const auto picture = random_picture(300, 150, 7);
                const auto poles = poles_of(picture, {.width = 50, .height = 25, .depth = 8, .base = 2, .smoothing = smoothing, .fade = fade, .raised = raised});
                const auto [low, high] = std::ranges::minmax(picture.samples);
                const double shift = raised ? 0 : -8;
                const auto [least, most] = std::ranges::minmax(poles.heights); // the surface lies between its poles
                EXPECT_GE(least, 8.0 * low / WHITE + shift - 1e-9);
                EXPECT_LE(most, 8.0 * high / WHITE + shift + 1e-9);
                if (fade > 0)
                    for (std::size_t i = 0; i < poles.columns; ++i)
                        ASSERT_NEAR(poles.heights[i], raised ? least : most, 1e-9) << "its edge is level";
            }
}

TEST(carving_heights, smoothing_hides_the_steps_of_eight_bits) {
    Sizes sizes{.width = 200, .height = 50, .depth = 10, .base = 3};
    const auto picture = ramp(800, 200, 256, 0.4, 0.5);
    // Towards the edges it takes in less and less, so that a slope goes on to the edge.
    const double margin = 8.0 / 200;
    const auto before = unevenness(poles_of(picture, sizes), 1, margin);
    sizes.smoothing = 8;
    EXPECT_LT(unevenness(poles_of(picture, sizes), 1, margin), before / 20);
}

// trace: R-CAM-031.TC-6, C12
TEST(carving_heights, what_the_surface_cannot_follow_is_told) {
    auto picture = ramp(200, 200, 65'536, 0.5, 0.5);
    EXPECT_LT(poles_of(picture, {.width = 50, .height = 50, .depth = 10, .base = 2}).off, 1e-9);
    picture.samples[100 * 200 + 100] = WHITE; // one bright dot on grey
    const auto dot = poles_of(picture, {.width = 50, .height = 50, .depth = 10, .base = 2});
    EXPECT_NEAR(dot.off, 5 * (1 - 4.0 / 9), 0.05);
    EXPECT_GT(dot.share_off, 0);
    EXPECT_LT(dot.share_off, 0.001);
}

// trace: R-CAM-031.C6, C7
TEST(carving_heights, sizes_that_cannot_be_are_refused_with_the_reason) {
    const Sizes good{.width = 100, .height = 50, .depth = 15, .base = 4, .stock = 19};
    EXPECT_EQ(problem_of(good, core::Units::mm), "");
    const auto said = [&](auto change) {
        auto sizes = good;
        change(sizes);
        return problem_of(sizes, core::Units::mm);
    };
    EXPECT_EQ(said([](Sizes &s) { s.width = 0; }), "The width must be more than 0.");
    EXPECT_EQ(said([](Sizes &s) { s.height = -1; }), "The height must be more than 0.");
    EXPECT_EQ(said([](Sizes &s) { s.depth = 0; }), "The depth must be more than 0.");
    EXPECT_EQ(said([](Sizes &s) { s.base = 0; }), "The base must be more than 0.");
    EXPECT_NE(said([](Sizes &s) { s.base = 6; }).find("21 mm together, which is more than the stock is thick (19 mm)"), std::string::npos);
    EXPECT_NE(said([](Sizes &s) { s.smoothing = 13; }).find("12.5 mm"), std::string::npos);
    EXPECT_NE(said([](Sizes &s) { s.fade = 26; }).find("25 mm"), std::string::npos);
}
