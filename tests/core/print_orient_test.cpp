// Orientations of a body on the bed (R-PRT-006) and the surfaces that need support (R-PRT-007).
#include "core/print/orient.h"

#include "core/kernel/kernel.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "print_shapes.h"

namespace {

using core::print::Candidate;
using core::print::OrientOptions;
using core::print::Vec3;
using namespace print_shapes;

const core::print::Size MK4{.x = 250, .y = 210, .z = 220};

const Vec3 MODELLED{0, 0, -1};

bool same(const Vec3 &a, const Vec3 &b) { return core::print::dot_of(a, b) > 0.9999; }

// The T of TC-1: a 60 x 10 bar on a 10 x 40 stem, drawn in XZ, 30 deep along Y.
kernel::Shape t_shape() { return side_prism({{25, 0}, {35, 0}, {35, 40}, {60, 40}, {60, 50}, {0, 50}, {0, 40}, {25, 40}}, 30); }

double tan_degrees(double angle) { return std::tan(angle * std::numbers::pi / 180); }

// A block on a 10 mm base whose right side leans out at `angle` from vertical, so that it faces down (R-PRT-007 TC-1).
kernel::Shape leaning(double angle) { return side_prism({{0, 0}, {10, 0}, {10 + 20 * tan_degrees(angle), 20}, {0, 20}}, 10); }

} // namespace

// R-PRT-006 TC-1 (a)
TEST(print_orient, a_box) {
    const auto body = solid(box_at(0, 0, 0, 60, 40, 20));
    const auto found = core::print::orientations(body, {.limit = 45, .bed = MK4, .most = 6});
    ASSERT_TRUE(found);
    ASSERT_EQ(found->candidates.size(), 3u) << "the opposite sides repeat";
    const auto &best = found->candidates.front();
    EXPECT_NEAR(best.contact, 2400, 1e-6);
    EXPECT_NEAR(best.height, 20, 1e-6);
    EXPECT_EQ(best.support.areas, 0);
    EXPECT_EQ(best.support.area, 0);
    EXPECT_EQ(best.finish, "smooth");
    EXPECT_EQ(found->reason, "contact");
    for (const auto &candidate : found->candidates)
        EXPECT_TRUE(candidate.flat && candidate.stable);
}

// R-PRT-006 TC-1 (b): the contact is the side of the hull it rests on, 2000 mm2 for the T-shaped end against 1800 for the
// bar, so with no support either way the end wins.
TEST(print_orient, a_t_shape) {
    const auto body = solid(t_shape());
    const auto found = core::print::orientations(body, {.limit = 45, .bed = MK4, .most = 6});
    ASSERT_TRUE(found);
    const auto &best = found->candidates.front();
    EXPECT_TRUE(same(best.down, {0, -1, 0}) || same(best.down, {0, 1, 0})) << "a T-shaped end down";
    EXPECT_NEAR(best.height, 30, 1e-6);
    EXPECT_NEAR(best.contact, 2000, 1e-6);
    EXPECT_EQ(best.support.areas, 0);
    EXPECT_EQ(found->reason, "contact");
    EXPECT_EQ(std::ranges::count_if(found->candidates, [](const Candidate &c) { return std::abs(c.down.y) > 0.99; }), 1)
        << "the other end repeats it";
    const auto stem = std::ranges::find_if(found->candidates, [](const Candidate &c) { return same(c.down, MODELLED); });
    ASSERT_NE(stem, found->candidates.end()) << "stem down is stable";
    EXPECT_NEAR(stem->support.area, 1500, 15);
    EXPECT_EQ(stem->support.areas, 2) << "both arms";
    EXPECT_FALSE(stem->support.tree);
}

// R-PRT-006 C8: a flat face that the member picks is a candidate of its own.
TEST(print_orient, a_picked_face) {
    const auto body = solid(t_shape());
    std::uint32_t top = 0;
    for (std::uint32_t face = 1; face < 20 && !top; ++face)
        if (const auto normal = core::print::face_normal(body, face); normal && same(*normal, {0, 0, 1}))
            top = face;
    ASSERT_NE(top, 0u);
    const auto picked = core::print::candidate_on(body, *core::print::face_normal(body, top), 45);
    EXPECT_NEAR(picked.height, 50, 1e-6);
    EXPECT_NEAR(picked.contact, 1800, 1e-6);
    EXPECT_EQ(picked.support.areas, 0);
}

// R-PRT-006 TC-2
TEST(print_orient, finish_words) {
    using core::print::operator-;
    const auto block = solid(box_at(0, 0, 0, 40, 40, 20));
    EXPECT_EQ(core::print::finish_of(core::print::slope_share(block, MODELLED)), "smooth");
    const double rise = 40 * tan_degrees(10);
    const auto sloped = solid(side_prism({{0, 0}, {40, 0}, {40, 20}, {0, 20 + rise}}, 40));
    // The share, measured here from the triangles: those tilted 1 to 30 degrees from horizontal, of all.
    double tilted = 0, all = 0;
    for (const auto &t : sloped.triangles) {
        const auto doubled = core::print::cross_of(sloped.points[t.corners[1]] - sloped.points[t.corners[0]],
                                                   sloped.points[t.corners[2]] - sloped.points[t.corners[0]]);
        const double area = core::print::length_of(doubled) / 2;
        const double tilt = std::acos(std::min(1.0, std::abs(doubled.z) / (2 * area))) * 180 / std::numbers::pi;
        all += area;
        if (tilt >= 1 && tilt <= 30)
            tilted += area;
    }
    const double share = tilted / all;
    EXPECT_NEAR(core::print::slope_share(sloped, MODELLED), share, 1e-9);
    EXPECT_EQ(core::print::finish_of(core::print::slope_share(sloped, MODELLED)), share < 0.05 ? "smooth" : share <= 0.2 ? "fair" : "rough");
    EXPECT_NE(core::print::finish_of(share), "smooth");
}

// R-PRT-006 TC-3
TEST(print_orient, a_ball_has_no_flat_side) {
    const auto body = core::print::solid_of(ball(15, 24, 48), true);
    const auto found = core::print::orientations(body, {.limit = 45, .bed = MK4, .most = 6});
    ASSERT_TRUE(found);
    EXPECT_FALSE(found->candidates.empty());
    EXPECT_LE(found->candidates.size(), 3u);
    EXPECT_EQ(found->reason, "no_flat");
    for (const auto &candidate : found->candidates)
        EXPECT_FALSE(candidate.flat);
}

// R-PRT-006 C7: a newer request stops the search.
TEST(print_orient, stops) {
    const auto body = core::print::solid_of(ball(15, 24, 48), true);
    EXPECT_FALSE(core::print::orientations(body, {}, [] { return true; }));
}

// R-PRT-007 TC-1
TEST(print_supports, the_limit) {
    for (const double angle : {44.0, 45.0, 46.0}) {
        const auto body = solid(leaning(angle));
        const auto marked = core::print::overhangs(body, MODELLED, 45);
        EXPECT_EQ(marked.areas, angle > 45.5 ? 1 : 0) << angle;
        EXPECT_EQ(core::print::overhangs(body, MODELLED, 50).areas, 0) << angle << " with a profile of 50 degrees";
    }
}

// R-PRT-007 TC-2
TEST(print_supports, a_table) {
    std::vector<kernel::Shape> parts{box_at(0, 0, 20, 60, 60, 5)};
    for (const auto &[x, y] : {std::pair{0.0, 0.0}, {50.0, 0.0}, {0.0, 50.0}, {50.0, 50.0}})
        parts.push_back(box_at(x, y, 0, 10, 10, 20));
    const auto table = solid(joined(parts));
    const auto legs_down = core::print::overhangs(table, MODELLED, 45);
    EXPECT_EQ(legs_down.areas, 1);
    EXPECT_NEAR(legs_down.area, 3200, 32);
    EXPECT_FALSE(legs_down.tree) << "it lies over the bed";
    const auto top_down = core::print::overhangs(table, {0, 0, 1}, 45);
    EXPECT_EQ(top_down.areas, 0);
}

// R-PRT-007 C5: an overhang over the body itself asks for tree supports.
TEST(print_supports, a_c_shape_wants_trees) {
    const auto c = solid(side_prism({{0, 0}, {40, 0}, {40, 10}, {10, 10}, {10, 30}, {40, 30}, {40, 40}, {0, 40}}, 20));
    const auto found = core::print::overhangs(c, MODELLED, 45);
    EXPECT_EQ(found.areas, 1);
    EXPECT_NEAR(found.area, 600, 6);
    EXPECT_TRUE(found.tree);
}
