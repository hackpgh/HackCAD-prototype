// Sweep in the kernel (R-FEAT-006 TC-1 to TC-4).
#include "core/kernel/anatomy.h"
#include "core/kernel/history.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "solids.h"

using namespace kernel;
using namespace solids;

namespace {

/** The flat faces of a shape whose outward normal is this one. */
std::optional<std::uint32_t> face_facing(const Shape &shape, const Vec3 &normal) {
    const auto count = measured(shape).faces;
    std::vector<std::uint32_t> all;
    for (int i = 1; i <= count; ++i)
        all.push_back(static_cast<std::uint32_t>(i));
    const auto seen = looks(shape, Part::face, all);
    if (!seen)
        return std::nullopt;
    for (std::size_t i = 0; i < seen->size(); ++i) {
        const auto &d = (*seen)[i].direction;
        if ((*seen)[i].form == Form::flat && d && std::abs(d->x - normal.x) + std::abs(d->y - normal.y) +
                                                         std::abs(d->z - normal.z) < 1e-6)
            return all[i];
    }
    return std::nullopt;
}

/** The normal of the end face, which lies at `at`. */
std::optional<Vec3> normal_at_end(const Made &made) {
    for (std::size_t i = 0; i < made.faces.size(); ++i)
        for (const From &from : made.faces[i])
            if (from.what == From::What::end) {
                const auto seen = looks(made.shape, Part::face, {static_cast<std::uint32_t>(i + 1)});
                if (seen && (*seen)[0].direction)
                    return (*seen)[0].direction;
            }
    return std::nullopt;
}

/** The body with rounded vertical corners that the toaster is made of: 90 wide, 60 deep, 70 high. */
Shape toaster() {
    const auto block = box(90, 60, 70);
    const auto sides = anatomy(*block);
    std::vector<std::uint32_t> upright;
    for (std::uint32_t edge = 1; edge <= sides->edges.size(); ++edge) {
        const auto seen = looks(*block, Part::edge, {edge});
        if (seen && (*seen)[0].direction && std::abs((*seen)[0].direction->z) > 0.99)
            upright.push_back(edge);
    }
    EXPECT_EQ(upright.size(), 4u);
    const auto rounded = round_edges(*block, upright, 8);
    EXPECT_TRUE(rounded);
    return rounded->shape;
}

} // namespace

// TC-1
TEST(sweep, a_round_profile_along_a_line_and_an_arc) {
    const double r = 10, s = std::sin(std::numbers::pi / 4);
    const Path path{Segment{{0, 0, 0}, {50, 0, 0}}, Bow{{50, 0, 0}, {50 + r * s, r - r * s, 0}, {60, 10, 0}}};
    const auto profile = round_profile(path, 2);
    ASSERT_TRUE(profile) << profile.failure().reason;
    const auto made = sweep_traced(*profile, path);
    ASSERT_TRUE(made) << made.failure().reason;
    EXPECT_NEAR(measured(made->shape).volume, 206.428, 0.02);
    const auto end = normal_at_end(*made);
    ASSERT_TRUE(end);
    EXPECT_NEAR(end->x, 0, 1e-6);
    EXPECT_NEAR(std::abs(end->y), 1, 1e-6); // at right angles to the path, which ends going along Y
}

// TC-1: the pieces of the path may come in any order and either way round.
TEST(sweep, joins_the_pieces_of_the_path_in_any_order) {
    const double r = 10, s = std::sin(std::numbers::pi / 4);
    const Path path{Bow{{60, 10, 0}, {50 + r * s, r - r * s, 0}, {50, 0, 0}}, Segment{{50, 0, 0}, {0, 0, 0}}};
    const auto made = sweep_traced({{Circle{{0, 0}, 1}}, {}, {{0, 0, 0}, {0, 0, 1}, {1, 0, 0}}}, path);
    ASSERT_TRUE(made) << made.failure().reason;
    EXPECT_NEAR(measured(made->shape).volume, 206.428, 0.02);
}

// TC-2
TEST(sweep, an_l_has_a_mitred_corner) {
    const Path l{Segment{{0, 0, 0}, {30, 0, 0}}, Segment{{30, 0, 0}, {30, 30, 0}}};
    const Profile bar{rectangle(-2, -1, 2, 1), {}, {{0, 0, 0}, {0, 1, 0}, {1, 0, 0}}};
    const auto made = sweep_traced(bar, l);
    ASSERT_TRUE(made) << made.failure().reason;
    const auto size = measured(made->shape);
    EXPECT_NEAR(size.volume, 480, 0.5);
    EXPECT_EQ(size.solids, 1);
    EXPECT_EQ(size.faces, 4 * 2 + 2); // each side in two pieces that meet at the mitre, and the two ends
}

// TC-2
TEST(sweep, keep_upright_keeps_the_direction_of_the_profile) {
    const Path climb{Segment{{0, 0, 0}, {20, 0, 0}}, Segment{{20, 0, 0}, {40, 0, 20}}};
    const Profile upright{rectangle(-2, -1, 2, 1), {}, {{0, 0, 0}, {0, 1, 0}, {1, 0, 0}}};
    const auto held = sweep_traced(upright, climb, {.upright = true, .surface = nullptr, .face = 0});
    ASSERT_TRUE(held) << held.failure().reason;
    const auto end = normal_at_end(*held);
    ASSERT_TRUE(end);
    EXPECT_NEAR(end->x, 1, 1e-6); // the end face is still vertical, as the profile was
    const auto turned = sweep_traced(upright, climb);
    ASSERT_TRUE(turned);
    const auto other = normal_at_end(*turned);
    ASSERT_TRUE(other);
    EXPECT_NEAR(other->x, std::sqrt(0.5), 1e-6); // turned with the path
}

// TC-3
TEST(sweep, a_path_that_follows_the_face_round_a_corner) {
    const Shape body = toaster();
    const auto front = face_facing(body, {0, -1, 0});
    ASSERT_TRUE(front);
    const Path swoosh{Cubic{{40, 0, 30}, {60, 0, 45}, {80, 0, 25}, {100, 0, 40}}};
    const Sweep how{.upright = false, .surface = &body, .face = *front};
    const auto centres = followed(swoosh, how, 0.1);
    ASSERT_TRUE(centres) << centres.failure().reason;
    const std::size_t count = centres->size();
    ASSERT_GE(count, 50u);
    for (std::size_t i = 0; i < 50; ++i) {
        const Vec3 &centre = (*centres)[i * (count - 1) / 49];
        const auto off = distance_to(body, centre);
        ASSERT_TRUE(off);
        EXPECT_LE(*off, 0.02) << "at " << centre.x << ", " << centre.y << ", " << centre.z;
    }
    EXPECT_GT(centres->back().x, 89.99); // on the right side
    EXPECT_GT(centres->back().y, 8);

    const auto profile = round_profile(swoosh, 2, how);
    ASSERT_TRUE(profile) << profile.failure().reason;
    const auto tube = sweep_traced(*profile, swoosh, how);
    ASSERT_TRUE(tube) << tube.failure().reason;
    int starts = 0, ends = 0, sides = 0;
    for (const auto &froms : tube->faces)
        for (const From &from : froms) {
            starts += from.what == From::What::start;
            ends += from.what == From::What::end;
            sides += from.what == From::What::piece;
        }
    EXPECT_EQ(starts, 1);
    EXPECT_EQ(ends, 1);
    EXPECT_GE(sides, 1);
    const auto joined = combine(Boolean::join, body, tube->shape);
    ASSERT_TRUE(joined) << joined.failure().reason;
    EXPECT_EQ(measured(*joined).solids, 1);
    EXPECT_GT(measured(*joined).volume, measured(body).volume);
}

// TC-4
TEST(sweep, says_where_the_path_is_too_tight_or_leaves_the_face) {
    const Path tight{Segment{{0, 0, 0}, {20, 0, 0}}, Bow{{20, 0, 0}, {23, 3, 0}, {20, 6, 0}}};
    const auto profile = round_profile(tight, 10);
    ASSERT_TRUE(profile);
    const auto made = sweep_traced(*profile, tight);
    ASSERT_EQ(outcome(made), "path_too_tight");
    ASSERT_TRUE(made.failure().value);
    EXPECT_NEAR(*made.failure().value, 20, 0.5);

    const Shape body = toaster();
    const auto front = face_facing(body, {0, -1, 0});
    ASSERT_TRUE(front);
    const Path up{Segment{{40, 0, 30}, {40, 0, 90}}};
    const auto off = followed(up, {.upright = false, .surface = &body, .face = *front}, 0.5);
    ASSERT_EQ(outcome(off), "path_leaves_face");
    ASSERT_TRUE(off.failure().value);
    EXPECT_NEAR(*off.failure().value, 40, 0.5);
}

// C1: a closed path has no start and end.
TEST(sweep, a_closed_path_makes_a_ring_without_ends) {
    const Path loop{Bow{{10, 0, 0}, {0, 10, 0}, {-10, 0, 0}}, Bow{{-10, 0, 0}, {0, -10, 0}, {10, 0, 0}}};
    const auto made = sweep_traced({{Circle{{0, 0}, 1}}, {}, {{10, 0, 0}, {1, 0, 0}, {0, 1, 0}}}, loop);
    ASSERT_TRUE(made) << made.failure().reason;
    EXPECT_NEAR(measured(made->shape).volume, 2 * std::numbers::pi * std::numbers::pi * 10, 0.05);
    for (const auto &froms : made->faces)
        for (const From &from : froms)
            EXPECT_EQ(from.what, From::What::piece);
}
