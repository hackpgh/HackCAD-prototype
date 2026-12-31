// Facing (R-CAM-015): the bit comes from beside the blank, goes over all of it and stays off the walls, for blanks, walls and bits by chance.
#include "core/cam/path.h"
#include "core/cam/pen.h"
#include "core/cam/space.h"
#include "milled.h"
#include "random_shapes.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

namespace {

using namespace core::cam;
using core::cutting::Point;
using milled::Blank;
using random_shapes::island;
using random_shapes::rectangle;

const auto never = [] { return false; };

struct Face {
    double wide = 200, high = 120, radius = 6.35;

    /** So wide that the first way lies all beside the blank. */
    double beyond() const { return 2 * radius + 1; }
    std::vector<Ring> room() const { return {rectangle({-beyond(), -beyond()}, {wide + beyond(), high + beyond()})}; }
    bool air(Point p) const { return p.x <= -radius || p.y <= -radius || p.x >= wide + radius || p.y >= high + radius; }
    Path path(const std::vector<Ring> &rings, double top, double per_pass, double stepover) const {
        return clear(Space(rings), {.radius = radius}, {.top = top, .floor = 0, .per_pass = per_pass}, stepover, never, [this](Point p) { return air(p); });
    }
    Blank blank(double top) const { return Blank({0, 0}, {wide, high}, top); }
};

/** The first place where the bit takes something off. */
Point first_contact(const Face &face, const Path &path, double top) {
    auto blank = face.blank(top);
    Point result{-1e3, -1e3};
    bool found = false;
    milled::walk(path, 0.2, [&](const Move &, Point p, double z) {
        if (!found && blank.cut(p, milled::End::flat(face.radius), z) > 0) {
            result = p;
            found = true;
        }
    });
    return result;
}

} // namespace

// tests: R-CAM-015/TC-1
TEST(facing_path, takes_the_top_off_in_two_passes_from_outside) {
    const Face face;
    const auto path = face.path(face.room(), 2, 1, 0.9 * 12.7);
    ASSERT_EQ(path.problem, "");
    EXPECT_EQ(path.layers, 2);
    auto blank = face.blank(2);
    const auto seen = milled::mill(blank, path, face.radius);
    EXPECT_NEAR(seen.deepest, 1, 1e-6);
    EXPECT_EQ(seen.rapid, 0);
    EXPECT_LT(seen.plunged, 1e-9);
    EXPECT_EQ(std::ranges::max(blank.heights), 0) << "all of the face is cut";
    EXPECT_EQ(std::ranges::min(blank.heights), 0);
    const auto first = first_contact(face, path, 2);
    EXPECT_TRUE(first.x < 0 || first.y < 0 || first.x > face.wide || first.y > face.high);
}

/** Blanks with a wall or a post on them, bits and depths by chance. */
class RandomFaces : public testing::TestWithParam<unsigned> {};

TEST_P(RandomFaces, are_cleared_from_outside_without_touching_the_walls) {
    random_shapes::Source chance(GetParam());
    const Face face{.wide = chance.from(30, 120), .high = chance.from(30, 90), .radius = chance.from(1.5, 12.7)};
    const double top = chance.from(0.2, 5), per_pass = chance.from(0.3, 2), stepover = 2 * face.radius * chance.from(0.1, 0.9);
    auto rings = face.room();
    const int kind = chance.below(3);
    if (kind == 1) // a wall along the lower edge, from one side to the other
        rings = {random_shapes::polygon({{-face.beyond(), 6}, {face.wide + face.beyond(), 6}, {face.wide + face.beyond(), face.high + face.beyond()}, {-face.beyond(), face.high + face.beyond()}})};
    if (kind == 2) // a post in the middle
        rings.push_back(island(rectangle({face.wide * 0.4, face.high * 0.4}, {face.wide * 0.6, face.high * 0.6})));
    const Space room(rings);
    const auto path = face.path(rings, top, per_pass, stepover);
    ASSERT_EQ(path.problem, "");
    EXPECT_TRUE(path.no_way_down.empty());
    auto blank = face.blank(top);
    const auto seen = milled::mill(blank, path, face.radius);
    EXPECT_EQ(seen.rapid, 0);
    EXPECT_LT(seen.plunged, 1e-9);
    EXPECT_LE(seen.deepest, per_pass + 1e-6);
    EXPECT_GE(milled::nearest_to(room, path, top), face.radius - 0.01);
    for (int y = 0; y < blank.high; ++y)
        for (int x = 0; x < blank.wide; ++x) {
            const auto p = blank.middle(x, y);
            const bool inside = room.holds(p);
            if (!inside && room.nearest(p).distance > 0.01)
                ASSERT_EQ(blank.height(x, y), top) << p.x << ", " << p.y;
            else if (inside && (kind == 0 || room.nearest(p).distance > 0.1))
                ASSERT_NEAR(blank.height(x, y), 0, 1e-9) << p.x << ", " << p.y;
        }
}

INSTANTIATE_TEST_SUITE_P(facing_path, RandomFaces, testing::Range(1u, 41u));
