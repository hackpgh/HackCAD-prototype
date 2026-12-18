// Measuring on the exact shape (R-VIEW-011): sizes of one pick, and distances and angles between two.
#include "core/kernel/measure.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <numbers>

#include <gtest/gtest.h>

#include "solids.h"

using namespace kernel;

namespace {

constexpr double EXACT = 0.0001; // mm, R-VIEW-011 C9

/** The first part of a sort whose looks pass a test; 0 when none does. */
std::uint32_t part_where(const Shape &shape, Part part, const std::function<bool(const Looks &)> &wanted) {
    const auto parts = anatomy(shape);
    EXPECT_TRUE(parts);
    const auto count = part == Part::face ? parts->faces.size() : part == Part::edge ? parts->edges.size() : parts->corners.size();
    for (std::uint32_t n = 1; n <= count; ++n)
        if (const auto seen = looks(shape, part, {n}); seen && wanted((*seen)[0]))
            return n;
    ADD_FAILURE() << "no such part";
    return 0;
}

bool same_place(const Vec3 &a, const Vec3 &b) { return std::abs(a.x - b.x) < 1e-6 && std::abs(a.y - b.y) < 1e-6 && std::abs(a.z - b.z) < 1e-6; }

std::uint32_t corner_at(const Shape &shape, const Vec3 &at) {
    return part_where(shape, Part::corner, [&](const Looks &is) { return same_place(is.centre, at); });
}
std::uint32_t face_at(const Shape &shape, const Vec3 &centre) {
    return part_where(shape, Part::face, [&](const Looks &is) { return same_place(is.centre, centre); });
}
std::uint32_t edge_at(const Shape &shape, const Vec3 &centre) {
    return part_where(shape, Part::edge, [&](const Looks &is) { return same_place(is.centre, centre); });
}

Between between_of(const Shape &shape, Part a, std::uint32_t first, Part b, std::uint32_t second) {
    const auto result = between({shape, a, first}, {shape, b, second});
    EXPECT_TRUE(result) << (result ? "" : result.failure().reason);
    return result ? *result : Between{};
}

/** A plate 60 × 30 × 5 with two holes of 8 mm, 30 mm apart. */
Shape plate() {
    const Profile profile{solids::rectangle(0, 0, 60, 30), {{Circle{{15, 15}, 4}}, {Circle{{45, 15}, 4}}}, {}};
    const auto made = extrude(profile, {0, 0, 1}, 5);
    EXPECT_TRUE(made);
    return *made;
}

/** A box 40 × 20 × 10 whose top edge at y 20 is chamfered 2 mm at 45°: the outline across it, along X. */
Shape chamfered() {
    const Profile across{{Line{{0, 0}, {20, 0}}, Line{{20, 0}, {20, 8}}, Line{{20, 8}, {18, 10}}, Line{{18, 10}, {0, 10}}, Line{{0, 10}, {0, 0}}},
                         {},
                         {{0, 0, 0}, {0, 1, 0}, {1, 0, 0}}};
    const auto made = extrude(across, {1, 0, 0}, 40);
    EXPECT_TRUE(made);
    return *made;
}

/** A cube of 10 mm at a place. */
Shape cube(double x) {
    const auto made = moved(*box(10, 10, 10), {x, 0, 0});
    EXPECT_TRUE(made);
    return *made;
}

} // namespace

// TC-1
TEST(measure, distances_in_a_box) {
    const auto block = *box(40, 20, 10);
    const auto across = between_of(block, Part::corner, corner_at(block, {0, 0, 0}), Part::corner, corner_at(block, {40, 20, 10}));
    EXPECT_NEAR(across.distance, 45.8258, EXACT);
    EXPECT_NEAR(across.to.x - across.from.x, 40, EXACT);
    EXPECT_NEAR(across.to.y - across.from.y, 20, EXACT);
    EXPECT_NEAR(across.to.z - across.from.z, 10, EXACT);
    EXPECT_FALSE(across.angle);
    EXPECT_FALSE(across.centres);

    const auto high = between_of(block, Part::face, face_at(block, {20, 10, 10}), Part::face, face_at(block, {20, 10, 0}));
    EXPECT_NEAR(high.distance, 10, EXACT);
    EXPECT_FALSE(high.angle) << "parallel faces give a distance alone";

    const auto to_edge = between_of(block, Part::corner, corner_at(block, {0, 0, 0}), Part::edge, edge_at(block, {20, 20, 10}));
    EXPECT_NEAR(to_edge.distance, 22.3607, EXACT);
    EXPECT_NEAR(to_edge.to.y, 20, EXACT);
    EXPECT_NEAR(to_edge.to.z, 10, EXACT);
}

// TC-2
TEST(measure, round_things) {
    auto holes = plate();
    const auto measure_all = [&](const Shape &shape) {
        const auto rim = part_where(shape, Part::edge, [](const Looks &is) { return is.form == Form::circle && std::abs(is.centre.x - 15) < 1e-6 && std::abs(is.centre.z - 5) < 1e-6; });
        const auto other = part_where(shape, Part::edge, [](const Looks &is) { return is.form == Form::circle && std::abs(is.centre.x - 45) < 1e-6 && std::abs(is.centre.z - 5) < 1e-6; });
        const auto inside = part_where(shape, Part::face, [](const Looks &is) { return is.form == Form::cylinder && std::abs(is.centre.x - 15) < 1e-6; });
        const auto edge = size_of(shape, Part::edge, rim);
        ASSERT_TRUE(edge);
        ASSERT_TRUE(edge->radius);
        EXPECT_NEAR(*edge->radius, 4, EXACT);
        EXPECT_NEAR(*edge->radius * 2, 8, EXACT);
        EXPECT_NEAR(edge->length, 25.1327, EXACT);
        const auto face = size_of(shape, Part::face, inside);
        ASSERT_TRUE(face);
        ASSERT_TRUE(face->radius);
        EXPECT_NEAR(*face->radius, 4, EXACT);
        const auto both = between_of(shape, Part::edge, rim, Part::edge, other);
        EXPECT_NEAR(both.distance, 22, EXACT);
        ASSERT_TRUE(both.centres);
        EXPECT_NEAR(*both.centres, 30, EXACT);
    };
    measure_all(holes);
    ASSERT_TRUE(tessellate(holes, 0.5, 30)); // a coarse display mesh changes none of them
    measure_all(holes);
}

// TC-2, C3: two holes are cylinders with parallel axes.
TEST(measure, between_the_axes_of_two_holes) {
    const auto holes = plate();
    const auto hole = [&](double x) {
        return part_where(holes, Part::face, [x](const Looks &is) { return is.form == Form::cylinder && std::abs(is.centre.x - x) < 1e-6; });
    };
    const auto both = between_of(holes, Part::face, hole(15), Part::face, hole(45));
    ASSERT_TRUE(both.centres);
    EXPECT_NEAR(*both.centres, 30, EXACT);
    EXPECT_NEAR(both.distance, 22, EXACT);
}

// TC-3
TEST(measure, angles) {
    const auto block = chamfered();
    const auto slope = part_where(block, Part::face, [](const Looks &is) { return is.form == Form::flat && is.direction && std::abs(is.direction->y - is.direction->z) < 1e-9 && is.direction->y > 0.5; });
    const auto top = face_at(block, {20, 9, 10});
    const auto chamfer = between_of(block, Part::face, slope, Part::face, top);
    ASSERT_TRUE(chamfer.angle);
    EXPECT_NEAR(*chamfer.angle, 45, 0.001);
    EXPECT_NEAR(180 - *chamfer.angle, 135, 0.001);

    const auto side = face_at(block, {20, 0, 5}), bottom = face_at(block, {20, 10, 0});
    const auto square = between_of(block, Part::face, side, Part::face, bottom);
    ASSERT_TRUE(square.angle);
    EXPECT_NEAR(*square.angle, 90, 0.001);

    // An edge along X on the top lies parallel to the bottom: a distance and no angle.
    const auto along = edge_at(block, {20, 0, 10});
    EXPECT_FALSE(between_of(block, Part::edge, along, Part::face, bottom).angle);

    const double rise = 40 * std::tan(0.0005 * std::numbers::pi / 180);
    const Profile tilted{{Line{{0, 0}, {40, 0}}, Line{{40, 0}, {40, 10 + rise}}, Line{{40, 10 + rise}, {0, 10}}, Line{{0, 10}, {0, 0}}},
                         {},
                         {{0, 0, 0}, {1, 0, 0}, {0, -1, 0}}};
    const auto wedge = *extrude(tilted, {0, 1, 0}, 20);
    const auto lid = part_where(wedge, Part::face, [](const Looks &is) { return is.form == Form::flat && is.direction && is.direction->z > 0.9; });
    const auto base = part_where(wedge, Part::face, [](const Looks &is) { return is.form == Form::flat && is.direction && is.direction->z < -0.9; });
    const auto almost = between_of(wedge, Part::face, lid, Part::face, base);
    EXPECT_FALSE(almost.angle) << "0.0005° is parallel";
    EXPECT_NEAR(almost.distance, 10, EXACT);

    const auto flat = size_of(*box(40, 20, 10), Part::face, face_at(*box(40, 20, 10), {20, 10, 0}));
    ASSERT_TRUE(flat);
    EXPECT_NEAR(flat->area, 800, EXACT);
}

// An edge with a face that is not parallel to it: the angle of the line to the face.
TEST(measure, an_edge_and_a_face) {
    const auto block = chamfered();
    const auto slope = part_where(block, Part::face, [](const Looks &is) { return is.form == Form::flat && is.direction && std::abs(is.direction->y - is.direction->z) < 1e-9 && is.direction->y > 0.5; });
    const auto upright = edge_at(block, {0, 0, 5}); // along Z
    const auto result = between_of(block, Part::edge, upright, Part::face, slope);
    ASSERT_TRUE(result.angle);
    EXPECT_NEAR(*result.angle, 45, 0.001);
}

// TC-4
TEST(measure, between_placed_bodies) {
    const auto facing = [](double x) {
        const auto left = cube(0), right = cube(x);
        const auto result = between({left, Part::face, face_at(left, {10, 5, 5})}, {right, Part::face, face_at(right, {x, 5, 5})});
        EXPECT_TRUE(result);
        return *result;
    };
    const auto apart = facing(10.2);
    EXPECT_NEAR(apart.distance, 0.2, EXACT);
    EXPECT_EQ(apart.contact, Contact::apart);
    const auto touching = facing(10);
    EXPECT_NEAR(touching.distance, 0, EXACT);
    EXPECT_EQ(touching.contact, Contact::touching);
    const auto overlapping = facing(9);
    EXPECT_NEAR(overlapping.distance, 1, EXACT);
    EXPECT_EQ(overlapping.contact, Contact::overlapping);

    const auto block = cube(0);
    const auto same = between_of(block, Part::face, face_at(block, {10, 5, 5}), Part::face, face_at(block, {5, 5, 10}));
    EXPECT_EQ(same.contact, Contact::apart) << "two faces of one body";
    EXPECT_NEAR(same.distance, 0, EXACT);
}

// C10 in the kernel: a part that is not there gives no value.
TEST(measure, a_missing_part_gives_an_error) {
    const auto block = *box(10, 10, 10);
    const auto none = size_of(block, Part::edge, 99);
    ASSERT_FALSE(none);
    EXPECT_EQ(none.failure().reason, "The body has no edge 99.");
    EXPECT_FALSE(between({block, Part::face, 1}, {block, Part::corner, 40}));
}

// C9: exact for bodies up to 2000 mm.
TEST(measure, exact_on_large_bodies) {
    const auto big = *box(2000, 2000, 2000);
    const auto result = between_of(big, Part::corner, corner_at(big, {0, 0, 0}), Part::corner, corner_at(big, {2000, 2000, 2000}));
    EXPECT_NEAR(result.distance, 2000 * std::sqrt(3.0), EXACT);
}
