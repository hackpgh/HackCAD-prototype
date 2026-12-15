// Trim and extend: R-SKT-013 TC-4 and TC-5 without the screen, and what becomes of the rules.
#include "core/sketch/edit.h"
#include "core/sketch/regions.h"
#include "sketch_drawing.h"
#include "sketch_tools.h"

#include <cmath>
#include <string>
#include <variant>

namespace {

using namespace fixtures;

sketch::Edit cut(const Sketch &s, sketch::Vec at) { return sketch::edit(s, {"trim", {}, {at}, {}, 0.5}); }
sketch::Edit longer(const Sketch &s, sketch::Vec at) { return sketch::edit(s, {"extend", {}, {at}, {}, 0.5}); }
void expect_line(const Entity &e, double x1, double y1, double x2, double y2) {
    const double is[] = {x1, y1, x2, y2};
    ASSERT_EQ(e.kind, Kind::line);
    for (int i = 0; i < 4; ++i)
        EXPECT_NEAR(e.numbers[static_cast<std::size_t>(i)], is[i], 1e-6) << e.id << " " << i;
}
Sketch three() {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 30, 0), line("line-2", 10, -20, 10, 20), line("line-3", 50, -20, 50, 20)};
    return s;
}

} // namespace

// R-SKT-013 TC-4, R-SKT-013.C5, R-SKT-013.C6
TEST(sketch_trim, up_to_the_crossing_and_on_to_the_next_curve) {
    const auto less = done(cut(three(), {20, 0.1}));
    expect_line(*less.sketch.find("line-1"), 0, 0, 10, 0);
    EXPECT_EQ(less.removed, 0u);
    ASSERT_EQ(less.cut.size(), 1u);
    EXPECT_NEAR(less.cut[0].front().x, 10, 1e-9);
    EXPECT_NEAR(less.cut[0].back().x, 30, 1e-9);
    EXPECT_EQ(count(less.sketch, "on"), 1) << "its new end stays on what cut it";
    const auto more = done(longer(three(), {29, 0}));
    expect_line(*more.sketch.find("line-1"), 0, 0, 50, 0);
    EXPECT_EQ(refused(longer(three(), {1, 0})).why, "Nothing lies ahead of this end");
    EXPECT_FALSE(refused(cut(three(), {20, 5})).why.empty()) << "nothing is there";
}

// R-SKT-013 TC-5, R-SKT-013.C7
TEST(sketch_trim, rules_that_can_not_hold_are_counted) {
    Sketch s = three();
    s.entities.push_back(line("line-4", 0, 60, 30, 60));
    s.entities.push_back(point("point-5", 15, 0));
    rule(s, "horizontal", {whole("line-1")});
    rule(s, "equal", {whole("line-1"), whole("line-4")});
    rule(s, "midpoint", {whole("point-5"), whole("line-1")});
    const auto made = done(cut(s, {20, 0}));
    EXPECT_EQ(made.removed, 2u);
    EXPECT_EQ(count(made.sketch, "horizontal"), 1);
    EXPECT_EQ(count(made.sketch, "equal") + count(made.sketch, "midpoint"), 0);
}

TEST(sketch_trim, the_middle_leaves_two_pieces_on_one_line) {
    auto s = three();
    s.entities[0].numbers = {0, 0, 80, 0};
    s.entities.push_back(line("line-4", 80, 0, 80, 30));
    rule(s, "coincident", {end("line-1"), start("line-4")});
    rule(s, "horizontal", {whole("line-1")});
    const auto made = done(cut(s, {30, 0}));
    EXPECT_EQ(made.removed, 0u);
    expect_line(*made.sketch.find("line-1"), 0, 0, 10, 0);
    expect_line(*made.sketch.find("line-5"), 50, 0, 80, 0);
    EXPECT_TRUE(sketch::joint(made.sketch, "line-5", "line-4")) << "what was joined to the end is joined to the new piece";
    EXPECT_EQ(count(made.sketch, "collinear"), 1);
}

TEST(sketch_trim, circles_become_arcs_and_whole_shapes_go) {
    Sketch s;
    s.entities = {circle("circle-1", 0, 0, 10), line("line-2", -20, 0, 20, 0), line("line-3", 100, 0, 120, 0), circle("circle-4", 200, 0, 5),
                  ellipse("ellipse-5", 300, 0, 305, 0, 4), line("line-6", 300, -20, 300, 20)};
    rule(s, "radius", {whole("circle-1")}, 10);
    rule(s, "concentric", {whole("circle-1"), whole("circle-4")});
    s.constraints.pop_back();
    const auto half = done(cut(s, {0, 10}));
    EXPECT_FALSE(half.sketch.find("circle-1"));
    const auto &arc = *half.sketch.find("arc-7");
    EXPECT_NEAR(arc.numbers[4] - arc.numbers[3], std::acos(-1.0), 1e-6);
    EXPECT_LT(std::sin((arc.numbers[3] + arc.numbers[4]) / 2), 0) << "the lower half is left";
    EXPECT_EQ(value_of(half.sketch, "radius"), 10);
    EXPECT_EQ(done(cut(half.sketch, {0, -10})).sketch.find("arc-7"), nullptr) << "then nothing crosses it between its ends";

    const auto gone = done(cut(s, {110, 0}));
    EXPECT_FALSE(gone.sketch.find("line-3"));
    EXPECT_FALSE(done(cut(s, {205, 0})).sketch.find("circle-4"));
    EXPECT_FALSE(refused(cut(s, {307, 0})).why.empty()) << "half an ellipse is nothing that a sketch knows";
    EXPECT_FALSE(refused(longer(s, {205, 0})).why.empty());
}

TEST(sketch_trim, arcs) {
    const double pi = std::acos(-1.0);
    Sketch s;
    s.entities = {arc("arc-1", 0, 0, 10, 0, pi / 2), line("line-2", -20, 0, -5, 0), line("line-3", 0, 0, 20, 20)};
    const auto on = done(longer(s, {1, 10}));
    EXPECT_NEAR(on.sketch.find("arc-1")->numbers[4], pi, 1e-6);
    const auto back = done(longer(s, {10, 1}));
    EXPECT_NEAR(back.sketch.find("arc-1")->numbers[4] - back.sketch.find("arc-1")->numbers[3], 1.5 * pi, 1e-6);
    const auto less = done(cut(s, {10, 1}));
    EXPECT_NEAR(less.sketch.find("arc-1")->numbers[3], pi / 4, 1e-6);
    const auto out = done(longer(less.sketch, {7.0, 7.3}));
    EXPECT_NEAR(std::remainder(out.sketch.find("arc-1")->numbers[3], 2 * pi), -pi, 1e-5) << "it goes the other way round to the line";
}

// What an offset says about the pieces that stay is kept.
TEST(sketch_trim, the_rest_of_an_offset_stays) {
    auto s = rectangle(0, 0, 40, 20);
    s = done(sketch::edit(s, {"offset", {"line-1"}, {}, 5, 0})).sketch;
    const auto made = done(cut(s, {-5, 10}));
    EXPECT_EQ(count(made.sketch, "offset"), 1);
    EXPECT_EQ(made.sketch.entities.size(), 7u);
}

TEST(sketch_trim, a_spline_goes_with_its_points) {
    auto s = drawn({}, plain("spline", {{0, 0}, {10, 8}, {20, 0}})).sketch;
    const auto made = done(cut(s, {10, 8}));
    EXPECT_TRUE(made.sketch.entities.empty());
    s.entities.push_back(line("line-9", 5, -20, 5, 20));
    EXPECT_FALSE(refused(cut(s, {10, 8})).why.empty());
}
