// The corners of a closed shape, set in groups: R-SKT-034 TC-1, TC-2, TC-3 and TC-5, R-SKT-036 TC-2, TC-3 and TC-4.
#include "core/document.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/sketch/corner_commands.h"
#include "core/sketch/regions.h"
#include "core/sketch/views.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "params_fixtures.h"
#include "sketch_fixtures.h"

namespace {

using namespace fixtures;
using params_fixtures::refusal;

/** A rectangle with its lower left corner locked to the origin, and its width (c-10) and height (c-11) as dimensions. */
Sketch box(double width, double height) {
    auto s = rectangle(0, 0, width, height);
    hold(s, start("line-1"));
    rule(s, "length", {whole("line-1")}, width);
    rule(s, "length", {whole("line-2")}, height);
    return s;
}

/** An L of six corners, one of them inside. */
Sketch ell() {
    Sketch s;
    const std::array<std::array<double, 2>, 6> at{{{0, 0}, {60, 0}, {60, 20}, {20, 20}, {20, 50}, {0, 50}}};
    for (std::size_t i = 0; i < at.size(); ++i) {
        const auto &to = at[(i + 1) % at.size()];
        s.entities.push_back(line("line-" + std::to_string(i + 1), at[i][0], at[i][1], to[0], to[1]));
    }
    for (std::size_t i = 1; i <= at.size(); ++i)
        rule(s, "coincident", {end("line-" + std::to_string(i)), start("line-" + std::to_string(i % at.size() + 1))});
    for (std::size_t i = 1; i <= at.size(); ++i)
        rule(s, i % 2 ? "horizontal" : "vertical", {whole("line-" + std::to_string(i))});
    hold(s, start("line-1"));
    return s;
}

/** A triangle with three sides of 60. */
Sketch triangle() {
    Sketch s;
    const double top = 60 * std::sqrt(3.0) / 2;
    s.entities = {line("line-1", 0, 0, 60, 0), line("line-2", 60, 0, 30, top), line("line-3", 30, top, 0, 0)};
    for (int i = 1; i <= 3; ++i) {
        rule(s, "coincident", {end("line-" + std::to_string(i)), start("line-" + std::to_string(i % 3 + 1))});
        rule(s, "length", {whole("line-" + std::to_string(i))}, 60);
    }
    rule(s, "horizontal", {whole("line-1")});
    hold(s, start("line-1"));
    return s;
}

struct Bench {
    core::Session session;

    explicit Bench(const Sketch &drawing) {
        params_fixtures::run(session, commands::part("Plate"));
        json::Object args{{"part", {"part-1"}}};
        for (auto &[name, value] : sketch::to_json(drawing))
            if (name == "entities" || name == "constraints")
                args.emplace(name, std::move(value));
        params_fixtures::run(session, commands::make("add_sketch", json::write(json::Value{std::move(args)})));
    }
    /** Sets the corners of the shape of line-1; empty when it was done, else why not. */
    std::string set(const std::string &more) {
        return refusal(session, commands::make("set_corners", R"({"feature":"sketch-1","entity":"line-1",)" + more + "}"));
    }
    json::Value view(const std::string &more = "") const {
        const auto args = json::parse(R"({"feature":"sketch-1","entity":"line-1")" + (more.empty() ? "" : "," + more) + "}").value();
        EXPECT_EQ(schema::check(args, *schema::definition("query:sketch_corners")).value_or(""), "");
        auto view = core::sketch_views::read_corners(session, args);
        EXPECT_EQ(schema::check(view, *schema::definition("view:sketch_corners")).value_or(""), "") << json::write(view);
        return view;
    }
    Sketch sketch() const { return std::get<Sketch>(sketch::from_json(session.document().snapshot()->parts[0]->features[0]->params)); }
    /** The size of each corner, in the order of the view: top left, top right, bottom right, bottom left. */
    std::vector<double> sizes() const {
        std::vector<double> out;
        const auto shown = view(); // held: a range-for does not keep the temporary of its range alive before C++23
        for (const auto &corner : *shown.member("corners")->as<json::Array>())
            out.push_back(*corner.member("value")->as<double>());
        return out;
    }
    std::string letters() const {
        std::string out;
        const auto shown = view(); // held: a range-for does not keep the temporary of its range alive before C++23
        for (const auto &corner : *shown.member("corners")->as<json::Array>())
            out += *corner.member("letter")->as<std::string>();
        return out;
    }
    /** Width and height of what the corner points span. */
    std::array<double, 2> span() const {
        double low[2] = {1e9, 1e9}, high[2] = {-1e9, -1e9};
        const auto shown = view(); // held: a range-for does not keep the temporary of its range alive before C++23
        for (const auto &corner : *shown.member("corners")->as<json::Array>()) {
            const auto &at = *corner.member("point")->as<json::Array>();
            for (std::size_t i = 0; i < 2; ++i) {
                low[i] = std::min(low[i], *at[i].as<double>());
                high[i] = std::max(high[i], *at[i].as<double>());
            }
        }
        return {high[0] - low[0], high[1] - low[1]};
    }
    double area() const {
        double sum = 0;
        for (const auto &region : sketch::regions(sketch()).list)
            sum += region.area;
        return sum;
    }
    /** The radius of every arc of the sketch as it is stored, the construction arcs of chamfers too. */
    std::vector<double> radii() const {
        std::vector<double> out;
        for (const auto &e : sketch().entities)
            if (e.kind == Kind::arc)
                out.push_back(e.numbers[2]);
        return out;
    }
    std::size_t arcs(double radius) const {
        const auto s = sketch();
        return static_cast<std::size_t>(std::count_if(s.entities.begin(), s.entities.end(), [&](const Entity &e) {
            return e.kind == Kind::arc && !e.construction && std::abs(e.numbers[2] - radius) < 1e-6;
        }));
    }
};

std::string word(const json::Value &value, const char *name) {
    const auto *member = value.member(name);
    const auto *found = member ? member->as<std::string>() : nullptr;
    return found ? *found : std::string();
}

void expect_sizes(const Bench &bench, const std::vector<double> &sizes, double width = 240, double height = 105) {
    const auto got = bench.sizes();
    ASSERT_EQ(got.size(), sizes.size());
    for (std::size_t i = 0; i < sizes.size(); ++i)
        EXPECT_NEAR(got[i], sizes[i], 1e-6) << "corner " << i;
    const auto span = bench.span();
    EXPECT_NEAR(span[0], width, 1e-6);
    EXPECT_NEAR(span[1], height, 1e-6);
}

} // namespace

// R-SKT-034 TC-1
TEST(sketch_corners, the_handheld_outline_step_by_step) {
    Bench bench(box(240, 105));
    params_fixtures::run(bench.session, params_fixtures::add("r_corner", "12"));
    params_fixtures::run(bench.session, params_fixtures::add("r_grip", "30"));
    EXPECT_EQ(word(bench.view(), "state"), "closed");
    EXPECT_EQ(bench.letters(), "AAAA");
    ASSERT_EQ(bench.set(R"("preset":"all","value":"=r_corner")"), "");
    expect_sizes(bench, {12, 12, 12, 12}); // top left, top right, bottom right, bottom left
    EXPECT_EQ(bench.letters(), "AAAA");
    ASSERT_EQ(bench.set(R"("preset":"top_bottom")"), "");
    expect_sizes(bench, {12, 12, 12, 12});
    EXPECT_EQ(bench.letters(), "AABB");
    ASSERT_EQ(bench.set(R"("group":"B","value":"=r_grip")"), "");
    expect_sizes(bench, {12, 12, 30, 30});
    ASSERT_EQ(bench.set(R"("own":1)"), "");
    EXPECT_EQ(bench.letters(), "ACBB");
    expect_sizes(bench, {12, 12, 30, 30}); // split off with what it had
    ASSERT_EQ(bench.set(R"("group":"C","value":"4")"), "");
    expect_sizes(bench, {12, 4, 30, 30});
    ASSERT_EQ(bench.set(R"("join":[0,1])"), "");
    expect_sizes(bench, {12, 12, 30, 30});
    EXPECT_EQ(bench.letters(), "AABB");
    // The groups keep their formulas.
    const auto shown = bench.view();
    for (const auto &group : *shown.member("groups")->as<json::Array>())
        EXPECT_EQ(word(group, "formula"), word(group, "letter") == "A" ? "=r_corner" : "=r_grip");
}

// R-SKT-034 TC-2
TEST(sketch_corners, round_chamfer_and_sharp) {
    Bench bench(box(40, 20));
    ASSERT_EQ(bench.set(R"("preset":"all","value":5)"), "");
    EXPECT_NEAR(bench.area(), 800 - (4 - std::numbers::pi) * 25, 0.01);
    EXPECT_NEAR(bench.area(), 778.54, 0.01);
    ASSERT_EQ(bench.set(R"("group":"A","finish":"chamfer")"), "");
    EXPECT_NEAR(bench.area(), 750, 0.01);
    expect_sizes(bench, {5, 5, 5, 5}, 40, 20);
    ASSERT_EQ(bench.set(R"("group":"A","finish":"sharp")"), "");
    EXPECT_NEAR(bench.area(), 800, 0.01);
    ASSERT_EQ(bench.set(R"("group":"A","finish":"round")"), "");
    EXPECT_NEAR(bench.area(), 778.54, 0.01); // the size was kept
}

// R-SKT-034 TC-3
TEST(sketch_corners, an_l_has_two_presets_and_six_corners) {
    Bench bench(ell());
    std::vector<std::string> presets;
    const auto shown = bench.view();
    for (const auto &one : *shown.member("presets")->as<json::Array>())
        presets.push_back(*one.as<std::string>());
    EXPECT_EQ(presets, (std::vector<std::string>{"all", "each"}));
    EXPECT_NE(bench.set(R"("preset":"top_bottom")"), "");
    ASSERT_EQ(bench.set(R"("preset":"all","value":3)"), "");
    EXPECT_EQ(bench.arcs(3), 6u);
    EXPECT_EQ(bench.sizes(), (std::vector<double>(6, 3.0)));
}

// R-SKT-034 TC-5
TEST(sketch_corners, each_change_is_one_undo_step) {
    Bench bench(box(240, 105));
    ASSERT_EQ(bench.set(R"("preset":"all","value":12)"), "");
    ASSERT_EQ(bench.set(R"("preset":"top_bottom")"), "");
    ASSERT_EQ(bench.set(R"("group":"B","value":30)"), "");
    expect_sizes(bench, {12, 12, 30, 30});
    ASSERT_TRUE(bench.session.undo());
    expect_sizes(bench, {12, 12, 12, 12});
    EXPECT_EQ(bench.letters(), "AABB");
    ASSERT_TRUE(bench.session.undo());
    EXPECT_EQ(bench.letters(), "AAAA");
}

// R-SKT-036 TC-2, and V1: what is proposed fits, a step more does not
TEST(sketch_corners, too_large_is_refused_with_what_fits) {
    Bench bench(box(240, 105));
    ASSERT_EQ(bench.set(R"("preset":"all","value":12)"), "");
    ASSERT_EQ(bench.set(R"("preset":"top_bottom")"), "");
    ASSERT_EQ(bench.set(R"("group":"B","value":30)"), "");
    EXPECT_EQ(bench.set(R"("group":"A","value":80)"), "Largest that fits: 75");
    expect_sizes(bench, {12, 12, 30, 30}); // the former value stays (C4)
    const auto proposed = *bench.view(R"("group":"A","value":"80")").member("proposed");
    EXPECT_EQ(word(proposed, "error"), "Largest that fits: 75");
    EXPECT_DOUBLE_EQ(*proposed.member("largest")->as<double>(), 75);
    EXPECT_EQ(proposed.member("corners")->as<json::Array>()->size(), 2u);
    EXPECT_EQ(proposed.member("sides")->as<json::Array>()->size(), 2u);
    EXPECT_EQ(bench.set(R"("group":"A","value":75.01)"), "Largest that fits: 75");
    EXPECT_EQ(bench.set(R"("group":"A","value":75)"), "");
    expect_sizes(bench, {75, 75, 30, 30});
}

// R-SKT-034 TC-1: a size lands on every arc of its group exactly, whatever the last digits of the solver (52.49999999999999 on
// MSVC): the arc its dimension names and the arcs its equal rules tie to it.
TEST(sketch_corners, a_size_is_met_to_the_last_digit) {
    Bench bench(box(240, 105));
    for (const double size : {52.5, 0.07, 12.34, 8.1}) {
        ASSERT_EQ(bench.set(std::string(R"("preset":"all","value":)") + std::to_string(size)), "");
        const double exact = std::stod(std::to_string(size));
        for (const double got : bench.sizes())
            EXPECT_EQ(got, exact) << size;
        ASSERT_EQ(bench.radii().size(), 4U) << size;
        for (const double got : bench.radii())
            EXPECT_EQ(got, exact) << size;
    }
    ASSERT_EQ(bench.set(R"("preset":"all","value":60)"), "Largest that fits: 52.5");
    ASSERT_EQ(bench.set(R"("preset":"all","value":52.5)"), "");
    for (const double got : bench.sizes())
        EXPECT_EQ(got, 52.5);
    EXPECT_EQ(bench.radii(), std::vector<double>(4, 52.5));
    ASSERT_EQ(bench.set(R"("preset":"top_bottom")"), "");
    ASSERT_EQ(bench.set(R"("group":"B","value":30.3)"), "");
    EXPECT_EQ(bench.radii().size(), 4U);
    for (const double got : bench.radii())
        EXPECT_TRUE(got == 52.5 || got == 30.3) << got;
}

// R-SKT-036 TC-1 in the core: the whole height taken by two corners
TEST(sketch_corners, two_corners_may_take_a_whole_side) {
    Bench bench(box(240, 105));
    ASSERT_EQ(bench.set(R"("preset":"all","value":12)"), "");
    EXPECT_EQ(bench.set(R"("group":"A","value":60)"), "Largest that fits: 52.5");
    expect_sizes(bench, {12, 12, 12, 12});
    ASSERT_EQ(bench.set(R"("group":"A","value":52.5)"), "");
    expect_sizes(bench, {52.5, 52.5, 52.5, 52.5});
    EXPECT_NEAR(bench.area(), 240 * 105 - (4 - std::numbers::pi) * 52.5 * 52.5, 0.01);
    ASSERT_EQ(bench.set(R"("group":"A","value":12)"), "");
    expect_sizes(bench, {12, 12, 12, 12});
    EXPECT_EQ(bench.arcs(12), 4u);
}

// R-SKT-036 TC-3
TEST(sketch_corners, a_triangle_in_a_project_of_two_decimals) {
    Bench bench(triangle());
    EXPECT_EQ(bench.set(R"("preset":"all","value":18)"), "Largest that fits: 17.32");
    EXPECT_EQ(bench.arcs(18), 0u);
    EXPECT_EQ(bench.set(R"("preset":"all","value":17.33)"), "Largest that fits: 17.32");
    ASSERT_EQ(bench.set(R"("preset":"all","value":17.32)"), "");
    EXPECT_EQ(bench.arcs(17.32), 3u);
}

// R-SKT-036 TC-4
TEST(sketch_corners, a_later_size_is_kept_and_the_group_is_wrong) {
    Bench bench(box(240, 105));
    ASSERT_EQ(bench.set(R"("preset":"all","value":50)"), "");
    ASSERT_EQ(refusal(bench.session, commands::make("change_rule", R"({"feature":"sketch-1","rule":"c-11","value":80})")), "");
    const auto now = bench.sketch();
    const auto rule = std::find_if(now.constraints.begin(), now.constraints.end(), [](const Constraint &c) { return c.id == "c-11"; });
    ASSERT_NE(rule, now.constraints.end());
    EXPECT_DOUBLE_EQ(*rule->value, 80);
    EXPECT_NEAR(bench.span()[1], 80, 1e-6);
    const auto shown = bench.view();
    const auto &group = shown.member("groups")->as<json::Array>()->front();
    EXPECT_EQ(word(group, "error"), "Largest that fits: 40");
    EXPECT_DOUBLE_EQ(*group.member("value")->as<double>(), 50); // what was asked for stays
    // Given room again, the corners take the size that was asked for.
    ASSERT_EQ(refusal(bench.session, commands::make("change_rule", R"({"feature":"sketch-1","rule":"c-11","value":105})")), "");
    EXPECT_EQ(word(bench.view().member("groups")->as<json::Array>()->front(), "error"), "");
    EXPECT_EQ(bench.arcs(50), 4u);
}

// R-SKT-035 TC-4 in the core: an open outline, and a circle
TEST(sketch_corners, open_outlines_and_circles) {
    Sketch open;
    open.entities = {line("line-1", 0, 0, 40, 0), line("line-2", 40, 0, 40, 20), line("line-3", 40, 20, 0, 20)};
    rule(open, "coincident", {end("line-1"), start("line-2")});
    rule(open, "coincident", {end("line-2"), start("line-3")});
    EXPECT_EQ(word(Bench(open).view(), "state"), "open");
    Sketch round;
    round.entities = {circle("line-1", 0, 0, 10)};
    EXPECT_EQ(word(Bench(round).view(), "state"), "none");
}

// R-SKT-034 C7: a group stands in the list of rules once, with its dimension and the parameter that drives it.
TEST(sketch_corners, a_group_is_one_row_of_the_rule_list) {
    Bench bench(box(240, 105));
    params_fixtures::run(bench.session, params_fixtures::add("r_corner", "12"));
    ASSERT_EQ(bench.set(R"("preset":"top_bottom","value":"=r_corner")"), "");
    ASSERT_EQ(bench.set(R"("group":"B","finish":"chamfer","value":"3")"), "");
    const auto list = core::sketch_views::read_rules(bench.session, json::parse(R"({"sketch":"sketch-1"})").value());
    std::vector<std::string> corners;
    std::size_t lengths = 0;
    for (const auto &row : *list.member("rows")->as<json::Array>()) {
        if (word(row, "type") == "corners")
            corners.push_back(word(row, "text"));
        lengths += word(row, "type") == "distance" || word(row, "type") == "length";
    }
    EXPECT_EQ(corners, (std::vector<std::string>{"Corners A (top) equal · R = r_corner", "Corners B (bottom) equal · chamfer = 3 mm"}));
    EXPECT_EQ(lengths, 2u); // the width and the height, now from corner point to corner point (R-SKT-034 C8)
}
