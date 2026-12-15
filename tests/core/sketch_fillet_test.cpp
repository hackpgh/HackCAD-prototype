// Fillets in a sketch: R-SKT-012 TC-4 and C7, and what a fillet does to the rules of the corner.
#include "core/sketch/edit.h"
#include "core/sketch/regions.h"
#include "sketch_drawing.h"
#include "sketch_tools.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <variant>

namespace {

using namespace fixtures;

sketch::Edit round_off(const Sketch &s, sketch::Vec corner, double radius) {
    return sketch::edit(s, {"fillet", {}, {corner}, radius, 0.5});
}
const Entity &only(const Sketch &s, Kind kind) {
    return *std::find_if(s.entities.begin(), s.entities.end(), [&](const Entity &e) { return e.kind == kind; });
}

} // namespace

// R-SKT-012 TC-4, R-SKT-012.C5, R-SKT-012.C6
TEST(sketch_fillet, keeps_the_corner_for_what_refers_to_it) {
    auto s = rectangle(0, 0, 100, 60);
    rule(s, "distance", {start("line-1"), end("line-1")}, 100);
    const auto made = done(round_off(s, {100, 0}, 8));
    EXPECT_EQ(made.removed, 0u);
    const auto &now = made.sketch;
    const auto arc = only(now, Kind::arc);
    EXPECT_NEAR(arc.numbers[2], 8, 1e-6);
    EXPECT_NEAR(distance_to_line({arc.numbers[0], arc.numbers[1]}, *now.find("line-1")), 8, 1e-6);
    EXPECT_NEAR(distance_to_line({arc.numbers[0], arc.numbers[1]}, *now.find("line-2")), 8, 1e-6);
    EXPECT_EQ(value_of(now, "radius"), 8);
    const auto corner = only(now, Kind::point);
    EXPECT_TRUE(corner.construction);
    EXPECT_NEAR(corner.numbers[0], 100, 1e-6);
    EXPECT_NEAR(corner.numbers[1], 0, 1e-6);
    const auto width = std::find_if(now.constraints.begin(), now.constraints.end(), [](const auto &c) { return c.type == "distance"; });
    ASSERT_NE(width, now.constraints.end());
    EXPECT_EQ(width->refs[1], whole(corner.id));
    EXPECT_NEAR(norm(at(now, width->refs[0]) - at(now, width->refs[1])), 100, 1e-6);
    const auto regions = sketch::regions(now).list;
    ASSERT_EQ(regions.size(), 1u);
    EXPECT_NEAR(regions[0].area, 6000 - 64 * (1 - std::numbers::pi / 4), 1e-6);
    // The width still counts to the corner when it changes.
    auto wider = now;
    for (auto &c : wider.constraints)
        if (c.type == "distance")
            c.value = 120;
    const auto solved = sketch::solve(wider);
    ASSERT_EQ(solved.status, sketch::Status::solved) << solved.reason;
    EXPECT_NEAR(only(solved.sketch, Kind::arc).numbers[2], 8, 1e-6);
    EXPECT_NEAR(std::abs(direction(*solved.sketch.find("line-3")).x), 120, 1e-6);
}

// R-SKT-012.C6: the length of a side stays what was typed.
TEST(sketch_fillet, a_length_goes_to_the_corner) {
    auto s = rectangle(0, 0, 100, 60);
    rule(s, "length", {whole("line-1")}, 100);
    rule(s, "vertical_distance", {whole("line-2")}, 60);
    auto now = done(round_off(s, {100, 0}, 8)).sketch;
    now = done(round_off(now, {0, 0}, 10)).sketch;
    EXPECT_EQ(count(now, "length"), 0);
    EXPECT_EQ(value_of(now, "distance"), 100);
    EXPECT_EQ(value_of(now, "vertical_distance"), 60);
    EXPECT_NEAR(norm(direction(*now.find("line-1"))), 82, 1e-6);
    EXPECT_EQ(sketch::analyse(now).state, sketch::State::free) << "its place is still free";
}

// R-SKT-012.C7, the rule behind TC-5
TEST(sketch_fillet, names_the_largest_that_fits) {
    const auto s = rectangle(0, 0, 40, 20);
    const auto no = refused(round_off(s, {40, 20}, 25));
    EXPECT_EQ(no.why, "Largest that fits: 20");
    ASSERT_TRUE(no.largest);
    EXPECT_NEAR(*no.largest, 20, 1e-9);
    const auto made = done(round_off(s, {40, 20}, 20)).sketch; // uses one side up
    const auto regions = sketch::regions(made).list;
    ASSERT_EQ(regions.size(), 1u);
    EXPECT_NEAR(regions[0].area, 800 - 400 * (1 - std::numbers::pi / 4), 1e-6);
}

// Two arcs, and a line with an arc, make corners too.
TEST(sketch_fillet, between_a_line_and_an_arc) {
    Sketch s;
    const double pi = std::numbers::pi;
    s.entities = {arc("arc-1", 0, 0, 20, 0, pi), line("line-2", -20, 0, 20, 0)};
    rule(s, "coincident", {end("arc-1"), start("line-2")});
    rule(s, "coincident", {start("arc-1"), end("line-2")});
    const auto made = done(round_off(s, {20, 0}, 3)).sketch;
    const auto fillet = made.entities.back();
    ASSERT_EQ(fillet.kind, Kind::arc);
    EXPECT_NEAR(fillet.numbers[2], 3, 1e-6);
    EXPECT_NEAR(fillet.numbers[1] - at(made, start("line-2")).y, 3, 1e-6);
    EXPECT_EQ(sketch::regions(made).list.size(), 1u);
}

TEST(sketch_fillet, says_why_not) {
    auto s = rectangle(0, 0, 40, 20);
    EXPECT_EQ(refused(round_off(s, {20, 10}, 2)).why, "Point at a corner of two lines or arcs");
    EXPECT_EQ(refused(round_off(s, {40, 20}, 0)).why, "A size has to be more than 0");
    s.entities.push_back(line("line-5", 40, 20, 60, 50));
    EXPECT_EQ(refused(round_off(s, {40, 20}, 2)).why, "More than two lines meet here; a fillet needs a corner of two");
    EXPECT_EQ(refused(round_off(s, {60, 50}, 2)).why, "Only one line ends here; a fillet needs a corner of two");
    Sketch straight;
    straight.entities = {line("line-1", 0, 0, 10, 0), line("line-2", 10, 0, 30, 0)};
    EXPECT_EQ(refused(round_off(straight, {10, 0}, 2)).why, "There is no corner here: one goes on straight into the other");
}
