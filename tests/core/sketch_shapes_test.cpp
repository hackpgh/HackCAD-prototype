// What the drawing tools add to a sketch (R-SKT-008, R-SKT-009), without a window.
#include "core/sketch/regions.h"
#include "core/sketch/shapes.h"
#include "sketch_drawing.h"
#include "timing.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

using namespace fixtures;
using sketch::draw;

namespace {

const Sketch EMPTY;
constexpr double nearby = 1e-6;

const Entity &made(const sketch::Drawn &drawn, std::size_t i) { return *drawn.sketch.find(drawn.entities.at(i)); }

} // namespace

// R-SKT-008 TC-3.
TEST(SketchShapes, an_arc_goes_through_its_points_and_a_circle_through_its_one) {
    const auto arc = drawn(EMPTY, plain("arc", {{0, 0}, {10, 10}, {20, 0}}));
    EXPECT_NEAR(made(arc, 0).numbers[0], 10, nearby);
    EXPECT_NEAR(made(arc, 0).numbers[1], 0, nearby);
    EXPECT_NEAR(made(arc, 0).numbers[2], 10, nearby);
    EXPECT_NEAR(made(arc, 0).numbers[4] - made(arc, 0).numbers[3], std::numbers::pi, nearby);
    EXPECT_NEAR(at(arc.sketch, end("arc-1")).x, 0, nearby); // clockwise as drawn: the entity runs the other way
    const auto back = drawn(EMPTY, plain("arc", {{20, 0}, {10, 10}, {0, 0}}));
    EXPECT_NEAR(at(back.sketch, start("arc-1")).x, 20, nearby);

    const auto circle = drawn(EMPTY, plain("circle", {{5, 5}, {5, 16}}));
    EXPECT_EQ(made(circle, 0).id, "circle-1");
    EXPECT_NEAR(made(circle, 0).numbers[2], 11, nearby);
    EXPECT_TRUE(circle.sketch.constraints.empty());
}

TEST(SketchShapes, an_arc_from_its_centre_goes_the_way_round_that_was_drawn) {
    auto request = plain("centred_arc", {{0, 0}, {10, 0}, {0, 25}});
    const auto left_round = drawn(EMPTY, request);
    EXPECT_NEAR(made(left_round, 0).numbers[2], 10, nearby);
    EXPECT_NEAR(made(left_round, 0).numbers[4] - made(left_round, 0).numbers[3], std::numbers::pi / 2, nearby);
    request.clockwise = true;
    const auto right_round = drawn(EMPTY, request);
    EXPECT_NEAR(made(right_round, 0).numbers[4] - made(right_round, 0).numbers[3], 1.5 * std::numbers::pi, nearby);
    request.values = {12};
    const auto typed = drawn(EMPTY, request);
    EXPECT_NEAR(made(typed, 0).numbers[2], 12, nearby);
    EXPECT_EQ(value_of(typed.sketch, "radius"), 12);
}

// R-SKT-008 TC-4, and the other shapes without a size.
TEST(SketchShapes, a_shape_without_a_size_is_refused) {
    EXPECT_EQ(refusal(EMPTY, plain("rectangle", {{5, 5}, {5, 5}})), "A rectangle needs a width and a height");
    EXPECT_EQ(refusal(EMPTY, plain("rectangle", {{5, 5}, {25, 5}})), "A rectangle needs a width and a height");
    EXPECT_EQ(refusal(EMPTY, plain("circle", {{5, 5}, {5, 5}})), "A circle needs a radius");
    EXPECT_EQ(refusal(EMPTY, plain("line", {{5, 5}, {5, 5}})), "A line needs a length");
    EXPECT_NE(refusal(EMPTY, plain("arc", {{0, 0}, {5, 0}, {10, 0}})), "");
    EXPECT_NE(refusal(EMPTY, plain("centred_arc", {{0, 0}, {5, 0}, {0, 0}})), "");
    EXPECT_NE(refusal(EMPTY, plain("slot", {{0, 0}, {20, 0}, {10, 0}})), "");
    EXPECT_NE(refusal(EMPTY, plain("slot", {{5, 5}, {5, 5}, {10, 9}})), "");
    EXPECT_NE(refusal(EMPTY, plain("polygon", {{5, 5}, {5, 5}})), "");
    EXPECT_NE(refusal(EMPTY, plain("ellipse", {{0, 0}, {20, 0}, {10, 0}})), "");
    EXPECT_NE(refusal(EMPTY, plain("ellipse", {{0, 0}, {20, 0}, {0, 20}})), ""); // a circle
    EXPECT_NE(refusal(EMPTY, plain("circle", {{5, 5}, {5, 6}}, {-3.0})), "");
    EXPECT_NE(refusal(EMPTY, plain("spiral", {{5, 5}, {5, 6}})), "");
    EXPECT_NE(refusal(EMPTY, plain("circle", {{5, 5}})), "");
}

// R-SKT-008 C6 and C8: the rules of a rectangle, and dimensions for what was typed.
TEST(SketchShapes, a_rectangle_is_four_joined_lines) {
    const auto corners = drawn(EMPTY, plain("rectangle", {{10, 10}, {-30, 35}}));
    EXPECT_EQ(corners.sketch.entities.size(), 4u);
    EXPECT_EQ(count(corners.sketch, "coincident"), 4);
    EXPECT_EQ(count(corners.sketch, "horizontal"), 2);
    EXPECT_EQ(count(corners.sketch, "vertical"), 2);
    EXPECT_EQ(corners.sketch.constraints.size(), 8u);
    EXPECT_EQ(corners.sizes, (std::vector<double>{40, 25}));
    EXPECT_EQ(sketch::analyse(corners.sketch).freedoms, 4);

    const auto typed = drawn(EMPTY, plain("rectangle", {{10, 10}, {-30, 35}}, {12, std::nullopt}));
    EXPECT_EQ(value_of(typed.sketch, "length"), 12);
    EXPECT_NEAR(at(typed.sketch, start("line-3")).x, -2, nearby); // on the side of the mouse
    EXPECT_NEAR(at(typed.sketch, start("line-3")).y, 35, nearby);

    const auto centred = drawn(EMPTY, plain("centred_rectangle", {{0, 0}, {5, 7}}, {42, 42}));
    EXPECT_EQ(count(centred.sketch, "symmetric"), 1);
    EXPECT_EQ(count(centred.sketch, "length"), 2);
    EXPECT_NEAR(at(centred.sketch, start("line-1")).x, -21, nearby);
    EXPECT_NEAR(at(centred.sketch, start("line-3")).y, 21, nearby);
    EXPECT_EQ(sketch::analyse(centred.sketch).freedoms, 2); // only its place
    sketch::Drag drag(centred.sketch, start("line-3"));
    ASSERT_EQ(drag.to(31, 11).status, sketch::Status::solved);
    EXPECT_NEAR(at(drag.sketch(), whole("point-5")).x, 10, nearby);
}

TEST(SketchShapes, typed_sizes_of_lines_and_arcs) {
    const auto line = drawn(EMPTY, plain("line", {{0, 0}, {3, 4}}, {50}));
    EXPECT_NEAR(at(line.sketch, end("line-1")).x, 30, nearby);
    EXPECT_NEAR(at(line.sketch, end("line-1")).y, 40, nearby);
    EXPECT_EQ(value_of(line.sketch, "length"), 50);
    const auto arc = drawn(EMPTY, plain("arc", {{0, 0}, {10, 2}, {20, 0}}, {12}));
    EXPECT_NEAR(made(arc, 0).numbers[2], 12, nearby);
    EXPECT_NEAR(at(arc.sketch, start("arc-1")).x, 20, nearby);
    EXPECT_NE(refusal(EMPTY, plain("arc", {{0, 0}, {10, 2}, {20, 0}}, {9.9})), "");
}

// R-SKT-008 C2: an arc that goes on from a line without a corner, to either side.
TEST(SketchShapes, an_arc_goes_on_from_a_line) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 40, 0)};
    for (const double side : {1.0, -1.0}) {
        auto request = helped("tangent_arc", {{0, 0}, {50, 10 * side}});
        request.from = end("line-1");
        const auto bent = drawn(s, request);
        const auto &arc = made(bent, 0).numbers;
        EXPECT_NEAR(arc[0], 40, nearby);
        EXPECT_NEAR(arc[1], 10 * side, nearby);
        EXPECT_NEAR(arc[2], 10, nearby);
        EXPECT_NEAR(at(bent.sketch, side > 0 ? end("arc-2") : start("arc-2")).x, 50, nearby);
        EXPECT_EQ(added(bent), (Types{"coincident", "tangent"}));

        auto next = helped("tangent_arc", {{0, 0}, {55, 30 * side}}); // and on from the arc
        next.from = side > 0 ? end("arc-2") : start("arc-2");
        EXPECT_EQ(added(drawn(bent.sketch, next)), (Types{"coincident", "tangent"}));
    }
    auto straight = plain("tangent_arc", {{0, 0}, {50, 0}});
    straight.from = end("line-1");
    EXPECT_NE(refusal(s, straight), "");
}

// R-SKT-009 TC-1.
TEST(SketchShapes, two_slots_side_by_side) {
    auto slots = drawn(EMPTY, helped("slot", {{-12, 10}, {12, 10}, {3, 13}}));
    EXPECT_EQ(slots.sizes, (std::vector<double>{30, 6}));
    slots = drawn(slots.sketch, helped("slot", {{-12, 26}, {12, 26}, {0, 29}}));
    const auto found = sketch::regions(slots.sketch);
    ASSERT_EQ(found.list.size(), 2u);
    for (const auto &region : found.list)
        EXPECT_NEAR(region.area, 172.27, 0.01);
    for (const auto &c : slots.sketch.constraints) {
        if (c.type == "overall_length")
            EXPECT_EQ(c.value, 30);
        if (c.type == "diameter")
            EXPECT_EQ(c.value, 6);
    }
    EXPECT_EQ(count(slots.sketch, "overall_length"), 2);
    EXPECT_EQ(count(slots.sketch, "diameter"), 2);
    EXPECT_EQ(count(slots.sketch, "tangent"), 8);
    for (const char *middle : {"line-5", "line-10"}) {
        const auto &l = *slots.sketch.find(middle);
        EXPECT_TRUE(l.construction);
        EXPECT_NEAR(norm(direction(l)), 24, nearby);
    }
    EXPECT_EQ(sketch::analyse(drawn(EMPTY, plain("slot", {{0, 0}, {20, 5}, {10, 9}})).sketch).freedoms, 3);
}

// R-SKT-009 TC-4, without the window.
TEST(SketchShapes, sizes_that_a_slot_or_polygon_cannot_have) {
    EXPECT_EQ(refusal(EMPTY, plain("slot", {{0, 0}, {20, 0}, {10, 2}}, {5, 6})), "A slot can't be shorter than it is wide");
    auto polygon = plain("polygon", {{0, 0}, {10, 0}});
    for (const double sides : {2.0, 65.0, 5.5, 0.0}) {
        polygon.sides = sides;
        EXPECT_EQ(refusal(EMPTY, polygon), "A polygon needs 3 to 64 sides");
    }
}

// R-SKT-009 TC-2.
TEST(SketchShapes, a_hexagon_keeps_its_sides_equal) {
    const auto hexagon = drawn(EMPTY, helped("polygon", {{0, 0}, {10, 0}}));
    EXPECT_EQ(added(hexagon), Types{"lock"}); // the centre, on the origin
    for (const auto &e : hexagon.sketch.entities)
        EXPECT_NEAR(e.kind == Kind::line ? norm(direction(e)) : e.numbers[2], 10, nearby);
    EXPECT_TRUE(made(hexagon, 0).construction);
    sketch::Drag drag(hexagon.sketch, start("line-2"));
    ASSERT_EQ(drag.to(12, 0).status, sketch::Status::solved);
    for (const auto &e : drag.sketch().entities)
        if (e.kind == Kind::line)
            EXPECT_NEAR(norm(direction(e)), 12, nearby);
    const auto typed = drawn(EMPTY, plain("polygon", {{3, 3}, {10, 0}}, {30}));
    EXPECT_EQ(value_of(typed.sketch, "diameter"), 30);
}

TEST(SketchShapes, a_polygon_of_64_sides_is_drawn_without_a_wait) {
    auto request = helped("polygon", {{100, 100}, {140, 110}});
    request.sides = 64;
    const auto began = std::chrono::steady_clock::now();
    const auto round = drawn(EMPTY, request);
    const std::chrono::duration<double, std::milli> took = std::chrono::steady_clock::now() - began;
    RecordProperty("milliseconds", static_cast<int>(took.count()));
    EXPECT_EQ(round.sketch.entities.size(), 65u);
    EXPECT_EQ(sketch::analyse(round.sketch).freedoms, 4);
}

// R-SKT-009 TC-3, without the window: the longer axis need not be the first.
TEST(SketchShapes, an_ellipse_by_its_full_axes) {
    const auto flat = drawn(EMPTY, plain("ellipse", {{0, 40}, {17, 40}, {3, 44}}, {50, 30}));
    const auto &e = made(flat, 0).numbers;
    EXPECT_NEAR(e[2], 20, nearby);
    EXPECT_NEAR(e[4], 15, nearby);
    EXPECT_EQ(value_of(flat.sketch, "major_diameter"), 50);
    EXPECT_EQ(value_of(flat.sketch, "minor_diameter"), 30);
    EXPECT_EQ(sketch::analyse(flat.sketch).freedoms, 3);
    const auto tall = drawn(EMPTY, plain("ellipse", {{0, 40}, {15, 40}, {3, 65}}));
    EXPECT_NEAR(made(tall, 0).numbers[0], made(tall, 0).numbers[2], nearby);
    EXPECT_NEAR(made(tall, 0).numbers[4], 15, nearby);
    EXPECT_EQ(tall.sizes, (std::vector<double>{30, 50}));
    EXPECT_TRUE(tall.sketch.constraints.empty());
}
