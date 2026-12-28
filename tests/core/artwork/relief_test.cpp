/**
 * @file
 * Artwork raised from faces and sunk into them by the kernel (R-FEAT-028 C1 to C3, C7).
 */
#include "core/kernel/face.h"
#include "core/kernel/relief.h"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>
#include <vector>

namespace {

using namespace kernel;
constexpr double PI = std::numbers::pi;

Outline rectangle(double x, double y, double w, double h) {
    return {Line{{x, y}, {x + w, y}}, Line{{x + w, y}, {x + w, y + h}}, Line{{x + w, y + h}, {x, y + h}}, Line{{x, y + h}, {x, y}}};
}

Shape block(double w, double d, double h) { return *extrude({rectangle(0, 0, w, d), {}, {}}, {0, 0, 1}, h); }
Shape rod(double r, double h) { return *extrude({{Circle{{0, 0}, r}}, {}, {}}, {0, 0, 1}, h); }

/** The face whose tangent plane at a point goes through that point, looking along `normal`. */
std::uint32_t face_at(const Shape &shape, const Vec3 &at, const Vec3 &normal) {
    const auto all = static_cast<std::uint32_t>(measure(shape)->faces);
    for (std::uint32_t i = 1; i <= all; ++i) {
        const auto plane = tangent_plane(shape, i, at);
        if (plane && std::hypot(plane->origin.x - at.x, plane->origin.y - at.y, plane->origin.z - at.z) < 1e-6 &&
            plane->normal.x * normal.x + plane->normal.y * normal.y + plane->normal.z * normal.z > 0.99)
            return i;
    }
    return 0;
}

std::size_t unnamed(const Relieved &made) {
    std::size_t count = 0;
    for (const auto &from : made.made.faces)
        count += from.empty() ? 1 : 0;
    return count;
}

Shape turned_solid(const Profile &profile) { return revolve_traced(profile, {}, 360)->shape; }

TEST(Relief, a_free_outline_with_a_hole_on_a_flat_face) {
    const auto body = block(100, 60, 10);
    const Plane top{{50, 30, 10}, {1, 0, 0}, {0, 0, 1}};
    const Outline round = as_beziers(Circle{{0, 0}, 8});
    ASSERT_EQ(round.size(), 4U);
    const Relief how{.face = face_at(body, {50, 30, 10}, {0, 0, 1}), .plane = top, .depth = 0.6, .raise = true};
    ASSERT_NE(how.face, 0U);
    const auto raised = relief(body, {{round, {rectangle(-2, -2, 4, 4)}, {}}}, how);
    ASSERT_TRUE(raised) << raised.failure().reason;
    EXPECT_NEAR(measure(raised->made.shape)->volume, 60000 + (PI * 64 - 16) * 0.6, 0.001);
    EXPECT_EQ(unnamed(*raised), 0U);
}

TEST(Relief, overlapping_shapes_become_one) {
    const auto body = block(100, 60, 10);
    Relief how{.face = face_at(body, {50, 30, 10}, {0, 0, 1}), .plane = {{50, 30, 10}}, .depth = 1};
    const std::vector<Profile> two{{rectangle(0, 0, 10, 10), {}, {}}, {rectangle(5, 5, 10, 10), {}, {}}};
    for (const bool raise : {false, true}) {
        how.raise = raise;
        const auto made = relief(body, two, how);
        ASSERT_TRUE(made) << made.failure().reason;
        EXPECT_NEAR(measure(made->made.shape)->volume, 60000 + (raise ? 175 : -175), 0.001);
        EXPECT_EQ(unnamed(*made), 0U);
    }
}

TEST(Relief, too_deep_is_refused_unless_it_may_go_through) {
    const auto body = block(100, 60, 2);
    Relief how{.face = face_at(body, {50, 30, 2}, {0, 0, 1}), .plane = {{50, 30, 2}}, .depth = 2};
    const std::vector<Profile> one{{rectangle(0, 0, 10, 10), {}, {}}};
    const auto refused = relief(body, one, how);
    ASSERT_FALSE(refused);
    EXPECT_EQ(refused.failure().reason, "This goes through the part.");
    how.depth = 1.9;
    EXPECT_TRUE(relief(body, one, how));
    how.through = true;
    const auto open = relief(body, one, how);
    ASSERT_TRUE(open) << open.failure().reason;
    EXPECT_NEAR(measure(open->made.shape)->volume, 12000 - 200, 0.001);
}

/** R-FEAT-028 TC-2: 40 mm run round a cylinder of 25 mm radius as 40 mm. */
TEST(Relief, a_cylinder_keeps_the_lengths) {
    const auto body = rod(25, 60);
    const Plane at{{25, 0, 30}, {0, 1, 0}, {1, 0, 0}};
    Relief how{.face = face_at(body, {25, 0, 30}, {1, 0, 0}), .plane = at, .depth = 1, .raise = true};
    ASSERT_NE(how.face, 0U);
    const Profile band{rectangle(-20, -5, 40, 10), {}, {}};
    const auto raised = relief(body, {band}, how);
    ASSERT_TRUE(raised) << raised.failure().reason;
    EXPECT_EQ(unnamed(*raised), 0U);
    const double sector = 40.0 / 25;
    EXPECT_NEAR(sector * 180 / PI, 91.67, 0.05);
    EXPECT_NEAR(measure(raised->made.shape)->volume - PI * 625 * 60, sector / 2 * (26 * 26 - 25 * 25) * 10, 0.01);
    how.raise = false;
    how.plane.x_axis = {0, std::sqrt(0.5), std::sqrt(0.5)}; // askew
    const auto sunk = relief(body, {{as_beziers(Circle{{0, 0}, 8}), {rectangle(-2, -2, 4, 4)}, {}}}, how);
    ASSERT_TRUE(sunk) << sunk.failure().reason;
    EXPECT_EQ(unnamed(*sunk), 0U);
    // An area A on the surface is A / 25 * (25 squared - 24 squared) / 2 deep down.
    EXPECT_NEAR(PI * 625 * 60 - measure(sunk->made.shape)->volume, (PI * 64 - 16) / 25 * 24.5, 0.01);
}

TEST(Relief, inside_a_hole_round_a_cone_and_on_a_ball) {
    const auto tube = turned_solid({{Line{{20, 0}, {30, 0}}, Line{{30, 0}, {30, 40}}, Line{{30, 40}, {20, 40}}, Line{{20, 40}, {20, 0}}}, {}, {{}, {1, 0, 0}, {0, -1, 0}}});
    const Profile mark{as_beziers(Circle{{0, 0}, 5}), {}, {}};
    Relief how{.face = face_at(tube, {20, 0, 20}, {-1, 0, 0}), .plane = {{20, 0, 20}, {0, -1, 0}, {-1, 0, 0}}, .depth = 1};
    ASSERT_NE(how.face, 0U);
    const auto in_hole = relief(tube, {mark}, how);
    ASSERT_TRUE(in_hole) << in_hole.failure().reason;
    EXPECT_NEAR(measure(tube)->volume - measure(in_hole->made.shape)->volume, PI * 25 / 20 * (21 * 21 - 400) / 2, 0.01);

    const auto cone = turned_solid({{Line{{0, 0}, {30, 0}}, Line{{30, 0}, {15, 40}}, Line{{15, 40}, {0, 40}}, Line{{0, 40}, {0, 0}}}, {}, {{}, {1, 0, 0}, {0, -1, 0}}});
    const double slant = std::hypot(40, 15);
    const Vec3 out{40 / slant, 0, 15 / slant};
    how = {.face = face_at(cone, {22.5, 0, 20}, out), .plane = {{22.5, 0, 20}, {0, 1, 0}, out}, .depth = 0.5};
    ASSERT_NE(how.face, 0U);
    for (const bool raise : {false, true}) {
        how.raise = raise;
        const auto on_cone = relief(cone, {mark}, how);
        ASSERT_TRUE(on_cone) << on_cone.failure().reason;
        EXPECT_EQ(unnamed(*on_cone), 0U);
        EXPECT_NEAR(std::abs(measure(cone)->volume - measure(on_cone->made.shape)->volume), PI * 25 * 0.5, 0.7);
    }

    const auto ball = turned_solid({{Arc{{0, -20}, {20, 0}, {0, 20}}, Line{{0, 20}, {0, -20}}}, {}, {{}, {1, 0, 0}, {0, -1, 0}}});
    how = {.face = face_at(ball, {20, 0, 0}, {1, 0, 0}), .plane = {{20, 0, 0}, {0, 1, 0}, {1, 0, 0}}, .depth = 0.5};
    ASSERT_NE(how.face, 0U);
    for (const bool raise : {false, true}) {
        how.raise = raise;
        const auto on_ball = relief(ball, {mark}, how);
        ASSERT_TRUE(on_ball) << on_ball.failure().reason;
        EXPECT_EQ(unnamed(*on_ball), 0U);
        EXPECT_NEAR(std::abs(measure(ball)->volume - measure(on_ball->made.shape)->volume), PI * 25 * 0.5, 0.01);
    }
}

/** Shapes that stand alone are set in without a boolean operation, the others with one: the result is the same solid. */
TEST(Relief, shapes_alone_nested_and_in_the_way) {
    const Shape plate = *extrude({rectangle(0, 0, 100, 60), {{Circle{{80, 30}, 5}}}, {}}, {0, 0, 1}, 10);
    const Vec3 up{0, 0, 1};
    Relief how{.face = face_at(plate, {50, 30, 10}, up), .plane = {{0, 0, 10}, {1, 0, 0}, up}, .depth = 2};
    ASSERT_NE(how.face, 0U);
    const double before = measure(plate)->volume;
    const std::vector<Profile> shapes{
        {rectangle(5, 5, 30, 30), {rectangle(10, 10, 20, 20)}, {}}, // a frame
        {rectangle(12, 12, 16, 16), {{Circle{{20, 20}, 4}}}, {}},   // another one in its opening
        {{Circle{{20, 20}, 2}}, {}, {}},                            // and a disc in that
        {rectangle(50, 5, 10, 10), {}, {}},
        {rectangle(55, 10, 10, 10), {}, {}}, // over the one before
        {rectangle(95, 50, 10, 5), {}, {}},  // over the edge
        {rectangle(70, 28, 7, 4), {}, {}},   // into the hole
    };
    const double alone = 900 - 400 + 256 - 16 * PI + 4 * PI + 175;
    const double at_hole = 28 - (2 * std::sqrt(21.0) + 25 * std::asin(0.4) - 4 * 3);
    for (const bool raise : {false, true}) {
        how.raise = raise;
        const auto made = relief(plate, shapes, how);
        ASSERT_TRUE(made) << made.failure().reason;
        EXPECT_EQ(unnamed(*made), 0U);
        EXPECT_TRUE(made->over_edge);
        const double area = raise ? alone + 50 + 28 : alone + 25 + at_hole;
        EXPECT_NEAR(measure(made->made.shape)->volume, before + (raise ? 2 : -2) * area, 0.001);
    }
}

/** Hundreds of shapes take no longer than a few, so that a scale or a drawing does not hold up the work. */
TEST(Relief, two_thousand_shapes) {
    const auto body = block(210, 110, 10);
    Relief how{.face = face_at(body, {50, 30, 10}, {0, 0, 1}), .plane = {{0, 0, 10}}, .depth = 1};
    std::vector<Profile> shapes;
    for (int i = 0; i < 2000; ++i)
        shapes.push_back({rectangle(4 + 4 * (i % 50), 4 + 2.5 * (i / 50), 2, 1.5), {}, {}});
    for (const bool raise : {false, true}) {
        how.raise = raise;
        const auto made = relief(body, shapes, how);
        ASSERT_TRUE(made) << made.failure().reason;
        EXPECT_EQ(unnamed(*made), 0U);
        EXPECT_NEAR(measure(made->made.shape)->volume, 231000 + (raise ? 6000 : -6000), 0.001);
    }
}

} // namespace
