// Revolve in the kernel (R-FEAT-005 TC-1 to TC-3).
#include "core/kernel/history.h"

#include <cmath>
#include <numbers>

#include <gtest/gtest.h>

#include "solids.h"

using namespace kernel;
using namespace solids;

namespace {

/** The plane of X and Z: x across, y up. */
const Plane STANDING{{0, 0, 0}, {1, 0, 0}, {0, -1, 0}};
const Axis UPRIGHT{{0, 0, 0}, {0, 0, 1}};

} // namespace

// TC-1
TEST(revolve, a_rectangle_on_the_axis_makes_a_cylinder_and_a_circle_a_ring) {
    const auto cylinder = revolve_traced({rectangle(0, 0, 10, 20), {}, STANDING}, UPRIGHT, 360);
    ASSERT_TRUE(cylinder) << cylinder.failure().reason;
    EXPECT_NEAR(measured(cylinder->shape).volume, 6283.185, 0.01);
    EXPECT_EQ(measured(cylinder->shape).faces, 3);

    const auto ring = revolve_traced({{Circle{{10, 5}, 2}}, {}, STANDING}, UPRIGHT, 360);
    ASSERT_TRUE(ring) << ring.failure().reason;
    EXPECT_NEAR(measured(ring->shape).volume, 789.568, 0.01);
    EXPECT_EQ(measured(ring->shape).faces, 1);

    const auto quarter = revolve_traced({rectangle(0, 0, 10, 20), {}, STANDING}, UPRIGHT, 90);
    ASSERT_TRUE(quarter) << quarter.failure().reason;
    EXPECT_NEAR(measured(quarter->shape).volume, 1570.796, 0.01);
    EXPECT_EQ(measured(quarter->shape).solids, 1);
}

// TC-1: what the faces come from. A full turn has no start and end; the side on the axis makes no face.
TEST(revolve, its_faces_come_from_the_pieces_and_ends_of_the_profile) {
    const auto full = revolve_traced({rectangle(0, 0, 10, 20), {}, STANDING}, UPRIGHT, 360);
    ASSERT_TRUE(full);
    for (const auto &froms : full->faces) {
        ASSERT_EQ(froms.size(), 1u);
        EXPECT_EQ(froms[0].what, From::What::piece);
        EXPECT_NE(froms[0].number, 3u); // the side from (0, 20) to (0, 0) lies on the axis
    }
    const auto part = revolve_traced({rectangle(0, 0, 10, 20), {}, STANDING}, UPRIGHT, 90);
    ASSERT_TRUE(part);
    int starts = 0, ends = 0;
    for (const auto &froms : part->faces)
        for (const From &from : froms) {
            starts += from.what == From::What::start;
            ends += from.what == From::What::end;
        }
    EXPECT_EQ(starts, 1);
    EXPECT_EQ(ends, 1);
}

// TC-2
TEST(revolve, a_turned_profile_intersected_with_a_blank) {
    const auto blank = moved(*box(40, 40, 400), {-20, -20, 0});
    ASSERT_TRUE(blank);
    const Outline half{Line{{0, 0}, {15, 0}},     Line{{15, 0}, {15, 300}}, Line{{15, 300}, {30, 300}},
                       Line{{30, 300}, {30, 400}}, Line{{30, 400}, {0, 400}}, Line{{0, 400}, {0, 0}}};
    const auto turned = revolve_traced({half, {}, STANDING}, UPRIGHT, 360);
    ASSERT_TRUE(turned) << turned.failure().reason;
    const auto both = combine(Boolean::intersect, *blank, turned->shape);
    ASSERT_TRUE(both) << both.failure().reason;
    EXPECT_NEAR(section_at(*both, 350), 1600, 0.01);
    EXPECT_NEAR(section_at(*both, 200), std::numbers::pi * 15 * 15, 0.01);
    EXPECT_EQ(measured(*both).solids, 1);
}

// TC-3
TEST(revolve, refuses_a_profile_across_the_axis_and_an_axis_out_of_the_plane) {
    const auto across = revolve_traced({rectangle(-5, 0, 10, 20), {}, STANDING}, UPRIGHT, 360);
    EXPECT_EQ(outcome(across), "profile_crosses_axis");
    const auto out = revolve_traced({rectangle(0, 0, 10, 20), {}, STANDING}, {{0, 0, 0}, {0, 1, 0}}, 360);
    EXPECT_EQ(outcome(out), "axis_not_in_plane");
    const auto off = revolve_traced({rectangle(0, 0, 10, 20), {}, STANDING}, {{0, 5, 0}, {0, 0, 1}}, 360);
    EXPECT_EQ(outcome(off), "axis_not_in_plane");
    EXPECT_EQ(outcome(revolve_traced({rectangle(0, 0, 10, 20), {}, STANDING}, UPRIGHT, 0)), "bad_input");
    EXPECT_EQ(outcome(revolve_traced({rectangle(0, 0, 10, 20), {}, STANDING}, UPRIGHT, 361)), "bad_input");
}

// C2: a profile that touches the axis at one point makes no hole.
TEST(revolve, a_profile_touching_the_axis_leaves_no_hole) {
    const Outline triangle{Line{{0, 0}, {10, 10}}, Line{{10, 10}, {0, 20}}, Line{{0, 20}, {0, 0}}};
    const auto turned = revolve_traced({triangle, {}, STANDING}, UPRIGHT, 360);
    ASSERT_TRUE(turned) << turned.failure().reason;
    // Two cones of radius 10 and height 10.
    EXPECT_NEAR(measured(turned->shape).volume, 2 * std::numbers::pi * 100 * 10 / 3, 0.01);
}
