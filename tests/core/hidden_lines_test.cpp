// Hidden lines of the kernel adapter (R-DRW-002 C1): which edges a view sees and which lie behind faces, with circles as circles.
#include "core/kernel/hidden_lines.h"
#include "core/kernel/history.h"
#include "core/kernel/kernel.h"
#include "core/kernel/project.h"

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace {

using Form = kernel::Shadow::Form;

// A 40 x 30 x 20 block with a hole of 10 across and 12 deep in the middle of its top, flat at the bottom.
kernel::Shape block_with_hole() {
    const auto block = kernel::box(40, 30, 20);
    kernel::Profile circle;
    circle.outer = {kernel::Circle{.centre = {20, 15}, .radius = 5}};
    circle.plane = kernel::Plane{.origin = {0, 0, 8}, .x_axis = {1, 0, 0}, .normal = {0, 0, 1}};
    const auto bore = kernel::extrude(circle, {0, 0, 1}, 13);
    return *kernel::combine(kernel::Boolean::cut, *block, *bore);
}

std::size_t count(const kernel::SeenShapes &seen, Form form, bool hidden) {
    std::size_t n = 0;
    for (const auto &edge : seen.edges)
        n += edge.shape.form == form && edge.hidden == hidden;
    return n;
}

std::string listed(const kernel::SeenShapes &seen) {
    std::string text;
    for (const auto &edge : seen.edges) {
        text += edge.hidden ? "hidden " : "visible ";
        text += std::to_string(static_cast<int>(edge.shape.form));
        for (const auto number : edge.shape.numbers)
            text += " " + std::to_string(std::round(number * 1000) / 1000);
        text += "\n";
    }
    return text;
}

TEST(hidden_lines, a_block_with_a_blind_hole_from_above_and_the_front) {
    const auto shape = block_with_hole();
    const auto top = kernel::hidden_lines({shape}, {.direction = {0, 0, -1}, .right = {1, 0, 0}}, false);
    ASSERT_TRUE(top);
    EXPECT_EQ(count(*top, Form::circle, false), 1u) << listed(*top);
    EXPECT_GE(count(*top, Form::line, false), 4u) << listed(*top);
    ASSERT_EQ(top->axes.size(), 1u);
    EXPECT_TRUE(top->axes.front().end_on);
    EXPECT_NEAR(top->axes.front().centre.x, 20, 1e-6);
    EXPECT_NEAR(top->axes.front().centre.y, 15, 1e-6);

    const auto front = kernel::hidden_lines({shape}, {.direction = {0, 1, 0}, .right = {1, 0, 0}}, false);
    ASSERT_TRUE(front);
    EXPECT_GE(count(*front, Form::line, true), 3u) << listed(*front);
    ASSERT_EQ(front->axes.size(), 1u);
    EXPECT_FALSE(front->axes.front().end_on);
    EXPECT_NEAR(front->axes.front().from.x, 20, 1e-6);
}

// The head of a button head screw is a cone joined to its shank. It closes on itself in a line from its rim to its top, which is no edge
// of the part, so no view shows it as one.
TEST(hidden_lines, a_cone_joined_to_a_shank_has_no_edge_where_it_closes) {
    const kernel::Plane ground{{0, 0, 0}, {1, 0, 0}, {0, 0, 1}};
    const auto head = kernel::extrude_traced(kernel::Profile{{kernel::Circle{{0, 0}, 10}}, {}, ground}, {0, 0, 1}, 5, 30);
    const auto shank = kernel::extrude(kernel::Profile{{kernel::Circle{{0, 0}, 5}}, {}, ground}, {0, 0, -1}, 20);
    ASSERT_TRUE(head);
    ASSERT_TRUE(shank);
    const auto screw = kernel::combine(kernel::Boolean::join, head->shape, *shank);
    ASSERT_TRUE(screw);
    const auto top = kernel::hidden_lines({*screw}, {.direction = {0, 0, -1}, .right = {1, 0, 0}}, false);
    ASSERT_TRUE(top);
    EXPECT_EQ(count(*top, Form::line, false), 0u) << listed(*top);
    EXPECT_GE(top->edges.size(), 2u) << listed(*top);
}

TEST(hidden_lines, refuses_a_right_that_is_not_across_the_look) {
    const auto shape = *kernel::box(10, 10, 10);
    EXPECT_FALSE(kernel::hidden_lines({shape}, {.direction = {0, 0, -1}, .right = {0, 0, 1}}, false));
}

} // namespace
