// What the Dimension tool measures, and the commands for what it made: R-SKT-028 TC-1 and TC-5, R-SKT-029 TC-3 and TC-4,
// R-SKT-030 TC-3 and TC-4, R-SKT-031 TC-4.
#include "core/document.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/sketch/dimension_commands.h"
#include "core/sketch/dimensions.h"
#include "core/sketch/fits.h"
#include "core/sketch/measure.h"
#include "core/sketch/solver.h"
#include "core/sketch/views.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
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
#include "timing.h"

namespace {

using namespace fixtures;
using params_fixtures::refusal;
using sketch::Offer;
using sketch::Pointing;
using sketch::Vec;

constexpr double PI = std::numbers::pi, INCH = 25.4;

double degrees(double angle) { return angle * 180 / PI; }
std::string plain(double size) { return std::to_string(std::lround(size)) + " mm"; }

Offer offer(const Sketch &s, const Pointing &pointing) {
    auto made = sketch::offered(s, pointing);
    if (const auto *hint = std::get_if<std::string>(&made)) {
        ADD_FAILURE() << *hint;
        return {};
    }
    return std::get<Offer>(std::move(made));
}
Offer offer(const Sketch &s, const std::vector<Ref> &refs, Vec at) {
    Pointing pointing{.picks = {}, .at = at};
    for (const auto &ref : refs)
        pointing.picks.push_back({ref});
    return offer(s, pointing);
}
std::string hint(const Sketch &s, const std::vector<Ref> &refs) {
    Pointing pointing;
    for (const auto &ref : refs)
        pointing.picks.push_back({ref});
    const auto made = sketch::offered(s, pointing);
    return std::holds_alternative<std::string>(made) ? std::get<std::string>(made) : "";
}
std::pair<std::string, double> made(const Sketch &s, const std::vector<Ref> &refs, Vec at) {
    const auto one = offer(s, refs, at);
    return {one.rule.type, one.rule.value.value_or(0)};
}
void expect(const std::pair<std::string, double> &is, const std::string &type, double value) {
    EXPECT_EQ(is.first, type);
    EXPECT_NEAR(std::abs(is.second), value, 1e-9) << type;
}

// Two lines from (0,0), the first at 0 and the second at 105 degrees.
Sketch corner() {
    Sketch s;
    const double angle = 105 * PI / 180;
    s.entities = {line("line-1", 0, 0, 50, 0), line("line-2", 0, 0, 40 * std::cos(angle), 40 * std::sin(angle))};
    rule(s, "coincident", {start("line-1"), start("line-2")});
    return s;
}

// The T-track slot of a 20 x 14 in face: 3/4 in wide from front to back, its middle 2 1/2 in from the left edge, line-9.
Sketch t_track() {
    auto s = rectangle(-7.875 * INCH, -7 * INCH, 0.75 * INCH, 14 * INCH);
    s.entities.push_back(line("line-9", -10 * INCH, -7 * INCH, -10 * INCH, 7 * INCH));
    return s;
}

// A slot 30 x 6 with round ends around (0,0).
Sketch slot() {
    Sketch s;
    s.entities = {line("line-1", -12, -3, 12, -3), arc("arc-2", 12, 0, 3, -PI / 2, PI / 2), line("line-3", 12, 3, -12, 3), arc("arc-4", -12, 0, 3, PI / 2, 3 * PI / 2)};
    rule(s, "coincident", {end("line-1"), start("arc-2")});
    rule(s, "coincident", {end("arc-2"), start("line-3")});
    rule(s, "coincident", {end("line-3"), start("arc-4")});
    rule(s, "coincident", {end("arc-4"), start("line-1")});
    return s;
}

// A document with a sketch that has something in it.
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
    std::string send(const std::string &type, const std::string &more) { return refusal(session, commands::make(type, R"({"feature":"sketch-1",)" + more + "}")); }
    Sketch sketch() const {
        for (const auto &feature : session.document().snapshot()->parts[0]->features)
            return std::get<Sketch>(sketch::from_json(feature->params));
        return {};
    }
    Constraint last() const { return sketch().constraints.back(); }
    std::string formula() const {
        const auto &formulas = session.document().snapshot()->parts[0]->features[0]->formulas;
        return formulas.empty() ? "" : *formulas.begin()->second.member("formula")->as<std::string>();
    }
    json::Value ask(const std::string &more) {
        auto view = core::sketch_views::read_dimension(session, json::parse(R"({"feature":"sketch-1",)" + more + "}").value());
        EXPECT_EQ(schema::check(view, *schema::definition("view:sketch_dimension")).value_or(""), "");
        return view;
    }
    json::Value row(const std::string &rule) {
        const auto view = core::sketch_views::read_rules(session, json::parse(R"({"sketch":"sketch-1"})").value());
        EXPECT_EQ(schema::check(view, *schema::definition("view:sketch_rules")).value_or(""), "");
        for (const auto &one : *view.member("rows")->as<json::Array>())
            if (*one.member("rules")->as<json::Array>()->front().as<std::string>() == rule)
                return one;
        ADD_FAILURE() << "no row for " << rule;
        return {};
    }
};

std::string word(const json::Value &value, const char *name) { return value.member(name) ? *value.member(name)->as<std::string>() : ""; }

} // namespace

// R-SKT-028 TC-1
TEST(sketch_dimension, the_kind_comes_from_the_picks) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 30, 40), line("line-2", 0, -50, 40, -50), line("line-3", 5, -62, 90, -62), circle("circle-4", 100, 0, 11), arc("arc-5", 100, 50, 8, 0, 2)};
    expect(made(s, {whole("line-1")}, {15, 60}), "horizontal_distance", 30);
    expect(made(s, {whole("line-1")}, {60, 20}), "vertical_distance", 40);
    expect(made(s, {whole("line-1")}, {14, 22}), "length", 50);
    expect(made(s, {start("line-1"), end("line-1")}, {15, 60}), "horizontal_distance", 30);
    expect(made(s, {start("line-1"), end("line-1")}, {-9, 20}), "vertical_distance", 40);
    expect(made(s, {start("line-1"), end("line-1")}, {14, 22}), "distance", 50);
    expect(made(s, {whole("line-2"), whole("line-3")}, {20, -55}), "distance", 12);
    expect(made(s, {end("line-1"), whole("line-2")}, {20, 0}), "distance", 90);
    expect(made(s, {whole("circle-4")}, {120, 0}), "diameter", 22);
    expect(made(s, {whole("arc-5")}, {120, 50}), "radius", 8);
    expect(made(s, {whole("line-1"), whole("line-2")}, {60, 0}), "angle", std::atan2(40, 30));
    expect(made(s, {whole("circle-4"), whole("arc-5")}, {100, 20}), "distance", 50);
    expect(made(s, {whole("line-2"), whole("circle-4")}, {60, -10}), "distance", 50);
    // A level line has one length, wherever the pointer is.
    expect(made(s, {whole("line-2")}, {90, 0}), "length", 40);
}

// R-SKT-028 C3 and C4
TEST(sketch_dimension, what_the_keys_ask_for) {
    Sketch s;
    s.entities = {line("line-1", 40, 10, 0, 10), arc("arc-2", 0, 0, 10, 0, PI / 2), circle("circle-3", 50, 50, 11)};
    s.entities[0].numbers = {40 * std::cos(0.3), 40 * std::sin(0.3), 0, 0}; // drawn from right to left
    auto one = offer(s, {.picks = {{whole("line-1")}}, .at = {20, 2}, .want = "angle"});
    EXPECT_NEAR(*one.rule.value, 0.3, 1e-12);
    expect({one.rule.type, *one.rule.value}, "angle", 0.3);
    one = offer(s, {.picks = {{whole("arc-2")}}, .at = {20, 2}, .want = "arc_length"});
    expect({one.rule.type, *one.rule.value}, "arc_length", 5 * PI);
    one = offer(s, {.picks = {{whole("arc-2")}}, .at = {20, 2}, .other = true});
    expect({one.rule.type, *one.rule.value}, "diameter", 20);
    one = offer(s, {.picks = {{whole("circle-3")}}, .at = {20, 2}, .other = true});
    expect({one.rule.type, *one.rule.value}, "radius", 11);

    // The length of an arc is kept by the solver.
    const auto ruled = std::get<sketch::Ruled>(sketch::add_rule(s, {.type = "arc_length", .items = {whole("arc-2")}, .value = 20}, plain)).sketch;
    const auto &arc = ruled.find("arc-2")->numbers;
    EXPECT_NEAR(arc[2] * (arc[4] - arc[3]), 20, 1e-6);
}

// R-SKT-028 C7
TEST(sketch_dimension, picks_without_a_size) {
    Sketch s;
    s.entities = {point("point-1", 0, 0), line("line-2", 0, 0, 10, 0), point("point-3", 0, 0)};
    EXPECT_EQ(hint(s, {}), "dimension.first");
    EXPECT_EQ(hint(s, {whole("point-1")}), "dimension.second");
    EXPECT_EQ(hint(s, {whole("point-1"), whole("point-3")}), "dimension.same");
    EXPECT_EQ(hint(s, {whole("gone-9")}), "dimension.none");
}

// R-SKT-028 TC-5
TEST(sketch_dimension, nothing_is_as_long_as_nothing) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 50, 0)};
    rule(s, "length", {whole("line-1")}, 50);
    Bench bench(s);
    for (const char *size : {"0", "-5", R"("0")", R"("-5 mm")"})
        EXPECT_EQ(bench.send("change_rule", R"("rule":"c-1","value":)" + std::string(size)), "This size must be more than 0") << size;
    EXPECT_EQ(bench.sketch().find("line-1")->numbers[2], 50);
    for (const char *type : {"length", "distance"}) {
        const auto items = std::string(type) == "length" ? R"([{"entity":"line-1"}])" : R"([{"entity":"line-1","at":"start"},{"entity":"line-1","at":"end"}])";
        EXPECT_EQ(bench.send("add_rule", R"("type":")" + std::string(type) + R"(","items":)" + items + R"(,"value":0)"), "This size must be more than 0") << type;
    }
}

// R-SKT-029 TC-1 and C1
TEST(sketch_dimension, four_angles_at_two_lines) {
    const auto s = corner();
    const double at[] = {50, 140, 230, 320}, sizes[] = {105, 75, 255, 75};
    for (const bool swapped : {false, true})
        for (std::size_t i = 0; i < 4; ++i) {
            const Vec pointer{30 * std::cos(at[i] * PI / 180), 30 * std::sin(at[i] * PI / 180)};
            const auto one = offer(s, swapped ? std::vector{whole("line-2"), whole("line-1")} : std::vector{whole("line-1"), whole("line-2")}, pointer);
            ASSERT_EQ(one.turns.size(), 4u);
            for (std::size_t k = 0; k < 4; ++k)
                EXPECT_NEAR(degrees(*one.turns[k].value), sizes[k], 1e-9);
            EXPECT_EQ(one.rule.refs, one.turns[i].refs);
            EXPECT_EQ(one.rule.turned, one.turns[i].turned);
            EXPECT_NEAR(degrees(*one.rule.value), sizes[i], 1e-9);
            // As a rule it is fulfilled where the lines are, so that nothing moves.
            auto wish = sketch::Wish{.type = "angle", .items = {one.items[0].ref, one.items[1].ref}, .value = one.rule.value};
            wish.turned = one.rule.turned;
            const auto ruled = std::get<sketch::Ruled>(sketch::add_rule(s, wish, plain)).sketch;
            for (const auto &entity : s.entities)
                for (std::size_t n = 0; n < entity.numbers.size(); ++n)
                    EXPECT_NEAR(ruled.find(entity.id)->numbers[n], entity.numbers[n], 1e-9);
        }
}

// R-SKT-029 TC-4
TEST(sketch_dimension, lines_that_do_not_touch) {
    Sketch s;
    s.entities = {line("line-1", 10, 0, 50, 0), line("line-2", 0, 10, 0, 50)};
    const auto all = sketch::angles(s, whole("line-1"), whole("line-2"));
    ASSERT_EQ(all.size(), 4u);
    const double sizes[] = {90, 90, 270, 90};
    for (std::size_t i = 0; i < 4; ++i) {
        EXPECT_NEAR(degrees(*all[i].value), sizes[i], 1e-9);
        const auto where = sketch::measure_of(s, all[i]);
        ASSERT_TRUE(where);
        EXPECT_NEAR(sketch::length(where->middle), 0, 1e-9);
    }
    EXPECT_TRUE(sketch::angles(s, whole("line-1"), whole("line-1")).empty());
}

// R-SKT-029 C4: the dimension stays on its side for every value.
TEST(sketch_dimension, an_angle_keeps_its_side) {
    auto s = corner();
    hold(s, whole("line-1"));
    const auto one = offer(s, {whole("line-1"), whole("line-2")}, {20, 10});
    auto kept = std::get<sketch::Ruled>(sketch::add_rule(s, {.type = "angle", .items = {one.items[0].ref, one.items[1].ref}, .value = one.rule.value}, plain)).sketch;
    const auto id = kept.constraints.back().id;
    for (const double angle : {120.0, 179.0, 181.0, 270.0, 350.0, 200.0, 90.0, 10.0}) {
        kept = std::get<sketch::Ruled>(sketch::add_rule(kept, {.type = {}, .items = {}, .value = angle * PI / 180, .rule = id}, plain)).sketch;
        const auto &at = kept.find("line-2")->numbers;
        EXPECT_NEAR(std::remainder(degrees(std::atan2(at[3] - at[1], at[2] - at[0])) - angle, 360), 0, 1e-6) << angle;
    }
}

// R-SKT-029 TC-3
TEST(sketch_dimension, a_flip_moves_nothing) {
    Bench bench(corner());
    ASSERT_EQ(bench.send("add_rule", R"("type":"angle","items":[{"entity":"line-1"},{"entity":"line-2"}],"value":"105","label":[12,9])"), "");
    const auto drawing = [&] { return json::write(sketch::to_json(bench.sketch()).at("entities")); }; // every digit
    const auto was = drawing();
    const auto id = bench.last().id;
    const auto flip = [&](const std::string &to) {
        const auto row = bench.row(id);
        const auto &flips = *row.member("flips")->as<json::Array>();
        for (std::size_t i = 0; i < flips.size(); ++i)
            if (*flips[i].as<std::string>() == to)
                return bench.send("restate_rule", R"("rule":")" + id + R"(","flip":)" + std::to_string(i));
        return "no " + to;
    };
    for (const auto &[to, formula] : {std::pair{75, "180\xC2\xB0 - (105)"}, {255, ""}, {105, ""}, {75, ""}, {105, ""}}) {
        ASSERT_EQ(flip(std::to_string(to) + "\xC2\xB0"), "");
        EXPECT_EQ(bench.last().id, id);
        EXPECT_NEAR(degrees(*bench.last().value), to, 1e-9);
        EXPECT_EQ(drawing(), was);
        EXPECT_NEAR(std::hypot((*bench.last().label)[0], (*bench.last().label)[1]), 15, 1e-9);
        EXPECT_LT(worst_miss(bench.sketch()), 1e-9);
        if (*formula && !bench.formula().empty())
            EXPECT_EQ(bench.formula(), formula);
    }
    EXPECT_NE(bench.send("restate_rule", R"("rule":"c-1","flip":0)"), "");
    EXPECT_NE(bench.send("restate_rule", R"("rule":")" + id + R"(","flip":9)"), "");
}

// R-SKT-028 C4 and R-SKT-029 C5 with a name: it goes on deciding the size.
TEST(sketch_dimension, a_name_goes_with_the_other_way_to_say_it) {
    Sketch s;
    s.entities = {circle("circle-1", 0, 0, 11)};
    Bench bench(s);
    params_fixtures::run(bench.session, params_fixtures::add("hole", "22"));
    ASSERT_EQ(bench.send("add_rule", R"("type":"diameter","items":[{"entity":"circle-1"}],"value":"hole")"), "");
    ASSERT_EQ(bench.send("restate_rule", R"("rule":"c-1","type":"radius")"), "");
    EXPECT_EQ(bench.last().type, "radius");
    EXPECT_EQ(*bench.last().value, 11);
    EXPECT_NE(bench.formula().find("/ 2"), std::string::npos) << bench.formula();
    params_fixtures::run(bench.session, params_fixtures::edit("parameter-1", "30"));
    EXPECT_NEAR(bench.sketch().find("circle-1")->numbers[2], 15, 1e-9);
    const auto halved = bench.formula();
    ASSERT_EQ(bench.send("restate_rule", R"("rule":"c-1","type":"diameter")"), "");
    EXPECT_EQ(bench.formula().find("2"), std::string::npos) << halved << " became " << bench.formula();
    EXPECT_NE(bench.send("restate_rule", R"("rule":"c-1","type":"diameter")"), "");
}

// R-SKT-030 C1, TC-2
TEST(sketch_dimension, a_slot_is_measured_from_its_centre_line) {
    auto s = slot();
    s.entities.push_back(line("line-9", -20, -30, -20, 30));
    for (const char *part : {"line-1", "arc-2", "line-3", "arc-4"}) {
        const auto found = sketch::slot_of(s, part, {});
        ASSERT_TRUE(found) << part;
        EXPECT_NEAR(sketch::length(found->to - found->from), 24, 1e-9);
    }
    // Across the slot; the line runs along it.
    s.entities.back() = line("line-9", -30, -20, 30, -20);
    hold(s, whole("line-9"));
    rule(s, "horizontal", {whole("line-1")});
    rule(s, "equal", {whole("arc-2"), whole("arc-4")});
    for (const char *side : {"line-1", "line-3"})
        for (const char *end : {"arc-2", "arc-4"})
            rule(s, "tangent", {whole(side), whole(end)});
    const auto one = offer(s, {whole("line-9"), whole("line-3")}, {20, -10});
    expect({one.rule.type, *one.rule.value}, "distance", 20);
    ASSERT_EQ(one.middles.size(), 1u);
    EXPECT_TRUE(one.sketch.find(one.middles[0])->construction);
    // Its width is between its own edges.
    expect(made(s, {whole("line-1"), whole("line-3")}, {20, 0}), "distance", 6);

    // The command draws the line that it needs, once, and the line stays in the middle.
    Bench bench(s);
    const auto seen = bench.ask(R"("items":[{"entity":"line-9"},{"entity":"line-3"}],"at":[20,-10])");
    EXPECT_EQ(seen.member("middles")->as<json::Array>()->size(), 1u);
    EXPECT_EQ(word(seen, "said"), "20 mm");
    EXPECT_EQ(word(*seen.member("drawn"), "text"), "20");
    EXPECT_EQ(bench.sketch().entities.size(), 5u);
    const auto add = R"("type":"distance","items":)" + json::write(*seen.member("items")) + R"(,"label":)" + json::write(*seen.member("label"));
    ASSERT_EQ(bench.send("add_rule", add + R"(,"value":25)"), "");
    EXPECT_EQ(bench.sketch().entities.size(), 6u);
    const auto after = bench.sketch();
    const auto &middle = after.entities.back().numbers, &edge = after.find("line-9")->numbers;
    EXPECT_NEAR(middle[1] - edge[1], 25, 1e-6);
    EXPECT_NEAR(after.find("arc-2")->numbers[1] - edge[1], 25, 1e-6);
    EXPECT_EQ(offer(after, {whole("line-9"), whole("line-3")}, {20, -10}).sketch.entities.size(), 6u);
}

// R-SKT-030 TC-3, and what TC-1 says of the sizes
TEST(sketch_dimension, the_edge_of_a_slot_on_purpose) {
    const auto s = t_track();
    const Vec face{20 * INCH, 14 * INCH}, at{-8 * INCH, 0};
    const auto one = offer(s, {.picks = {{whole("line-9")}, {whole("line-4")}}, .at = at, .face = face});
    expect({one.rule.type, *one.rule.value}, "distance", 2.5 * INCH);
    EXPECT_EQ(one.middles.size(), 1u);
    const auto edge = offer(s, {.picks = {{whole("line-9")}, {whole("line-4"), true}}, .at = at, .face = face});
    expect({edge.rule.type, *edge.rule.value}, "distance", 2.125 * INCH);
    EXPECT_TRUE(edge.middles.empty());
}

// R-SKT-030 TC-4
TEST(sketch_dimension, an_ordinary_rectangle) {
    auto s = rectangle(-20, -10, 40, 20);
    s.entities.push_back(line("line-9", -100, -50, -100, 50));
    const auto one = offer(s, {.picks = {{whole("line-9")}, {whole("line-4")}}, .at = {-50, 0}, .face = {200, 100}});
    expect({one.rule.type, *one.rule.value}, "distance", 80);
    EXPECT_TRUE(one.middles.empty());
    // The whole face is no slot either.
    const auto whole_face = rectangle(-100, -50, 200, 100);
    EXPECT_FALSE(sketch::slot_of(whole_face, "line-1", {200, 100}));
}

// R-SKT-031 TC-4
TEST(sketch_dimension, what_measures_becomes_what_holds) {
    auto s = rectangle(0, 0, 60, 40);
    s.entities.push_back(line("line-5", 30, 0, 30, 40));
    rule(s, "on", {start("line-5"), whole("line-1")});
    rule(s, "horizontal_distance", {start("line-1"), start("line-5")}, 30);
    rule(s, "horizontal_distance", {start("line-5"), end("line-1")}, 30);
    rule(s, "length", {whole("line-1")}, 60);
    s.constraints.back().driving = false;
    const auto id = s.constraints.back().id, half = s.constraints[s.constraints.size() - 2].id;
    const auto again = [&](const Sketch &of) { return std::get<sketch::Ruled>(sketch::add_rule(of, {.type = {}, .items = {}, .value = 60, .rule = id}, plain)); };
    const auto first = again(s);
    EXPECT_FALSE(first.sketch.constraints.back().driving);
    auto other = s;
    ASSERT_FALSE(sketch::remove_rules(other, {half}));
    const auto second = again(other);
    EXPECT_TRUE(second.sketch.constraints.back().driving);
    EXPECT_EQ(second.sketch.constraints.back().value, 60);
}

// SCR-SKETCH-04.E4: a label keeps the place where it was put beside its dimension.
TEST(sketch_dimension, a_label_stays_where_it_was_put) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 40, 0)};
    rule(s, "length", {whole("line-1")}, 40);
    Bench bench(s);
    ASSERT_EQ(bench.send("place_label", R"("rule":"c-1","at":[10,-12])"), "");
    EXPECT_EQ(*bench.last().label, (std::array<double, 2>{-10, -12}));
    const auto place = [&] {
        const auto &model = *bench.session.document().snapshot();
        const auto all = core::sketch_views::dimensions_of(model, *model.parts[0]->features[0], bench.sketch());
        const auto &at = *(*all.as<json::Array>())[0].member("at")->as<json::Array>();
        return std::pair{*at[0].as<double>(), *at[1].as<double>()};
    };
    EXPECT_EQ(place(), (std::pair{10.0, -12.0}));
    ASSERT_EQ(bench.send("change_rule", R"("rule":"c-1","value":60)"), "");
    const auto now = bench.sketch().find("line-1")->numbers;
    EXPECT_NEAR(place().first, (now[0] + now[2]) / 2 - 10, 1e-9);
    EXPECT_NEAR(place().second, -12, 1e-9);
    ASSERT_EQ(bench.send("place_label", R"("rule":"c-1")"), "");
    EXPECT_FALSE(bench.last().label);
    EXPECT_NE(bench.send("place_label", R"("rule":"c-9","at":[1,2])"), "");
    EXPECT_NE(bench.send("place_label", R"("rule":"c-1","at":[1])"), "");
}

// What is cut shorter loses the sizes that no longer hold; what only measures goes on measuring.
TEST(sketch_dimension, a_trim_and_the_sizes_of_the_line) {
    for (const bool driving : {true, false}) {
        Sketch s;
        s.entities = {line("line-1", 0, 0, 40, 0), line("line-2", 10, -20, 10, 20)};
        rule(s, "length", {whole("line-1")}, 40);
        s.constraints.back().driving = driving;
        s.constraints.back().label = {{0, -12}};
        Bench bench(s);
        ASSERT_EQ(bench.send("edit_sketch", R"("tool":"trim","points":[[25,0]],"reach":1)"), "");
        const auto after = bench.sketch();
        const auto size = std::find_if(after.constraints.begin(), after.constraints.end(), [](const Constraint &one) { return one.type == "length"; });
        ASSERT_EQ(size != after.constraints.end(), !driving);
        if (driving)
            continue;
        EXPECT_NEAR(*size->value, 10, 1e-6);
        EXPECT_EQ(*size->label, (std::array<double, 2>{0, -12}));
    }
}

// R-SKT-049 TC-3: whether the others decide a size, without changing the sketch, in time on 200 entities.
TEST(sketch_dimension, what_the_others_decide_already) {
    const auto told = [](const Sketch &s, const std::string &type, const std::vector<Ref> &refs, int turned = 0) {
        const auto before = json::write(json::Value{sketch::to_json(s)});
        Constraint candidate{.id = {}, .type = type, .refs = refs, .value = {}, .locked = {}, .driving = true, .hidden = false, .position = {}, .turned = turned, .label = {}};
        candidate.value = sketch::measured(s, candidate);
        bool decided = false;
        const double took = timing::best_within(100, [&] {
            const auto from = std::chrono::steady_clock::now();
            decided = sketch::in_force(s, candidate);
            return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
        });
        EXPECT_EQ(json::write(json::Value{sketch::to_json(s)}), before) << type;
        return std::pair{decided, took};
    };
    auto box = rectangle(0, 0, 100, 60);
    rule(box, "length", {whole("line-3")}, 100);
    rule(box, "length", {whole("line-4")}, 60);
    EXPECT_TRUE(told(box, "length", {whole("line-1")}).first);

    Sketch triangle;
    triangle.entities = {line("line-1", 0, 0, 40, 0), line("line-2", 40, 0, 0, 30), line("line-3", 0, 30, 0, 0)};
    for (int i = 1; i <= 3; ++i) {
        rule(triangle, "coincident", {end("line-" + std::to_string(i)), start("line-" + std::to_string(i % 3 + 1))});
        rule(triangle, "length", {whole("line-" + std::to_string(i))}, i == 1 ? 40 : i == 2 ? 50 : 30);
    }
    EXPECT_TRUE(told(triangle, "angle", {whole("line-3"), whole("line-1")}).first);

    auto large = chain(20, 0);
    std::erase_if(large.constraints, [](const Constraint &one) { return one.type == "length" && one.refs[0].entity == "line-192"; });
    ASSERT_EQ(large.entities.size(), 200u);
    const auto [free, took] = told(large, "length", {whole("line-192")});
    EXPECT_FALSE(free);
    sketch::Drag drag(large, end("line-192"));
    ASSERT_EQ(drag.to(588, 25).status, sketch::Status::solved);
    const auto [moved, after] = told(drag.sketch(), "length", {whole("line-192")});
    EXPECT_FALSE(moved);
    std::printf("whether 200 entities decide a size: %.1f ms, after a drag %.1f ms\n", took, after);
    if (!timing::SIMULATOR && timing::SLOW_BUILD.empty()) { // C4, on the computer of the limits
        const double slower = timing::slower();
        EXPECT_LT(took, 100 * slower);
        EXPECT_LT(after, 100 * slower);
    }
}

// R-SKT-049 C1, C3, C5: what the view says of a size that is there, and of one that the others decide.
TEST(sketch_dimension, a_size_is_offered_once) {
    auto box = rectangle(0, 0, 100, 60);
    rule(box, "length", {whole("line-3")}, 100);
    rule(box, "length", {whole("line-4")}, 60);
    box.entities.push_back(circle("circle-6", 50, 30, 10));
    rule(box, "diameter", {whole("circle-6")}, 20);
    Bench bench(box);
    const auto there = bench.ask(R"("items":[{"entity":"line-3"}],"at":[50,70])");
    EXPECT_EQ(word(there, "there"), "c-9");
    EXPECT_EQ(word(there, "says"), "Top edge already has a size, 100. Click to change it");
    const auto round = bench.ask(R"("items":[{"entity":"circle-6"}],"at":[70,40],"other":true)");
    EXPECT_EQ(word(round, "type"), "radius");
    EXPECT_EQ(word(round, "there"), "c-11");
    const auto given = bench.ask(R"("items":[{"entity":"line-1"}],"at":[50,-10])");
    EXPECT_FALSE(given.member("there"));
    EXPECT_TRUE(given.member("measure"));
    EXPECT_EQ(word(*given.member("drawn"), "text"), "(100)");
    EXPECT_EQ(word(given, "says"), "The other sizes give 100 already, so this one would only measure");
    const auto free = bench.ask(R"("items":[{"entity":"line-1"},{"entity":"circle-6"}],"at":[50,-10])");
    EXPECT_FALSE(free.member("measure"));
    EXPECT_FALSE(free.member("there"));
    EXPECT_EQ(bench.sketch().constraints.size(), 11u);
}
