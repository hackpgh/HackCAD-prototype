// Parallel copies of a chain: R-SKT-013 TC-1 to TC-3.
#include "core/sketch/edit.h"
#include "core/sketch/regions.h"
#include "sketch_drawing.h"
#include "sketch_tools.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

namespace {

using namespace fixtures;

// The box around some entities, and the radii of the arcs among them, the smallest first.
struct Size {
    double wide = 0, high = 0;
    std::vector<double> radii;
};
Size size_of(const Sketch &s, const std::vector<std::string> &ids) {
    double x0 = INFINITY, y0 = INFINITY, x1 = -INFINITY, y1 = -INFINITY;
    Size out;
    for (const auto &id : ids) {
        const auto &e = *s.find(id);
        const auto curve = sketch::curve_of(e);
        for (const auto p : {curve.at(curve.from), curve.at(curve.to)}) {
            x0 = std::min(x0, p.x), x1 = std::max(x1, p.x);
            y0 = std::min(y0, p.y), y1 = std::max(y1, p.y);
        }
        if (e.kind != Kind::line)
            out.radii.push_back(e.numbers[2]);
    }
    std::sort(out.radii.begin(), out.radii.end());
    out.wide = x1 - x0;
    out.high = y1 - y0;
    return out;
}
void expect_size(const Size &is, double wide, double high, const std::vector<double> &radii) {
    EXPECT_NEAR(is.wide, wide, 1e-5);
    EXPECT_NEAR(is.high, high, 1e-5);
    ASSERT_EQ(is.radii.size(), radii.size());
    for (std::size_t i = 0; i < radii.size(); ++i)
        EXPECT_NEAR(is.radii[i], radii[i], 1e-5);
}
sketch::Edit beside(const Sketch &s, std::vector<std::string> ids, double size, std::vector<sketch::Vec> points = {}) {
    return sketch::edit(s, {"offset", std::move(ids), std::move(points), size, 0.5});
}
Sketch solved(const Sketch &s) {
    const auto result = sketch::solve(s);
    EXPECT_EQ(result.status, sketch::Status::solved) << result.reason;
    return result.sketch;
}
Constraint &of_type(Sketch &s, const std::string &type) {
    return *std::find_if(s.constraints.begin(), s.constraints.end(), [&](const Constraint &c) { return c.type == type; });
}

} // namespace

// R-SKT-013 TC-1, R-SKT-013.C1, R-SKT-013.C2
TEST(sketch_offset, a_pocket_six_millimetres_inside) {
    auto s = rectangle(0, 0, 200, 190);
    hold(s, start("line-1"));
    rule(s, "horizontal_distance", {start("line-1"), end("line-1")}, 200);
    rule(s, "vertical_distance", {start("line-2"), end("line-2")}, 190);
    for (const auto &[corner, radius] : std::vector<std::pair<sketch::Vec, double>>{{{0, 190}, 30}, {{200, 190}, 30}, {{0, 0}, 10}, {{200, 0}, 10}})
        s = done(sketch::edit(s, {"fillet", {}, {corner}, radius, 0.5})).sketch;
    EXPECT_EQ(sketch::analyse(s).state, sketch::State::defined);
    auto made = done(beside(s, {"line-1"}, -6));
    EXPECT_EQ(made.entities.size(), 8u);
    EXPECT_EQ(made.removed, 0u);
    expect_size(size_of(made.sketch, made.entities), 188, 178, {4, 4, 24, 24});
    EXPECT_EQ(value_of(made.sketch, "offset"), -6);
    EXPECT_EQ(sketch::analyse(made.sketch).state, sketch::State::defined) << "the copy has nothing free of its own";
    EXPECT_EQ(sketch::regions(made.sketch).list.size(), 2u);

    of_type(made.sketch, "horizontal_distance").value = 220;
    expect_size(size_of(solved(made.sketch), made.entities), 208, 178, {4, 4, 24, 24});
    of_type(made.sketch, "offset").value = -8;
    expect_size(size_of(solved(made.sketch), made.entities), 204, 174, {2, 2, 22, 22});
    of_type(made.sketch, "offset").value = 5; // the sign says the side
    expect_size(size_of(solved(made.sketch), made.entities), 230, 200, {15, 15, 35, 35});
}

// R-SKT-013 TC-2, R-SKT-013.C3
TEST(sketch_offset, around_a_board_that_comes_from_outside) {
    const double pi = std::numbers::pi;
    const auto board = [&](double w) {
        std::vector<Entity> all{line("line-1", 2, 0, w - 2, 0),       arc("arc-2", w - 2, 2, 2, -pi / 2, 0),
                                line("line-3", w, 2, w, 83),          arc("arc-4", w - 2, 83, 2, 0, pi / 2),
                                line("line-5", w - 2, 85, 2, 85),     arc("arc-6", 2, 83, 2, pi / 2, pi),
                                line("line-7", 0, 83, 0, 2),          arc("arc-8", 2, 2, 2, pi, 1.5 * pi)};
        for (auto &one : all)
            one.reference = true;
        return all;
    };
    Sketch s;
    s.entities = board(220);
    const auto made = done(beside(s, {"line-5"}, 10));
    expect_size(size_of(made.sketch, made.entities), 240, 105, {12, 12, 12, 12});
    auto wider = made.sketch;
    const auto now = board(230);
    std::copy(now.begin(), now.end(), wider.entities.begin());
    expect_size(size_of(solved(wider), made.entities), 250, 105, {12, 12, 12, 12});
}

// R-SKT-013 TC-3, R-SKT-013.C4
TEST(sketch_offset, pieces_that_shrink_to_nothing_are_left_out) {
    Sketch s;
    const std::vector<sketch::Vec> corners{{0, 0}, {40, 0}, {40, 20}, {3, 20}, {3, 17}, {0, 17}};
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto a = corners[i], b = corners[(i + 1) % corners.size()];
        s.entities.push_back(line("line-" + std::to_string(i + 1), a.x, a.y, b.x, b.y));
    }
    for (int i = 1; i <= 6; ++i)
        rule(s, "coincident", {end("line-" + std::to_string(i)), start("line-" + std::to_string(i % 6 + 1))});
    const auto made = done(beside(s, {"line-2"}, -2));
    expect_size(size_of(made.sketch, made.entities), 36, 16, {});
    EXPECT_EQ(made.entities.size(), 6u);
    const auto no = refused(beside(s, {"line-2"}, -10));
    ASSERT_TRUE(no.largest);
    EXPECT_LT(*no.largest, 0);
    EXPECT_GT(*no.largest, -10);
    EXPECT_NE(no.why.find("Largest that fits: "), std::string::npos) << no.why;
    done(beside(s, {"line-2"}, *no.largest));
    // Far outside, the step is still there; a slot cut into a side is not, once the distance fills it.
    EXPECT_EQ(done(beside(s, {"line-2"}, 5)).entities.size(), 6u);
}

// R-SKT-013.C4: a notch closes outside when the distance is more than half its width.
TEST(sketch_offset, a_notch_that_fills_up) {
    Sketch s;
    const std::vector<sketch::Vec> corners{{0, 0}, {40, 0}, {40, 20}, {22, 20}, {22, 17}, {19, 17}, {19, 20}, {0, 20}};
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto a = corners[i], b = corners[(i + 1) % corners.size()];
        s.entities.push_back(line("line-" + std::to_string(i + 1), a.x, a.y, b.x, b.y));
    }
    const auto narrow = done(beside(s, {"line-1"}, 1));
    EXPECT_EQ(narrow.entities.size(), 8u);
    expect_size(size_of(narrow.sketch, narrow.entities), 42, 22, {});
    const auto wide = done(beside(s, {"line-1"}, 5));
    EXPECT_EQ(wide.entities.size(), 4u);
    expect_size(size_of(wide.sketch, wide.entities), 50, 30, {});
    const auto inside = done(beside(s, {"line-1"}, -2));
    EXPECT_EQ(inside.entities.size(), 8u);
    expect_size(size_of(inside.sketch, inside.entities), 36, 16, {});
}

TEST(sketch_offset, circles_open_chains_and_what_it_refuses) {
    Sketch s;
    s.entities = {circle("circle-1", 0, 0, 10), line("line-2", 50, 0, 80, 0), line("line-3", 80, 0, 80, 30), ellipse("ellipse-4", 0, 90, 5, 90, 4),
                  line("line-5", 80, 60, 90, 60)};
    rule(s, "coincident", {end("line-2"), start("line-3")});
    EXPECT_NEAR(size_of(done(beside(s, {"circle-1"}, 3)).sketch, {"circle-6"}).radii[0], 13, 1e-9);
    const auto tight = refused(beside(s, {"circle-1"}, -12));
    ASSERT_TRUE(tight.largest);
    EXPECT_NEAR(*tight.largest, -10, 0.01);
    EXPECT_EQ(refused(beside(s, {"circle-1"}, 0)).why, "An offset needs a distance");

    // An open chain goes to the side of the pointer, and the other way with a distance below 0.
    const auto under = done(beside(s, {"line-2"}, 5, {{60, -3}})).sketch;
    EXPECT_NEAR(under.find("line-6")->numbers[1], -5, 1e-6);
    EXPECT_NEAR(under.find("line-6")->numbers[2], 85, 1e-6);
    EXPECT_NEAR(under.find("line-7")->numbers[0], 85, 1e-6);
    EXPECT_NEAR(done(beside(s, {"line-2"}, -5, {{60, -3}})).sketch.find("line-6")->numbers[1], 5, 1e-6);

    EXPECT_FALSE(refused(beside(s, {"ellipse-4"}, 2)).why.empty());
    EXPECT_FALSE(refused(beside(s, {"line-2", "line-5"}, 2)).why.empty()) << "two pieces are no chain";
    EXPECT_FALSE(refused(beside(s, {}, 2)).why.empty());
}

// Without a distance the copy goes through the point, inside or outside.
TEST(sketch_offset, through_a_point) {
    const auto at = [](const Sketch &s, const std::string &id, double x, double y) {
        return done(sketch::edit(s, {"offset", {id}, {{x, y}}, {}, 0.5})).size.value_or(0);
    };
    const auto box = rectangle(0, 0, 40, 20);
    EXPECT_NEAR(at(box, box.entities[0].id, 20, 4), -4, 1e-9);
    EXPECT_NEAR(at(box, box.entities[0].id, 20, -3), 3, 1e-9);
    Sketch round;
    round.entities = {circle("circle-1", 0, 0, 10)};
    EXPECT_NEAR(at(round, "circle-1", 7, 0), -3, 1e-9);
    EXPECT_NEAR(at(round, "circle-1", 0, 12), 2, 1e-9);
    Sketch open;
    open.entities = {line("line-1", 0, 0, 20, 0)};
    const auto made = done(sketch::edit(open, {"offset", {"line-1"}, {{10, -5}}, {}, 0.5}));
    EXPECT_NEAR(made.size.value_or(0), 5, 1e-9);
    EXPECT_NEAR(made.sketch.entities.back().numbers[1], -5, 1e-6);
    refused(sketch::edit(open, {"offset", {"line-1"}, {{10, 0}}, {}, 0.5}));
}
