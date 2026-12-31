// Whether the teeth of a pair run free over a full turn, for random pairs at random places (R-MOT-004 TC-1, TC-3).
#include "core/features/gear_mesh.h"
#include "core/features/gear_teeth.h"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>
#include <random>
#include <string>

namespace {

using features::gear::check;
using features::gear::Pair;
using features::gear::Standing;

const auto NEVER = [] { return false; };

/** The pair as the generator puts it. */
Standing standing(const Pair &pair, double direction, double distance) {
    return {.pinion = pair.small_one(),
            .gear = pair.large_one(),
            .distance = distance,
            .direction = direction,
            .pinion_turn = features::gear::pinion_turn(pair.pinion, pair.gear, direction),
            .gear_turn = 0,
            .per_turn = -pair.ratio()};
}

TEST(GearMesh, TwentyAndSixtyTeethRunFreeAtFortyMillimetres) {
    const Pair pair{20, 60, 1, 20, 0.1};
    const auto good = *check(standing(pair, 0, 40), NEVER);
    EXPECT_FALSE(good.overlap);
    EXPECT_FALSE(good.apart);
    EXPECT_GE(good.looked, 20 * 60);
    // Nearer by 0.2 mm the flanks come 2 * 0.2 * tan 20° = 0.146 mm nearer, more than the backlash of 0.1 mm.
    const auto near_by = *check(standing(pair, 0, 39.8), NEVER);
    ASSERT_TRUE(near_by.overlap);
    EXPECT_GT(near_by.overlap->size, 0.02); // on the flanks; the tips go somewhat deeper into the feet
    EXPECT_LT(near_by.overlap->size, 0.06);
    EXPECT_GE(near_by.overlap->angle, 0);
    EXPECT_LT(near_by.overlap->angle, 6);
    const auto far_off = *check(standing(pair, 0, 41.5), NEVER);
    EXPECT_FALSE(far_off.overlap);
    ASSERT_TRUE(far_off.apart);
    EXPECT_GT(far_off.apart->size, 0.15);
}

TEST(GearMesh, RandomPairsRunFreeWhereTheGeneratorPutsThem) {
    std::mt19937 random{109};
    for (int i = 0; i < 60; ++i) {
        Pair pair{.pinion = 12 + static_cast<int>(random() % 30)};
        pair.gear = std::min(200, pair.pinion + static_cast<int>(random() % static_cast<unsigned>(pair.pinion * 5)));
        pair.module = 0.5 + 0.1 * static_cast<double>(random() % 20);
        pair.angle = 18 + static_cast<double>(random() % 8);
        pair.backlash = std::min(pair.module / 2, 0.05 + 0.01 * static_cast<double>(random() % 30));
        const double direction = static_cast<double>(random() % 3600) / 10;
        SCOPED_TRACE(std::to_string(pair.pinion) + "/" + std::to_string(pair.gear) + " module " + std::to_string(pair.module) + " angle " +
                     std::to_string(pair.angle) + " backlash " + std::to_string(pair.backlash) + " at " + std::to_string(direction));
        const auto mesh = *check(standing(pair, direction, pair.distance()), NEVER);
        EXPECT_FALSE(mesh.overlap) << mesh.overlap->size;
        EXPECT_FALSE(mesh.apart) << mesh.apart->size;
        // The backlash is there: the flanks are half of it apart on both sides of the teeth that carry.
        EXPECT_NEAR(mesh.widest, pair.backlash / 2 * std::cos(pair.angle * std::numbers::pi / 180), 0.012);
        // Nearer than the backlash allows they overlap, and by as much as the flanks came nearer.
        const double slope = std::tan(pair.angle * std::numbers::pi / 180), nearer = (pair.backlash / 2 + 0.05) / slope;
        if (nearer < 0.2 * pair.module) {
            const auto tight = *check(standing(pair, direction, pair.distance() - nearer), NEVER);
            ASSERT_TRUE(tight.overlap);
            EXPECT_GT(tight.deepest, 0.05 * std::cos(pair.angle * std::numbers::pi / 180) - 0.012);
            EXPECT_LT(tight.deepest, nearer); // nothing goes deeper than the gears came nearer
        }
        const auto loose = *check(standing(pair, direction, pair.distance() + 2.1 * pair.module), NEVER);
        EXPECT_TRUE(loose.apart);
        // Half a tooth wrong is found, however the pair stands.
        auto wrong = standing(pair, direction, pair.distance());
        wrong.pinion_turn += 180.0 / pair.pinion;
        EXPECT_TRUE(check(wrong, NEVER)->overlap);
    }
}

TEST(GearMesh, ARatioThatIsNotThatOfTheTeethCollidesLaterInTheTurn) {
    auto pair = standing({20, 60, 1, 20, 0.2}, 30, 40);
    pair.per_turn = -3.02;
    const auto mesh = *check(pair, NEVER);
    ASSERT_TRUE(mesh.overlap);
    EXPECT_GT(mesh.overlap->angle, 5);
}

TEST(GearMesh, ItStopsWhenItIsTold) {
    EXPECT_FALSE(check(standing({20, 60, 1, 20, 0.2}, 30, 40), [] { return true; }));
}

} // namespace
