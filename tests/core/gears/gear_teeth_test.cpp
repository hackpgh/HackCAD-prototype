// How many teeth a pair of gears gets: the ratio, the distance and what is offered when nothing fits (R-MOT-003 TC-1 to TC-3).
#include "core/features/gear_teeth.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <string>
#include <tuple>
#include <vector>

namespace {

using features::gear::choose;
using features::gear::Pair;
using features::gear::Wish;

Wish asked(double ratio, double module = 1) { return {.ratio = ratio, .teeth = {}, .module = module, .angle = 20, .backlash = 0.1, .distance = {}}; }

TEST(GearTeeth, FreeShaftsGetTheSmallestPinionFromTwentyTeethUp) {
    for (const auto &[ratio, pinion, gear, distance] :
         {std::tuple(3.0, 20, 60, 40.0), std::tuple(2.5, 20, 50, 35.0), std::tuple(7.0 / 3, 21, 49, 35.0), std::tuple(1.0, 20, 20, 20.0), std::tuple(10.0, 20, 200, 110.0)}) {
        const auto choice = choose(asked(ratio));
        ASSERT_TRUE(choice.pair) << choice.problem;
        EXPECT_EQ(choice.pair->pinion, pinion);
        EXPECT_EQ(choice.pair->gear, gear);
        EXPECT_NEAR(choice.pair->distance(), distance, 1e-12);
    }
}

TEST(GearTeeth, FixedShaftsGiveTeethForBothOrOffers) {
    auto wish = asked(3);
    wish.distance = 40;
    auto choice = choose(wish);
    ASSERT_TRUE(choice.pair) << choice.problem;
    EXPECT_EQ(choice.pair->pinion, 20);
    EXPECT_EQ(choice.pair->gear, 60);
    wish.ratio = 2.5;
    choice = choose(wish);
    EXPECT_FALSE(choice.pair);
    EXPECT_NE(choice.problem, "");
    ASSERT_EQ(choice.offers.size(), 2U);
    EXPECT_EQ(choice.offers[0].pinion, 23);
    EXPECT_EQ(choice.offers[0].gear, 57);
    EXPECT_EQ(features::gear::ratio_text(choice.offers[0].ratio()), "2.48 : 1");
    EXPECT_EQ(choice.offers[1].pinion, 22);
    EXPECT_EQ(choice.offers[1].gear, 58);
    EXPECT_EQ(features::gear::ratio_text(choice.offers[1].ratio()), "2.64 : 1");
}

TEST(GearTeeth, AnotherToothSizeIsOfferedWhenItGivesTheRatio) {
    auto wish = asked(3);
    wish.distance = 45; // 90 teeth of module 1 are not 1 to 3, 60 of 1.5 are
    const auto choice = choose(wish);
    EXPECT_FALSE(choice.pair);
    ASSERT_EQ(choice.offers.size(), 3U);
    EXPECT_EQ(choice.offers[2], (Pair{15, 45, 1.5, 20, 0.1}));
    wish.distance = 40.3; // no size with a name fits here
    const auto odd = choose(wish);
    EXPECT_FALSE(odd.pair);
    ASSERT_FALSE(odd.offers.empty());
    EXPECT_NEAR(odd.offers.back().distance(), 40.3, 1e-9);
    EXPECT_NEAR(odd.offers.back().ratio(), 3, 0.2);
}

TEST(GearTeeth, WhatIsOutsideTheRangeIsRefusedWithTheRange) {
    const auto problem = [](Wish wish) {
        const auto choice = choose(wish);
        EXPECT_FALSE(choice.pair);
        return choice.problem;
    };
    auto wish = asked(3);
    wish.teeth = {{11, 33}};
    EXPECT_NE(problem(wish).find("from 12 to 200 teeth"), std::string::npos);
    EXPECT_NE(problem(asked(0)).find("from 1 : 1 to 10 : 1"), std::string::npos);
    EXPECT_NE(problem(asked(12)).find("from 1 : 1 to 10 : 1"), std::string::npos);
    wish = asked(3);
    wish.angle = 40;
    EXPECT_NE(problem(wish).find("from 14.5 to 25°"), std::string::npos);
}

TEST(GearTeeth, EveryRatioGetsAPairThatSaysHowNearItIs) {
    std::mt19937 random{3};
    for (int i = 0; i < 2000; ++i) {
        const double ratio = 1 + static_cast<double>(random() % 9001) / 1000, module = features::gear::PRESETS[random() % 3].module;
        const auto choice = choose(asked(ratio, module));
        ASSERT_TRUE(choice.pair) << ratio << ": " << choice.problem;
        const auto &pair = *choice.pair;
        EXPECT_EQ(choice.asked, ratio);
        EXPECT_GE(pair.pinion, 20);
        EXPECT_LE(pair.gear, 200);
        EXPECT_NEAR(pair.ratio(), static_cast<double>(pair.gear) / pair.pinion, 1e-12);
        EXPECT_NEAR(pair.distance(), module * (pair.pinion + pair.gear) / 2, 1e-12);
        EXPECT_LE(std::abs(pair.ratio() - ratio), 0.5 / 20 + 1e-9) << ratio; // half a tooth of the pinion with 20
        // No smaller pinion gives this ratio exactly.
        if (std::abs(pair.pinion * ratio - pair.gear) < 1e-6)
            for (int fewer = 20; fewer < pair.pinion; ++fewer)
                EXPECT_GE(std::abs(fewer * ratio - std::round(fewer * ratio)), 1e-6);
    }
}

TEST(GearTeeth, WhateverIsOfferedFitsTheShaftsAndIsAPairByItself) {
    std::mt19937 random{4};
    int fitted = 0, offered = 0;
    for (int i = 0; i < 2000; ++i) {
        auto wish = asked(1 + static_cast<double>(random() % 91) / 10, features::gear::PRESETS[random() % 3].module);
        wish.distance = 20 + static_cast<double>(random() % 1000) / 10;
        const auto choice = choose(wish);
        if (choice.pair) {
            ++fitted;
            EXPECT_NEAR(choice.pair->distance(), *wish.distance, 0.005);
            EXPECT_NEAR(choice.pair->ratio(), *wish.ratio, 0.005);
        }
        for (const auto &offer : choice.offers) {
            ++offered;
            EXPECT_NEAR(offer.distance(), *wish.distance, 0.005);
            auto taken = wish;
            taken.ratio.reset();
            taken.teeth = {{offer.pinion, offer.gear}};
            taken.module = offer.module;
            const auto again = choose(taken);
            ASSERT_TRUE(again.pair) << again.problem;
            EXPECT_EQ(*again.pair, offer);
        }
    }
    EXPECT_GT(fitted, 20);
    EXPECT_GT(offered, 1000);
}

TEST(GearTeeth, ANozzleNeedsTipsAsWideAsItsLine) {
    using features::gear::least_teeth;
    EXPECT_NEAR(features::gear::line_width(0.4), 0.45, 1e-12);
    EXPECT_EQ(least_teeth(1, 20, 0.22, 0.4), 12);
    EXPECT_EQ(least_teeth(1.5, 20, 0.22, 0.4), 12);
    EXPECT_GT(least_teeth(0.8, 20, 0.22, 0.4), 12);
    EXPECT_GT(least_teeth(1, 20, 0.22, 0.8), 12);
    const auto fine = features::gear::remarks({12, 36, 0.8, 20, 0.22}, 0.4);
    ASSERT_FALSE(fine.empty());
    EXPECT_NE(fine.front().find("less than one line of the printer (0.45 mm)"), std::string::npos) << fine.front();
    EXPECT_TRUE(features::gear::remarks({20, 60, 1, 20, 0.22}, 0.4).empty());
}

} // namespace
