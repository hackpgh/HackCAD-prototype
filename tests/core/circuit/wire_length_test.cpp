// How long a wire is that lies on a body (R-ELEC-031 C3), against ways that can be worked out by hand: over the edge of a box, whose
// faces unfold to a plane, and round a cylinder.
#include "core/electronics/wire_length.h"
#include "core/kernel/kernel.h"

#include <cmath>
#include <numbers>
#include <variant>

#include <gtest/gtest.h>

#include "circuit_work.h"

namespace {

using core::electronics::WireGround;
using core::electronics::WirePath;
using kernel::Vec3;

WireGround ground_of(const kernel::Shape &shape) { return WireGround(*kernel::tessellate(shape, 0.1, 15)); }

WirePath way(const WireGround &ground, const Vec3 &from, const Vec3 &to) { return ground.paths(from, {to}).front(); }

/** The way is made of its corners. */
double sum(const WirePath &path) {
    double all = 0;
    for (std::size_t i = 1; i < path.points.size(); ++i)
        all += core::electronics::straight(path.points[i - 1], path.points[i]).length;
    return all;
}

} // namespace

TEST(circuit_wire_length, over_the_edges_of_a_box) {
    const auto ground = ground_of(*kernel::box(100, 60, 40));
    // On one face: straight.
    EXPECT_NEAR(way(ground, {10, 10, 40}, {90, 50, 40}).length, std::hypot(80, 40), 0.01);
    // From the top to a side: straight on the two faces when they lie flat, 30 + 20 across and 40 along.
    const auto over = way(ground, {30, 30, 40}, {70, 0, 20});
    EXPECT_NEAR(over.length, std::hypot(40, 50), 0.5);
    EXPECT_GE(over.length, std::hypot(40, 50) - 0.01);
    EXPECT_NEAR(sum(over), over.length, 1e-6);
    // From the top to the bottom: down one of the long sides.
    EXPECT_NEAR(way(ground, {50, 20, 40}, {50, 20, 0}).length, 20 + 40 + 20, 0.5);
}

TEST(circuit_wire_length, round_a_cylinder) {
    const auto ground = ground_of(*kernel::extrude({.outer = {kernel::Circle{{0, 0}, 25}}, .holes = {}, .plane = {}}, {0, 0, 1}, 80));
    const double half = std::numbers::pi * 25;
    EXPECT_NEAR(way(ground, {25, 0, 40}, {-25, 0, 40}).length, half, half * 0.03); // never shorter, and longer by a little over many narrow triangles
    const double slanting = std::hypot(half, 50);
    EXPECT_NEAR(way(ground, {25, 0, 15}, {-25, 0, 65}).length, slanting, slanting * 0.03);
}

TEST(circuit_wire_length, a_pin_beside_the_faces_goes_to_them_first) {
    const auto ground = ground_of(*kernel::box(100, 60, 40));
    EXPECT_NEAR(way(ground, {10, 30, 45}, {90, 30, 45}).length, 5 + 80 + 5, 5);
    EXPECT_NEAR(core::electronics::straight({0, 0, 0}, {3, 4, 12}).length, 13, 1e-9);
}
