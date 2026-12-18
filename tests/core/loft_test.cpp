// Loft in the kernel (R-FEAT-007 TC-1, TC-2).
#include "core/kernel/anatomy.h"
#include "core/kernel/history.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

#include <gtest/gtest.h>

#include "solids.h"

using namespace kernel;
using namespace solids;

namespace {

const Profile SQUARE{rectangle(-10, -10, 10, 10), {}, {}};
const Profile CIRCLE{{Circle{{0, 0}, 10}}, {}, {{0, 0, 30}, {1, 0, 0}, {0, 0, 1}}};

/** The area of the faces that the profiles became. */
double area_of(const Made &made, From::What what) {
    for (std::size_t i = 0; i < made.faces.size(); ++i)
        for (const From &from : made.faces[i])
            if (from.what == what)
                return measure_face(made.shape, static_cast<std::uint32_t>(i + 1))->area;
    return 0;
}

} // namespace

// TC-1
TEST(loft, a_square_into_a_circle) {
    const auto made = loft_traced({SQUARE, CIRCLE});
    ASSERT_TRUE(made) << made.failure().reason;
    const auto size = measured(made->shape);
    EXPECT_EQ(size.solids, 1);
    EXPECT_NEAR(area_of(*made, From::What::start), 400, 0.01);
    EXPECT_NEAR(area_of(*made, From::What::end), std::numbers::pi * 100, 0.01);
    EXPECT_GT(size.volume, 9424.8);
    EXPECT_LT(size.volume, 12000);

    // No side turns: every edge from the square to the circle ends at the angle it starts at.
    const auto parts = anatomy(made->shape);
    ASSERT_TRUE(parts);
    int sides = 0;
    for (const Anatomy::Edge &edge : parts->edges) {
        if (edge.from == edge.to)
            continue;
        const auto ends = looks(made->shape, Part::corner, {edge.from, edge.to});
        ASSERT_TRUE(ends);
        const Vec3 &low = (*ends)[0].centre, &high = (*ends)[1].centre;
        if (std::abs(std::abs(high.z - low.z) - 30) > 1e-6)
            continue;
        ++sides;
        const double turn = std::remainder(std::atan2(high.y, high.x) - std::atan2(low.y, low.x), 2 * std::numbers::pi);
        EXPECT_LT(std::abs(turn) * 180 / std::numbers::pi, 1.0) << "a side from " << low.x << ", " << low.y;
    }
    EXPECT_GE(sides, 4);
}

// TC-2
TEST(loft, a_guide_makes_it_widest_at_its_bulge) {
    const Path guide{Bow{{10, 0, 0}, {15, 0, 15}, {10, 0, 30}}};
    const auto made = loft_traced({SQUARE, CIRCLE}, {guide});
    ASSERT_TRUE(made) << made.failure().reason;
    const auto size = measured(made->shape);
    EXPECT_EQ(size.solids, 1);
    EXPECT_NEAR(size.high.x, 15, 0.1);
    const double low = section_at(made->shape, 5), middle = section_at(made->shape, 15), high = section_at(made->shape, 25);
    EXPECT_GT(middle, low);
    EXPECT_GT(middle, high);
}

// TC-2
TEST(loft, refuses_a_guide_beside_a_profile_and_profiles_in_one_plane) {
    const Path beside{Bow{{10, 0, 0}, {15, 0, 15}, {11, 0, 30}}};
    const auto missed = loft_traced({SQUARE, CIRCLE}, {beside});
    EXPECT_EQ(outcome(missed), "guide_misses_profile");
    const Profile flat_circle{{Circle{{40, 0}, 10}}, {}, {}};
    EXPECT_EQ(outcome(loft_traced({SQUARE, flat_circle})), "same_plane");
    EXPECT_EQ(outcome(loft_traced({SQUARE})), "bad_input");
}

// C1: three profiles in their order.
TEST(loft, goes_through_every_profile_in_order) {
    const Profile middle{rectangle(-5, -5, 5, 5), {}, {{0, 0, 15}, {1, 0, 0}, {0, 0, 1}}};
    const auto made = loft_traced({SQUARE, middle, CIRCLE});
    ASSERT_TRUE(made) << made.failure().reason;
    EXPECT_LT(section_at(made->shape, 15), 110);
    EXPECT_GT(section_at(made->shape, 15), 90);
}
