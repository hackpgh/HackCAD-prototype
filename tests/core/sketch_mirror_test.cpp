// Mirror images: R-SKT-014 TC-1.
#include "core/sketch/edit.h"
#include "core/sketch/regions.h"
#include "sketch_drawing.h"
#include "sketch_tools.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <variant>
#include <vector>

namespace {

using namespace fixtures;

sketch::Edit mirrored(const Sketch &s, std::vector<std::string> ids) { return sketch::edit(s, {"mirror", std::move(ids), {}, {}, 0}); }

void expect_box(const Sketch &s, const std::vector<std::string> &ids, double x0, double y0, double x1, double y1) {
    double is[4] = {INFINITY, INFINITY, -INFINITY, -INFINITY};
    for (const auto &id : ids) {
        const auto &n = s.find(id)->numbers;
        is[0] = std::min({is[0], n[0], n[2]}), is[1] = std::min({is[1], n[1], n[3]});
        is[2] = std::max({is[2], n[0], n[2]}), is[3] = std::max({is[3], n[1], n[3]});
    }
    const double wanted[4] = {x0, y0, x1, y1};
    for (int i = 0; i < 4; ++i)
        EXPECT_NEAR(is[i], wanted[i], 1e-5) << i;
}

} // namespace

// R-SKT-014 TC-1, R-SKT-014.C1, R-SKT-014.C5, R-SKT-014.C6
TEST(sketch_mirror, follows_the_original_and_has_nothing_free) {
    auto s = rectangle(-200.025, 0, 19.05, 355.6);
    s.entities.push_back(line("line-5", 0, 0, 0, 100));
    s.entities.back().construction = true;
    s.entities.push_back(point("point-6", -190.5, 177.8));
    hold(s, whole("line-5"));
    hold(s, whole("point-6"));
    rule(s, "symmetric", {start("line-1"), start("line-3"), whole("point-6")});
    rule(s, "horizontal_distance", {start("line-1"), end("line-1")}, 19.05);
    rule(s, "vertical_distance", {start("line-2"), end("line-2")}, 355.6);
    s = sketch::solve(s).sketch;
    ASSERT_EQ(sketch::analyse(s).state, sketch::State::defined);
    const auto made = done(mirrored(s, {"line-5", "line-1", "line-2", "line-3", "line-4"}));
    EXPECT_EQ(made.entities.size(), 4u);
    expect_box(made.sketch, made.entities, 190.5 - 9.525, 0, 190.5 + 9.525, 355.6);
    EXPECT_EQ(sketch::analyse(made.sketch).state, sketch::State::defined);
    EXPECT_EQ(sketch::regions(made.sketch).list.size(), 2u);
    auto wider = made.sketch;
    for (auto &c : wider.constraints)
        if (c.type == "horizontal_distance")
            c.value = 20;
    const auto now = sketch::solve(wider);
    ASSERT_EQ(now.status, sketch::Status::solved);
    expect_box(now.sketch, made.entities, 180.5, 0, 200.5, 355.6);
}

TEST(sketch_mirror, every_kind_of_shape) {
    Sketch s;
    s.entities = {line("line-1", 0, -50, 3, 50), circle("circle-2", 20, 0, 4), arc("arc-3", 30, 10, 5, 0.3, 2), ellipse("ellipse-4", 50, 0, 54, 1, 3),
                  line("line-5", sketch::curve_of(arc("", 30, 10, 5, 0.3, 2)).at(2).x, sketch::curve_of(arc("", 30, 10, 5, 0.3, 2)).at(2).y, 20, 30),
                  point("point-6", 20, 0)};
    rule(s, "coincident", {end("arc-3"), start("line-5")});
    rule(s, "coincident", {center("circle-2"), whole("point-6")});
    s = drawn(s, plain("spline", {{60, 0}, {70, 8}, {80, 0}})).sketch;
    const auto spline = s.entities.back().id;
    const auto made = done(mirrored(s, {"line-1", "circle-2", "arc-3", "ellipse-4", "line-5", "point-6", spline}));
    EXPECT_EQ(made.entities.size(), 9u) << "a spline brings its points";
    const auto before = sketch::analyse(s), after = sketch::analyse(made.sketch);
    EXPECT_EQ(after.freedoms, before.freedoms) << "the copies move only with the originals";
    EXPECT_EQ(sketch::solve(made.sketch).status, sketch::Status::solved);
}

// Half an outline whose ends are on the line becomes a whole one.
TEST(sketch_mirror, half_an_outline) {
    Sketch s;
    s.entities = {line("line-1", 0, -50, 0, 50), line("line-2", 0, 0, 20, 0), line("line-3", 20, 0, 20, 30), line("line-4", 20, 30, 0, 30)};
    rule(s, "coincident", {end("line-2"), start("line-3")});
    rule(s, "coincident", {end("line-3"), start("line-4")});
    rule(s, "on", {start("line-2"), whole("line-1")});
    rule(s, "on", {end("line-4"), whole("line-1")});
    s.entities[0].construction = true;
    const auto made = done(mirrored(s, {"line-1", "line-2", "line-3", "line-4"}));
    EXPECT_EQ(made.entities.size(), 3u);
    const auto all = sketch::regions(made.sketch).list;
    ASSERT_EQ(all.size(), 1u);
    EXPECT_NEAR(all[0].area, 1200, 1e-6);
}

TEST(sketch_mirror, what_it_refuses) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 0, 50), circle("circle-2", 0, 20, 4), line("line-3", 0, 60, 0, 80)};
    EXPECT_EQ(refused(mirrored(s, {"line-1"})).why, "Select what to mirror first");
    EXPECT_EQ(refused(mirrored(s, {"line-1", "circle-2", "line-3"})).why, "What is selected is its own mirror image here");
    EXPECT_FALSE(refused(mirrored(s, {"circle-2", "line-1"})).why.empty()) << "a circle is no line to mirror across";
}
