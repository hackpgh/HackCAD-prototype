// The section through the middle of a body that the Shell tool shows (R-FEAT-013 C4), without a window or a graphics device.
#include "section.h"
#include "solids.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace {

using render::Body;
using render::Vec2;
using render::Vec3;

std::shared_ptr<const Body> body(const kernel::Shape &shape) { return std::make_shared<Body>(solids::mesh(shape).view()); }

} // namespace

// A block 40 x 20 x 10 cut through its middle from the front: a closed rectangle 40 wide and 10 high, at y = 10, measured from its middle.
TEST(section, of_a_block_is_its_outline_through_the_middle) {
    const auto block = body(solids::block(0, 0, 0, 40, 20, 10));
    const auto plane = render::middle_front(block->bounds);
    EXPECT_NEAR(plane.origin.y, 10, 1e-9); // the pieces are measured from the middle of the body, (20, 10, 5)
    const auto section = render::section(*block, plane);
    ASSERT_FALSE(section.pieces.empty());
    const auto crossings = render::crossings(section, 2);
    ASSERT_EQ(crossings.size(), 2u);
    EXPECT_NEAR(crossings[0], -20, 1e-6);
    EXPECT_NEAR(crossings[1], 20, 1e-6);
    EXPECT_NEAR(section.low.x, -20, 1e-6);
    EXPECT_NEAR(section.high.y, 5, 1e-6);
}

// A block with a pocket shows the wall on each side: four crossings, 2 mm apart at the left.
TEST(section, shows_each_wall_of_a_hollow) {
    const auto hollow = body(solids::cut(solids::block(0, 0, 0, 40, 20, 10), solids::block(2, 2, 2, 36, 16, 10)));
    const auto crossings = render::crossings(render::section(*hollow, render::middle_front(hollow->bounds)), 2);
    ASSERT_EQ(crossings.size(), 4u);
    EXPECT_NEAR(crossings[1] - crossings[0], 2, 1e-6);
    EXPECT_NEAR(crossings[3] - crossings[2], 2, 1e-6);
}

// A plane that misses the body gives nothing.
TEST(section, of_a_plane_beside_the_body_is_empty) {
    const auto block = body(solids::block(0, 0, 0, 40, 20, 10));
    auto plane = render::middle_front(block->bounds);
    plane.origin.y = 50;
    EXPECT_TRUE(render::section(*block, plane).pieces.empty());
}

// Where two pieces meet on the line, the crossing counts once.
TEST(section, counts_a_crossing_where_two_pieces_meet_once) {
    render::Section cut;
    cut.pieces = {{Vec2{1, 0}, Vec2{1, 2}}, {Vec2{1, 2}, Vec2{1, 4}}, {Vec2{5, 0}, Vec2{5, 4}}};
    const auto crossings = render::crossings(cut, 2);
    ASSERT_EQ(crossings.size(), 2u);
    EXPECT_NEAR(crossings[0], 1, 1e-9);
    EXPECT_NEAR(crossings[1], 5, 1e-9);
}

// The faces left out are not cut: without its top, a block's section has no piece along the top (the face that a shell opens).
TEST(section, leaves_out_the_faces_it_is_told_to) {
    const auto block = body(solids::block(0, 0, 0, 40, 20, 10));
    std::uint32_t top = 0;
    for (std::uint32_t face = 1; face < block->faces.size(); ++face) {
        const auto range = block->faces[face];
        bool all = range.count > 0;
        for (std::uint32_t i = range.first; i < range.first + range.count; ++i)
            all = all && std::abs(block->vertices[block->triangles[i]].position[2] - 10) < 1e-9;
        if (all)
            top = face;
    }
    ASSERT_NE(top, 0u);
    const auto plane = render::middle_front(block->bounds);
    const auto along_top = [](const render::Section &cut) {
        return std::count_if(cut.pieces.begin(), cut.pieces.end(), [](const auto &piece) {
            return std::abs(piece.first.y - 5) < 1e-6 && std::abs(piece.second.y - 5) < 1e-6;
        });
    };
    EXPECT_GT(along_top(render::section(*block, plane)), 0);
    EXPECT_EQ(along_top(render::section(*block, plane, {top})), 0);
}

// Two sections in one plane join: the pieces of both, in a box around both.
TEST(section, joins_two_sections_of_one_plane) {
    render::Section one, two;
    one.pieces = {{Vec2{0, 0}, Vec2{0, 4}}};
    one.low = {0, 0};
    one.high = {0, 4};
    two.pieces = {{Vec2{2, -1}, Vec2{2, 3}}};
    two.low = {2, -1};
    two.high = {2, 3};
    render::join(one, two);
    EXPECT_EQ(one.pieces.size(), 2u);
    EXPECT_NEAR(one.low.y, -1, 1e-9);
    EXPECT_NEAR(one.high.x, 2, 1e-9);
    render::Section none;
    render::join(none, two); // an empty one takes the box of the other
    EXPECT_NEAR(none.low.x, 2, 1e-9);
}
