// What a sketch still needs, in words and as directions, and Lock position: R-SKT-021 TC-1 and TC-2, R-SKT-022 TC-1 to TC-4,
// and what the arrows of R-SKT-020 are made from.
#include "core/sketch/figures.h"
#include "core/sketch/fits.h"
#include "core/sketch/lock_position.h"
#include "core/sketch/solver.h"
#include "core/sketch/standing.h"
#include "core/sketch/words.h"

#include "core/queries.h"
#include "core/schema.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "sketch_drawing.h"
#include "sketch_fixtures.h"
#include "timing.h"

namespace {

using namespace fixtures;
using sketch::Freedom;

std::string in_mm(double size) { return std::to_string(std::lround(size)) + " mm"; }

std::string said(const Sketch &s) {
    const auto figures = sketch::figures(s);
    return sketch::standing(sketch::analyse(s, figures), figures, sketch::Names(s));
}

std::vector<Freedom> ways(const Sketch &s, std::size_t figure = 0) {
    const auto figures = sketch::figures(s);
    return sketch::analyse(s, figures).figures.at(figure).directions;
}

bool has_move(const std::vector<Freedom> &all, double x, double y) {
    return std::any_of(all.begin(), all.end(), [&](const Freedom &one) {
        return one.kind == Freedom::Kind::move && std::abs(one.x * y - one.y * x) < 1e-6;
    });
}

std::size_t turns(const std::vector<Freedom> &all) {
    return static_cast<std::size_t>(std::count_if(all.begin(), all.end(), [](const Freedom &one) { return one.kind == Freedom::Kind::rotate; }));
}

Sketch placed(const Sketch &s, const std::vector<Ref> &items = {}) {
    auto made = sketch::lock_position(s, items);
    if (const auto *why = std::get_if<std::string>(&made)) {
        ADD_FAILURE() << *why;
        return s;
    }
    return std::get<Sketch>(std::move(made));
}

std::vector<std::string> list(const Sketch &s) {
    std::vector<std::string> out;
    for (const auto &row : sketch::rows(s, sketch::Names(s), in_mm))
        out.push_back(row.text);
    return out;
}

// Adds the entities and rules of `more` to `s`, with other IDs.
void join(Sketch &s, Sketch more, const std::string &mark) {
    for (auto &one : more.entities) {
        one.id.insert(one.id.find('-') + 1, mark);
        s.entities.push_back(one);
    }
    for (auto &one : more.constraints) {
        one.id.insert(one.id.find('-') + 1, mark);
        for (auto &ref : one.refs)
            ref.entity.insert(ref.entity.find('-') + 1, mark);
        s.constraints.push_back(one);
    }
}

Sketch triangle() {
    Sketch s;
    s.entities = {line("line-1", 10, 10, 40, 10), line("line-2", 40, 10, 25, 40), line("line-3", 25, 40, 10, 10)};
    rule(s, "coincident", {end("line-1"), start("line-2")});
    rule(s, "coincident", {end("line-2"), start("line-3")});
    rule(s, "coincident", {end("line-3"), start("line-1")});
    rule(s, "length", {whole("line-1")}, 30);
    rule(s, "length", {whole("line-2")}, std::hypot(15, 30));
    rule(s, "length", {whole("line-3")}, std::hypot(15, 30));
    return s;
}

} // namespace

// R-SKT-021 TC-1
TEST(sketch_free, from_free_to_defined) {
    auto s = rectangle(10, 10, 50, 30);
    EXPECT_EQ(said(s), "3 things free: width, height, position");
    rule(s, "length", {whole("line-1")}, 50);
    EXPECT_EQ(said(s), "2 things free: height, position");
    rule(s, "length", {whole("line-2")}, 30);
    EXPECT_EQ(said(s), "1 thing free: position");
    rule(s, "horizontal_distance", {start("line-1")}, 10);
    EXPECT_EQ(said(s), "1 thing free: vertical position");
    rule(s, "vertical_distance", {start("line-1")}, 10);
    EXPECT_EQ(said(s), "Fully defined");
}

// R-SKT-021 TC-2
TEST(sketch_free, several_shapes) {
    auto s = rectangle(0, 0, 50, 30);
    s.entities.push_back(circle("circle-5", 100, 0, 5));
    s.entities.push_back(circle("circle-6", 100, 50, 8));
    EXPECT_EQ(said(s), "7 things free: Rectangle 1 width, Rectangle 1 height, Circle 1 diameter and 4 more");
}

TEST(sketch_free, a_size_that_follows_from_another_is_not_named) {
    auto s = rectangle(0, 0, 50, 30);
    rule(s, "equal", {whole("line-1"), whole("line-2")});
    EXPECT_EQ(said(s), "2 things free: width, position");
    hold(s, start("line-1"));
    EXPECT_EQ(said(s), "1 thing free: width");
}

TEST(sketch_free, every_kind_has_its_words) {
    const auto alone = [](const Entity &one) {
        Sketch s;
        s.entities = {one};
        return said(s);
    };
    EXPECT_EQ(alone(line("line-1", 0, 0, 30, 10)), "3 things free: length, angle, position");
    EXPECT_EQ(alone(circle("circle-1", 0, 0, 5)), "2 things free: diameter, position");
    EXPECT_EQ(alone(arc("arc-1", 0, 0, 5, 0, 2)), "3 things free: radius, angle, position");
    EXPECT_EQ(alone(ellipse("ellipse-1", 0, 0, 4, 1, 3)), "4 things free: width, length, angle and 1 more");
    EXPECT_EQ(alone(point("point-1", 1, 2)), "1 thing free: position");
    EXPECT_EQ(said(Sketch{}), "");
}

// Every freedom is named: with all that is listed fixed, nothing is left.
TEST(sketch_free, the_list_is_complete) {
    auto open = triangle(); // three lengths set, so only place and angle are left
    EXPECT_EQ(said(open), "2 things free: angle, position");
    open.constraints.resize(3);
    EXPECT_EQ(said(open), "5 things free: Line 1 length, Line 2 length, Line 3 length and 2 more");
    Sketch spline;
    spline.entities = {point("point-1", 0, 0), point("point-2", 10, 5), point("point-3", 20, 0), {"spline-4", Kind::spline, {}, false, false, {"point-1", "point-2", "point-3"}}};
    EXPECT_EQ(said(spline).substr(0, 13), "3 things free");
}

TEST(sketch_free, two_rules_that_disagree) {
    auto s = rectangle(0, 0, 50, 30);
    rule(s, "length", {whole("line-1")}, 50);
    rule(s, "length", {whole("line-3")}, 55);
    EXPECT_EQ(said(s), "Two rules disagree");
}

TEST(sketch_free, a_projected_shape_is_not_counted) {
    auto s = rectangle(0, 0, 50, 30);
    s.entities.push_back(circle("circle-5", 100, 0, 5));
    s.entities.back().reference = true;
    EXPECT_EQ(said(s), "3 things free: width, height, position");
}

// What the arrows show: R-SKT-020 C1 to C3.
TEST(sketch_free, the_ways_of_a_shape_as_a_whole) {
    auto s = rectangle(10, 10, 50, 30);
    rule(s, "length", {whole("line-1")}, 50);
    rule(s, "length", {whole("line-2")}, 30);
    auto all = ways(s);
    ASSERT_EQ(all.size(), 2U);
    EXPECT_TRUE(has_move(all, 1, 0) && has_move(all, 0, 1));
    rule(s, "vertical_distance", {start("line-1")}, 10);
    all = ways(s);
    ASSERT_EQ(all.size(), 1U);
    EXPECT_TRUE(has_move(all, 1, 0));
    rule(s, "horizontal_distance", {start("line-1")}, 10);
    EXPECT_TRUE(ways(s).empty());

    auto held = rectangle(10, 10, 50, 30);
    hold(held, start("line-1"));
    EXPECT_TRUE(ways(held).empty()) << "it grows, but does not move as a whole";
    EXPECT_EQ(turns(ways(triangle())), 1U);
}

// A shape that hangs on another one, so that it is not all of what its rules tie together.
TEST(sketch_free, the_ways_of_a_shape_that_hangs_on_another) {
    auto s = rectangle(0, 0, 50, 30);
    join(s, rectangle(100, 0, 20, 20), "9");
    rule(s, "horizontal", {start("line-1"), start("line-91")});
    hold(s, start("line-1"));
    const auto all = ways(s, 1);
    ASSERT_EQ(all.size(), 1U);
    EXPECT_TRUE(has_move(all, 1, 0));
}

TEST(sketch_free, shapes_and_their_centres) {
    auto s = rectangle(0, 0, 50, 30);
    s.entities.push_back(point("point-5", 25, 15));
    rule(s, "symmetric", {start("line-1"), start("line-3"), whole("point-5")});
    s.entities.push_back(line("line-6", 50, 30, 80, 60)); // from a corner, and yet a shape of its own
    rule(s, "coincident", {start("line-6"), end("line-2")});
    const auto found = sketch::figures(s);
    ASSERT_EQ(found.size(), 2U);
    EXPECT_EQ(found[0].name, "Rectangle 1");
    EXPECT_EQ(found[0].edges.size(), 4U);
    EXPECT_TRUE(found[0].is_centred);
    EXPECT_EQ(found[0].anchor, whole("point-5"));
    EXPECT_EQ(sketch::figures(rectangle(0, 0, 5, 5))[0].anchor.entity, "line-1");
}

TEST(sketch_free, the_one_point_distances_and_the_angle_of_a_line) {
    auto s = rectangle(0, 0, 50, 30);
    rule(s, "horizontal_distance", {start("line-1")}, 12);
    rule(s, "vertical_distance", {start("line-1")}, -7);
    const auto done = sketch::solve(s);
    ASSERT_EQ(done.status, sketch::Status::solved);
    const auto corner = at(done.sketch, start("line-1"));
    EXPECT_NEAR(corner.x, 12, 1e-6);
    EXPECT_NEAR(corner.y, -7, 1e-6);

    Sketch turned;
    turned.entities = {line("line-1", 0, 0, 30, 1), arc("arc-2", 50, 0, 8, 0.1, 2), ellipse("ellipse-3", 0, 50, 5, 51, 3)};
    rule(turned, "angle", {whole("line-1")}, 0.5);
    rule(turned, "angle", {center("arc-2"), start("arc-2")}, 0.3);
    rule(turned, "angle", {whole("ellipse-3")}, 0.4);
    const auto result = sketch::solve(turned);
    ASSERT_EQ(result.status, sketch::Status::solved);
    const auto &n = result.sketch.entities[0].numbers;
    EXPECT_NEAR(std::atan2(n[3] - n[1], n[2] - n[0]), 0.5, 1e-6);
    EXPECT_NEAR(result.sketch.entities[1].numbers[3], 0.3, 1e-6);
    const auto &e = result.sketch.entities[2].numbers;
    EXPECT_NEAR(std::atan2(e[3] - e[1], e[2] - e[0]), 0.4, 1e-6);
    EXPECT_EQ(list(turned)[0], "Line 1 is at 28.65°");
    EXPECT_EQ(list(s)[8], "The start of bottom edge is 12 mm from the origin sideways");
    EXPECT_EQ(list(s)[9], "The start of bottom edge is 7 mm from the origin in height");
}

// What each drawing tool leaves free, and that Lock position takes the place of it and no size.
TEST(sketch_free, each_tool_leaves_its_sizes_free) {
    struct Case {
        const char *shape;
        std::vector<sketch::Vec> points;
        double sides;
        const char *free, *left;
    };
    for (const auto &one : std::vector<Case>{{"line", {{5, 5}, {30, 20}}, 0, "3 things free: length, angle, position", "1 thing free: length"},
                                             {"centred_rectangle", {{20, 20}, {45, 30}}, 0, "3 things free: width, height, position", "2 things free: width, height"},
                                             {"slot", {{0, 0}, {40, 5}, {20, 12}}, 0, "2 things free: angle, position", "Fully defined"},
                                             {"polygon", {{30, 30}, {45, 33}}, 6, "3 things free: length, angle, position", "1 thing free: length"},
                                             {"ellipse", {{0, 0}, {30, 5}, {1, 12}}, 0, "4 things free: width, length, angle and 1 more", "2 things free: width, length"},
                                             {"centred_arc", {{0, 0}, {10, 0}, {0, 10}}, 0, "3 things free: radius, angle, position", "2 things free: radius, angle"}}) {
        auto request = plain(one.shape, one.points);
        if (one.sides > 0)
            request.sides = one.sides;
        auto drawn = sketch::draw(Sketch{}, request);
        ASSERT_TRUE(std::holds_alternative<sketch::Drawn>(drawn)) << one.shape;
        const auto &s = std::get<sketch::Drawn>(drawn).sketch;
        EXPECT_EQ(sketch::figures(s).size(), 1U) << one.shape;
        EXPECT_EQ(said(s), one.free) << one.shape;
        EXPECT_EQ(said(placed(s)), one.left) << one.shape;
    }
}

// R-SKT-022 TC-1
TEST(sketch_lock_position, defined_in_one_step) {
    auto s = rectangle(12, 7, 240, 105);
    rule(s, "length", {whole("line-1")}, 240);
    rule(s, "length", {whole("line-2")}, 105);
    const auto before = list(s).size();
    const auto locked = placed(s, {whole("line-3")});
    EXPECT_EQ(sketch::analyse(locked).state, sketch::State::defined);
    EXPECT_NEAR(at(locked, start("line-1")).x, 12, 1e-9);
    EXPECT_NEAR(at(locked, start("line-1")).y, 7, 1e-9);
    ASSERT_EQ(list(locked).size(), before + 1);
    EXPECT_EQ(list(locked).back(), "Position is locked to the origin");
    EXPECT_EQ(std::get<std::string>(sketch::lock_position(locked, {})), "Already in place");
}

// R-SKT-022 TC-2
TEST(sketch_lock_position, sizes_stay_free) {
    const auto locked = placed(rectangle(12, 7, 240, 105), {whole("line-1")});
    EXPECT_EQ(said(locked), "2 things free: width, height");
}

// R-SKT-022 TC-3; the name of the part that a hole is projected from comes with projecting
TEST(sketch_lock_position, to_a_projected_hole) {
    Sketch s;
    s.entities = {circle("circle-1", 40, 25, 5), circle("circle-2", 30, 20, 3)};
    s.entities[0].reference = true;
    rule(s, "diameter", {whole("circle-2")}, 6);
    auto locked = placed(s, {whole("circle-2"), center("circle-1")});
    EXPECT_EQ(sketch::analyse(locked).state, sketch::State::defined);
    EXPECT_EQ(list(locked).back(), "Position is locked to Circle 1");
    EXPECT_EQ(list(locked).size(), 2U);
    locked.entities[0].numbers[0] += 5; // the motor moves
    const auto done = sketch::solve(locked);
    ASSERT_EQ(done.status, sketch::Status::solved);
    EXPECT_NEAR(done.sketch.entities[1].numbers[0], 35, 1e-6);
    EXPECT_NEAR(done.sketch.entities[1].numbers[1], 20, 1e-6);
}

// R-SKT-022 TC-4
TEST(sketch_lock_position, a_shape_that_can_turn) {
    const auto before = list(triangle()).size();
    const auto locked = placed(triangle(), {whole("line-2")});
    EXPECT_EQ(sketch::analyse(locked).state, sketch::State::defined);
    EXPECT_EQ(list(locked).size(), before + 1);
    EXPECT_EQ(locked.entities[0].numbers, triangle().entities[0].numbers);
}

// C2, C4 and C5 for the other kinds: the place is gone from the sentence, and no size with it.
TEST(sketch_lock_position, every_kind) {
    const auto alone = [](const Entity &one) {
        Sketch s;
        s.entities = {one};
        return said(placed(s));
    };
    EXPECT_EQ(alone(line("line-1", 0, 0, 30, 10)), "1 thing free: length");
    EXPECT_EQ(alone(circle("circle-1", 3, 4, 5)), "1 thing free: diameter");
    EXPECT_EQ(alone(arc("arc-1", 0, 0, 5, 0, 2)), "2 things free: radius, angle");
    EXPECT_EQ(alone(ellipse("ellipse-1", 0, 0, 4, 1, 3)), "2 things free: width, length");
    EXPECT_EQ(alone(point("point-1", 1, 2)), "Fully defined");
}

// Only what is missing is added, and only to the shapes that are named.
TEST(sketch_lock_position, what_is_half_in_place) {
    auto s = rectangle(12, 7, 40, 20);
    rule(s, "horizontal_distance", {start("line-2")}, 52);
    const auto locked = placed(s, {whole("line-1")});
    EXPECT_EQ(said(locked), "2 things free: width, height");
    join(s, rectangle(100, 0, 20, 20), "9");
    EXPECT_EQ(said(placed(s, {whole("line-91")})), "5 things free: Rectangle 1 width, Rectangle 2 width, Rectangle 1 height and 2 more");
    const auto all = placed(s);
    EXPECT_EQ(said(all), "4 things free: Rectangle 1 width, Rectangle 2 width, Rectangle 1 height and 1 more");
    EXPECT_EQ(list(all).size(), list(s).size() + 1) << "one action, one row";
}

// The command, the view that the shell reads, the undo and the way through a file.
TEST(sketch_lock_position, not_while_rules_disagree) {
    auto s = rectangle(0, 0, 50, 30);
    rule(s, "length", {whole("line-1")}, 50);
    rule(s, "length", {whole("line-3")}, 55);
    const auto made = sketch::lock_position(s, {});
    ASSERT_TRUE(std::holds_alternative<std::string>(made));
    EXPECT_FALSE(std::get<std::string>(made).empty());
}

TEST(sketch_lock_position, through_the_interface) {
    const std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};
    const auto send = [&](const std::string &command) { return std::string(hc_execute(context.get(), command.c_str(), nullptr) == HC_OK ? "" : hc_last_error()); };
    const auto read = [&] {
        const char *text = nullptr;
        EXPECT_EQ(hc_query(context.get(), "sketch_rules", R"({"sketch":"sketch-1"})", &text), HC_OK) << hc_last_error();
        auto value = json::parse(text).value();
        const auto wrong = schema::check(value, *schema::definition("view:sketch_rules"));
        EXPECT_FALSE(wrong) << *wrong;
        return value;
    };
    const auto sentence = [](const json::Value &view) { return *view.member("sentence")->as<std::string>(); };
    const auto shape = [](const json::Value &view) { return (*view.member("shapes")->as<json::Array>())[0]; };
    ASSERT_EQ(send(commands::part("Plate")), "");
    ASSERT_EQ(send(commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})")), "");
    ASSERT_EQ(send(commands::make("draw_shape", R"({"feature":"sketch-1","shape":"rectangle","points":[[12,7],[252,112]],"values":[240,105]})")), "");
    auto view = read();
    const auto rows = view.member("rows")->as<json::Array>()->size();
    EXPECT_EQ(sentence(view), "1 thing free: position");
    EXPECT_FALSE(*shape(view).member("placed")->as<bool>());
    EXPECT_EQ(json::write(*shape(view).member("missing")), R"(["position"])");
    EXPECT_EQ(shape(view).member("directions")->as<json::Array>()->size(), 2U);

    ASSERT_EQ(send(commands::make("lock_position", R"({"feature":"sketch-1","items":[]})")), "");
    view = read();
    EXPECT_EQ(sentence(view), "Fully defined");
    EXPECT_TRUE(*shape(view).member("placed")->as<bool>());
    ASSERT_EQ(view.member("rows")->as<json::Array>()->size(), rows + 1);
    const auto &row = view.member("rows")->as<json::Array>()->back();
    EXPECT_EQ(*row.member("text")->as<std::string>(), "Position is locked to the origin");
    EXPECT_NE(send(commands::make("lock_position", R"({"feature":"sketch-1","items":[]})")).find("Already in place"), std::string::npos);
    const auto mine = json::write(*row.member("rules"));
    ASSERT_EQ(send(commands::make("remove_rules", R"({"feature":"sketch-1","rules":)" + mine + "}")), "");
    EXPECT_EQ(sentence(read()), "1 thing free: position");
    EXPECT_EQ(hc_undo(context.get(), nullptr), HC_OK);
    EXPECT_EQ(hc_undo(context.get(), nullptr), HC_OK);
    view = read();
    EXPECT_EQ(sentence(view), "1 thing free: position");
    EXPECT_EQ(view.member("rows")->as<json::Array>()->size(), rows);
}

// What joins the rules of one action is kept in the document.
TEST(sketch_lock_position, is_kept_in_the_document) {
    const auto locked = placed(triangle());
    const auto back = sketch::from_json(sketch::to_json(locked));
    ASSERT_TRUE(std::holds_alternative<Sketch>(back));
    EXPECT_EQ(list(std::get<Sketch>(back)), list(locked));
    auto without = locked;
    ASSERT_FALSE(sketch::remove_rules(without, {locked.constraints.back().id}));
    EXPECT_EQ(list(without), list(triangle())) << "the whole lock goes";
}

// The time of R-SKT-021 and R-SKT-020 beside that of the states alone, which a change paid before.
TEST(sketch_free, quick_with_200_shapes) {
    const auto all = sketch_200();
    const auto time = [](auto work) {
        const auto begin = std::chrono::steady_clock::now();
        work();
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
    };
    const double states = time([&] { (void)sketch::analyse(all); });
    const double both = timing::best_within(500, [&] { return time([&] { (void)said(all); }); });
    std::printf("[ timing   ] states %.1f ms, with words and shapes %.1f ms\n", states, both);
    if (timing::SLOW_BUILD.empty())
        EXPECT_LT(both, 500);
}

TEST(sketch_lock_position, quick_with_200_shapes) {
    Sketch loose;
    for (int i = 0; i < 50; ++i)
        join(loose, rectangle(60.0 * i, 0, 50, 30), std::to_string(i + 10));
    for (const auto &all : {loose, sketch_200()}) {
        const auto begin = std::chrono::steady_clock::now();
        const auto made = sketch::lock_position(all, {});
        const double took = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
        std::printf("[ timing   ] every shape of 200 edges locked in %.1f ms\n", took);
        EXPECT_TRUE(std::holds_alternative<Sketch>(made));
        if (timing::SLOW_BUILD.empty())
            EXPECT_LT(took, 3000);
    }
}
