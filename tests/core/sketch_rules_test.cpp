// The rules as a member reads and gives them: R-SKT-017 TC-1, R-SKT-019 TC-1 and TC-2, and the commands behind the list, the
// marks and the picker.
#include "core/sketch/fits.h"
#include "core/sketch/solver.h"
#include "core/sketch/words.h"

#include "core/queries.h"
#include "core/schema.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <numbers>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "sketch_fixtures.h"
#include "timing.h"

namespace {

using namespace fixtures;

std::string millimetres(double size) {
    auto text = std::to_string(std::lround(size * 100));
    return text.insert(text.size() > 2 ? text.size() - 2 : 0, ".") + " mm";
}

std::vector<std::string> texts(const Sketch &s, const sketch::Words &words = sketch::english()) {
    std::vector<std::string> out;
    for (const auto &row : sketch::rows(s, sketch::Names(s, words), millimetres, words))
        out.push_back(row.text);
    return out;
}

Ref spot(const std::string &id) { return whole(id); }

std::set<std::string> offered(const Sketch &s, const std::vector<Ref> &items) {
    const auto found = sketch::fits(s, items);
    std::set<std::string> all(found.fitting.begin(), found.fitting.end());
    all.insert(found.already.begin(), found.already.end());
    return all;
}

sketch::Ruled ruled(const Sketch &s, const std::string &type, const std::vector<Ref> &items) {
    auto made = sketch::add_rule(s, type, items, millimetres);
    if (const auto *clash = std::get_if<sketch::Clash>(&made))
        ADD_FAILURE() << clash->why;
    return std::holds_alternative<sketch::Ruled>(made) ? std::get<sketch::Ruled>(std::move(made)) : sketch::Ruled{};
}

sketch::Clash refused(const Sketch &s, const std::string &type, const std::vector<Ref> &items) {
    auto made = sketch::add_rule(s, type, items, millimetres);
    EXPECT_TRUE(std::holds_alternative<sketch::Clash>(made)) << type;
    return std::holds_alternative<sketch::Clash>(made) ? std::get<sketch::Clash>(std::move(made)) : sketch::Clash{};
}

// A document with a rectangle 40 x 20 from the origin and its sizes.
struct Bench {
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};

    Bench() {
        EXPECT_EQ(run("add_sketch", ""), "");
        EXPECT_EQ(run("draw_shape", R"("shape":"rectangle","points":[[10,10],[50,30]],"values":[40,20])"), "");
    }
    std::string run(const std::string &type, const std::string &args) {
        if (type == "add_sketch") {
            hc_execute(context.get(), commands::part("Plate").c_str(), nullptr);
            return send(commands::make(type, R"({"part":"part-1","entities":[],"constraints":[]})"));
        }
        return send(commands::make(type, R"({"feature":"sketch-1",)" + args + "}"));
    }
    std::string send(const std::string &command) {
        return hc_execute(context.get(), command.c_str(), nullptr) == HC_OK ? "" : hc_last_error();
    }
    json::Value read(const std::string &view, const std::string &args) {
        const char *text = nullptr;
        EXPECT_EQ(hc_query(context.get(), view.c_str(), args.c_str(), &text), HC_OK) << hc_last_error();
        auto value = json::parse(text).value();
        const auto wrong = schema::check(value, *schema::definition("view:" + view));
        EXPECT_FALSE(wrong) << *wrong;
        return value;
    }
    json::Value rules() { return read("sketch_rules", R"({"sketch":"sketch-1"})"); }
    // The rule IDs of the row with a text, as a JSON list.
    std::string named(const std::string &text) {
        const auto all = rules();
        for (const auto &row : *all.member("rows")->as<json::Array>())
            if (*row.member("text")->as<std::string>() == text)
                return json::write(*row.member("rules"));
        ADD_FAILURE() << "no rule: " << text;
        return "[]";
    }
    std::string state(const std::string &name) {
        const auto all = rules();
        for (const auto &one : *all.member("entities")->as<json::Array>())
            if (*one.member("name")->as<std::string>() == name)
                return *one.member("state")->as<std::string>();
        return "missing";
    }
};

} // namespace

// The table of sketch.cpp is tied to the enumeration of gcs_rules.cpp: a type that is missing in one of them throws.
TEST(sketch_rules, every_type_reaches_the_solver) {
    Sketch s = rectangle(0, 0, 40, 20);
    s.entities.insert(s.entities.end(), {circle("circle-5", 60, 10, 8), arc("arc-6", 80, 10, 8, 0, 2), arc("arc-7", 80, 40, 8, 0, 2),
                                         ellipse("ellipse-8", 0, 60, 5, 60, 4), point("point-9", 3, 3), line("line-10", 0, -5, 40, -5)});
    const std::map<std::string, std::pair<std::vector<Ref>, double>, std::less<>> examples{
        {"coincident", {{spot("point-9"), start("line-1")}, 0}},
        {"horizontal", {{spot("line-1")}, 0}},
        {"vertical", {{spot("line-2")}, 0}},
        {"parallel", {{spot("line-1"), spot("line-3")}, 0}},
        {"perpendicular", {{spot("line-1"), spot("line-2")}, 0}},
        {"tangent", {{spot("line-1"), spot("circle-5")}, 0}},
        {"equal", {{spot("line-1"), spot("line-3")}, 0}},
        {"symmetric", {{start("line-1"), end("line-1"), spot("line-2")}, 0}},
        {"midpoint", {{spot("point-9"), spot("line-1")}, 0}},
        {"concentric", {{spot("circle-5"), spot("arc-6")}, 0}},
        {"collinear", {{spot("line-1"), spot("line-3")}, 0}},
        {"on", {{spot("point-9"), spot("circle-5")}, 0}},
        {"lock", {{spot("point-9")}, 0}},
        {"length", {{spot("line-1")}, 40}},
        {"horizontal_distance", {{spot("line-1")}, 40}},
        {"vertical_distance", {{spot("line-2")}, 20}},
        {"distance", {{spot("point-9"), start("line-1")}, 4}},
        {"radius", {{spot("circle-5")}, 8}},
        {"diameter", {{spot("circle-5")}, 16}},
        {"angle", {{spot("line-1"), spot("line-2")}, 1}},
        {"overall_length", {{spot("arc-6"), spot("arc-7")}, 46}},
        {"arc_length", {{spot("arc-6")}, 16}},
        {"major_diameter", {{spot("ellipse-8")}, 12}},
        {"minor_diameter", {{spot("ellipse-8")}, 8}},
        {"offset", {{spot("line-1"), spot("line-10")}, -5}},
        {"turning_diameter", {{spot("point-9"), spot("line-1")}, 6}},
    };
    for (const auto name : sketch::rule_types()) {
        const auto found = examples.find(name);
        ASSERT_NE(found, examples.end()) << "no example for " << name;
        auto one = s;
        one.constraints.clear();
        if (name == "lock")
            hold(one, found->second.first[0]);
        else if (found->second.second != 0)
            rule(one, std::string(name), found->second.first, found->second.second);
        else
            rule(one, std::string(name), found->second.first);
        ASSERT_FALSE(sketch::problem(one)) << *sketch::problem(one);
        EXPECT_NO_THROW(sketch::solve(one)) << name;
        EXPECT_NE(texts(one)[0], name) << "no sentence for " << name;
    }
    EXPECT_EQ(examples.size(), sketch::rule_types().size());
    for (const auto name : sketch::member_rules())
        EXPECT_TRUE(name == "construction" || examples.count(name)) << name;
}

// R-SKT-017 TC-1, R-SKT-017.C1, C2, C6
TEST(sketch_rules, a_sentence_for_each_rule) {
    Sketch s = rectangle(0, 0, 40, 20);
    s.entities.insert(s.entities.end(), {line("line-5", 60, 0, 90, 0), line("line-6", 60, 10, 90, 20), circle("circle-7", 10, 40, 5),
                                         circle("circle-8", 10, 40, 8), arc("arc-9", 50, 40, 8, 0, 2)});
    rule(s, "parallel", {spot("line-2"), spot("line-4")});
    rule(s, "perpendicular", {spot("line-1"), spot("line-5")});
    rule(s, "tangent", {spot("line-6"), spot("circle-7")});
    rule(s, "equal", {spot("line-5"), spot("line-6")});
    rule(s, "symmetric", {start("line-5"), start("line-6"), spot("line-3")});
    rule(s, "midpoint", {spot("line-5"), center("circle-7")});
    rule(s, "concentric", {spot("circle-7"), spot("circle-8")});
    rule(s, "collinear", {spot("line-5"), spot("line-6")});
    rule(s, "on", {center("arc-9"), spot("circle-8")});
    hold(s, start("line-1"));
    rule(s, "length", {spot("line-1")}, 40);
    const std::vector<std::string> golden{
        "Bottom edge and right edge are joined",
        "Right edge and top edge are joined",
        "Top edge and left edge are joined",
        "Left edge and bottom edge are joined",
        "Bottom edge is horizontal",
        "Right edge is vertical",
        "Top edge is horizontal",
        "Left edge is vertical",
        "Right edge and left edge are parallel",
        "Bottom edge and Line 1 are perpendicular",
        "Line 2 and Circle 1 are tangent",
        "Line 1 and Line 2 are equal",
        "The start of Line 1 and the start of Line 2 are symmetric about top edge",
        "The centre of Circle 1 is at the middle of Line 1",
        "Circle 1 and Circle 2 have the same centre",
        "Line 1 and Line 2 lie on one straight line",
        "The centre of Arc 1 is on Circle 2",
        "The start of bottom edge is locked to the origin",
        "Bottom edge is 40.00 mm long",
    };
    EXPECT_EQ(texts(s), golden);

    auto other = sketch::english();
    for (auto &[key, text] : other)
        if (text.starts_with("{A}") || text.starts_with("{B}"))
            text = "«" + text + "»";
    for (const auto &text : texts(s, other))
        EXPECT_TRUE(text.starts_with("«") && text.ends_with("»")) << text;
}

// R-SKT-017.C2: the names follow the shape, however it was drawn and turned over.
TEST(sketch_rules, edges_are_named_by_where_they_are) {
    auto s = rectangle(0, 20, 40, -20); // drawn from its upper left corner down
    EXPECT_EQ(sketch::Names(s).of("line-1"), "top edge");
    EXPECT_EQ(sketch::Names(s).of("line-2"), "right edge");
    auto more = rectangle(100, 0, 40, 20);
    for (auto &entity : more.entities) {
        entity.id = "line-1" + entity.id.substr(5);
        s.entities.push_back(entity);
    }
    for (auto &one : more.constraints) {
        one.id = "c-1" + one.id.substr(2);
        for (auto &ref : one.refs)
            ref.entity = "line-1" + ref.entity.substr(5);
        s.constraints.push_back(one);
    }
    EXPECT_EQ(sketch::Names(s).of("line-13"), "top edge of Rectangle 2");
    // A triangle is none, nor is a shape with a corner that is far from square.
    const auto triangle = chain(1, 0);
    EXPECT_EQ(sketch::Names(triangle).of("line-1"), "Line 1");
    auto skew = rectangle(0, 0, 40, 20);
    skew.entities[2].numbers = {60, 20, 20, 20};
    skew.entities[1].numbers = {40, 0, 60, 20};
    skew.entities[3].numbers = {20, 20, 0, 0};
    EXPECT_EQ(sketch::Names(skew).of("line-3"), "Line 3");
}

// Rounded corners have names of their own, and as a set one row: "Corners A are equal" (R-SKT-017.C1).
TEST(sketch_rules, rounded_corners_make_one_row) {
    Bench bench;
    for (const char *corner : {"[10,10]", "[50,10]", "[50,30]", "[10,30]"})
        ASSERT_EQ(bench.run("edit_sketch", std::string(R"("tool":"fillet","entities":[],"points":[)") + corner + R"(],"size":3,"reach":1)"), "");
    std::vector<std::string> arcs;
    const auto rules = bench.rules();
    for (const auto &one : *rules.member("entities")->as<json::Array>())
        if (one.member("name")->as<std::string>()->find("corner") != std::string::npos)
            arcs.push_back(*one.member("id")->as<std::string>());
    ASSERT_EQ(arcs.size(), 4u);
    EXPECT_EQ(bench.state("top left corner") == "missing", false);
    std::string items;
    for (const auto &id : arcs)
        items += (items.empty() ? "" : ",") + (R"({"entity":")" + id + "\"}");
    // The sizes make them equal already; without those the rule says something.
    for (const auto &row : *rules.member("rows")->as<json::Array>())
        if (*row.member("type")->as<std::string>() == "radius") {
            ASSERT_EQ(bench.run("remove_rules", R"("rules":)" + json::write(*row.member("rules"))), "");
        }
    ASSERT_EQ(bench.run("add_rule", R"("type":"equal","items":[)" + items + "]"), "");
    const auto ids = bench.named("Corners A are equal");
    EXPECT_EQ(std::count(ids.begin(), ids.end(), ','), 2);
    ASSERT_EQ(bench.run("remove_rules", R"("rules":)" + ids), "");
    const auto after = bench.rules();
    for (const auto &text : *after.member("rows")->as<json::Array>())
        EXPECT_NE(*text.member("text")->as<std::string>(), "Corners A are equal");
}

// A size says its value on its mark; a rule without a value has none.
TEST(sketch_rules, a_size_has_its_value_for_the_mark) {
    Bench bench;
    const auto rules = bench.rules();
    int sizes = 0;
    for (const auto &row : *rules.member("rows")->as<json::Array>()) {
        const auto type = *row.member("type")->as<std::string>();
        const auto *size = row.member("size");
        EXPECT_EQ(size != nullptr, type == "length" || type == "distance") << type;
        if (size) {
            ++sizes;
            const auto text = *size->as<std::string>();
            EXPECT_TRUE(text.find("40") == 0 || text.find("20") == 0) << text;
        }
    }
    EXPECT_EQ(sizes, 2);
}

// What only measures stands in brackets, in the list and beside the shape.
TEST(sketch_rules, a_size_that_only_measures_is_in_brackets) {
    auto s = rectangle(0, 0, 40, 20);
    rule(s, "length", {whole("line-2")}, 20);
    s.constraints.back().driving = false;
    const auto row = sketch::rows(s, sketch::Names(s), millimetres).back();
    EXPECT_FALSE(row.driving);
    EXPECT_EQ(row.text, "Right edge is (20.00 mm) long");
    EXPECT_EQ(row.size, "(20.00 mm)");
}

// R-SKT-019 TC-1, R-SKT-019.C1
TEST(sketch_rules, what_fits_is_the_table) {
    Sketch s;
    s.entities = {point("point-1", 1, 2),         point("point-2", 13, 5),       point("point-3", 4, 21),
                  line("line-4", 20, 0, 50, 4),   line("line-5", 20, 10, 60, 31), line("line-6", 33, -20, 35, -50),
                  circle("circle-7", 80, 0, 6),   circle("circle-8", 110, 3, 9), circle("circle-9", 140, 8, 11),
                  arc("arc-10", 80, 50, 6, 0, 2), arc("arc-11", 110, 55, 9, 0, 2), arc("arc-12", 140, 59, 11, 0, 2),
                  ellipse("ellipse-13", 0, 80, 5, 80, 4), ellipse("ellipse-14", 40, 83, 47, 83, 4), ellipse("ellipse-15", 80, 89, 88, 89, 6)};
    const std::string letters = "PLCAE";
    const auto expected = [](const std::string &kinds) {
        std::set<std::string> out{"construction"};
        const auto count = [&](const char *of) {
            return static_cast<std::size_t>(std::count_if(kinds.begin(), kinds.end(), [&](char c) { return std::string(of).find(c) != std::string::npos; }));
        };
        const auto points = count("P"), lines = count("L"), rounds = count("CA"), all = kinds.size();
        if (all == 1 && points == 1)
            out.insert("lock");
        if ((all == 1 && lines == 1) || (all == 2 && points == 2))
            out.insert({"horizontal", "vertical"});
        if (all == 2 && points == 2)
            out.insert("coincident");
        if (all == 2 && points == 1 && lines == 1)
            out.insert({"coincident", "midpoint"});
        if (all == 2 && points == 1 && lines == 0)
            out.insert("on");
        if (all == 2 && lines == 2)
            out.insert({"parallel", "perpendicular", "collinear"});
        if (all == 2 && rounds >= 1 && rounds + lines == 2)
            out.insert("tangent");
        if (all == 2 && rounds == 2)
            out.insert("concentric");
        if (all >= 2 && (lines == all || rounds == all))
            out.insert("equal");
        if (all == 3 && kinds[2] == 'L' && kinds[0] == kinds[1])
            out.insert("symmetric");
        return out;
    };
    int tried = 0;
    const auto check = [&](const std::vector<std::size_t> &of) {
        std::string kinds;
        std::vector<Ref> items;
        for (std::size_t i = 0; i < of.size(); ++i) {
            kinds += letters[of[i]];
            items.push_back(spot(s.entities[3 * of[i] + i].id));
        }
        EXPECT_EQ(offered(s, items), expected(kinds)) << kinds;
        ++tried;
    };
    for (std::size_t a = 0; a < 5; ++a) {
        check({a});
        for (std::size_t b = 0; b < 5; ++b) {
            check({a, b});
            for (std::size_t c = 0; c < 5; ++c)
                check({a, b, c});
        }
    }
    EXPECT_EQ(tried, 155);
    EXPECT_EQ(offered(s, {spot("line-4"), spot("line-5")}), (std::set<std::string>{"parallel", "perpendicular", "equal", "collinear", "construction"}));
    EXPECT_EQ(offered(s, {}), std::set<std::string>{"lock"});
    // A point of a thing says nothing about the thing itself.
    EXPECT_EQ(offered(s, {start("line-4"), spot("line-4")}), std::set<std::string>{"construction"});
}

// Whatever is offered can be carried out, or says why not.
TEST(sketch_rules, what_fits_can_be_added) {
    Sketch s;
    s.entities = {point("point-1", 1, 2),       point("point-2", 13, 5),       line("line-3", 20, 0, 50, 4), line("line-4", 20, 10, 60, 31),
                  line("line-5", 33, -20, 35, -50), circle("circle-6", 80, 0, 6), circle("circle-7", 110, 3, 9), arc("arc-8", 80, 50, 6, 0, 2),
                  ellipse("ellipse-9", 0, 80, 5, 80, 4)};
    const std::vector<std::vector<Ref>> selections{
        {spot("point-1")}, {spot("line-3")}, {spot("point-1"), spot("point-2")}, {spot("point-1"), spot("line-3")}, {spot("line-3"), spot("line-4")},
        {spot("line-3"), spot("circle-6")}, {spot("circle-6"), spot("circle-7")}, {spot("circle-7"), spot("arc-8")}, {spot("point-1"), spot("ellipse-9")},
        {spot("point-1"), spot("circle-6")}, {spot("point-1"), spot("point-2"), spot("line-5")}, {spot("line-3"), spot("line-4"), spot("line-5")},
        {spot("circle-6"), spot("circle-7"), spot("line-5")}, {start("line-3"), end("line-4")}, {}};
    for (const auto &items : selections)
        for (const auto &type : sketch::fits(s, items).fitting) {
            if (type == "construction")
                continue;
            const auto after = ruled(s, type, items);
            EXPECT_FALSE(after.rules.empty()) << type;
            EXPECT_LT(worst_miss(after.sketch), 1e-5) << type;
            const auto again = sketch::fits(after.sketch, items);
            EXPECT_EQ(std::count(again.fitting.begin(), again.fitting.end(), type), type == "lock" && items.empty() ? 1 : 0) << type;
        }
}

// R-SKT-019 TC-2, R-SKT-019.C2, C3
TEST(sketch_rules, the_likeliest_comes_first_and_none_is_repeated) {
    Sketch s;
    const double turn = 4 * std::numbers::pi / 180;
    s.entities = {line("line-1", 0, 0, 30, 0), line("line-2", 0, 20, 80 * std::cos(turn), 20 + 80 * std::sin(turn))};
    const std::vector<Ref> both{spot("line-1"), spot("line-2")};
    EXPECT_EQ(sketch::fits(s, both).fitting.front(), "parallel");
    s = ruled(s, "parallel", both).sketch;
    const auto again = sketch::fits(s, both);
    EXPECT_EQ(std::count(again.fitting.begin(), again.fitting.end(), "parallel"), 0);
    EXPECT_EQ(again.already, std::vector<std::string>{"parallel"});
    EXPECT_EQ(refused(s, "parallel", both).why, "Line 1 and Line 2 are parallel already, so this rule wasn't added");
    // What other rules say together is in force as well.
    const auto box = rectangle(0, 0, 40, 20);
    EXPECT_EQ(sketch::fits(box, {spot("line-1"), spot("line-3")}).already, (std::vector<std::string>{"parallel", "equal"}));
}

// A rule that cannot hold changes nothing, and names those that it fights with.
TEST(sketch_rules, a_clash_says_which_rules_fight) {
    const auto box = rectangle(0, 0, 40, 20);
    auto clash = refused(box, "vertical", {spot("line-3")});
    EXPECT_EQ(clash.why, "Top edge is vertical, but top edge is horizontal");
    EXPECT_EQ(clash.rules, std::vector<std::string>{"c-7"});

    Sketch s;
    s.entities = {line("line-1", 0, 0, 30, 0), line("line-2", 0, 20, 40, 20)};
    rule(s, "length", {spot("line-1")}, 30);
    rule(s, "length", {spot("line-2")}, 40);
    clash = refused(s, "equal", {spot("line-1"), spot("line-2")});
    EXPECT_EQ(clash.why, "Line 1 and Line 2 are equal, but Line 1 is 30.00 mm long and Line 2 is 40.00 mm long");
    EXPECT_EQ(clash.rules, (std::vector<std::string>{"c-1", "c-2"}));
}

// From exactly upright there is a way down, though the solver sees none.
TEST(sketch_rules, an_upright_line_of_a_given_length_can_be_laid_down) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 0, 20), line("line-2", 10, 0, 40, 0)};
    rule(s, "length", {spot("line-1")}, 20);
    const auto level = ruled(s, "horizontal", {spot("line-1")}).sketch;
    EXPECT_LT(worst_miss(level), 1e-6);
    const auto beside = ruled(s, "parallel", {spot("line-1"), spot("line-2")}).sketch;
    EXPECT_LT(worst_miss(beside), 1e-6);
}

// Lock without a selection holds all that can still move, and adds no more than it needs.
TEST(sketch_rules, lock_holds_the_whole_sketch) {
    auto box = rectangle(5, 5, 40, 20);
    const auto locked = ruled(box, "lock", {});
    EXPECT_EQ(sketch::analyse(locked.sketch).state, sketch::State::defined);
    EXPECT_LE(locked.rules.size(), 3u);
    EXPECT_EQ(refused(locked.sketch, "lock", {}).why, "Everything is held in place already");
}

// R-SKT-017.C5, R-SKT-016 TC-2 without the screen, R-SKT-018.C5 and C6
TEST(sketch_rules, remove_and_hide_through_commands) {
    Bench bench;
    EXPECT_EQ(bench.state("top edge"), "free");
    ASSERT_EQ(bench.run("add_rule", R"("type":"lock","items":[{"entity":"line-1","at":"start"}])"), "");
    EXPECT_EQ(bench.state("top edge"), "defined");
    const auto size = bench.named("Right edge is 20 mm long");
    ASSERT_EQ(bench.run("remove_rules", R"("rules":)" + size), "");
    EXPECT_EQ(bench.state("top edge"), "free");
    EXPECT_EQ(bench.state("bottom edge"), "defined");
    ASSERT_EQ(hc_undo(bench.context.get(), nullptr), HC_OK);
    EXPECT_EQ(bench.state("top edge"), "defined");

    const auto level = bench.named("Top edge is horizontal");
    ASSERT_EQ(bench.run("hide_rules", R"("hidden":true,"rules":)" + level), "");
    EXPECT_EQ(bench.state("top edge"), "defined") << "a hidden rule holds all the same";
    const auto hidden = [&] {
        const auto all = bench.rules();
        for (const auto &row : *all.member("rows")->as<json::Array>())
            if (*row.member("text")->as<std::string>() == "Top edge is horizontal")
                return row.member("hidden") != nullptr;
        return false;
    };
    EXPECT_TRUE(hidden());
    const auto written = *bench.read("sketch", R"({"sketch":"sketch-1"})").member("constraints");
    EXPECT_NE(json::write(written).find("\"hidden\":true"), std::string::npos);
    ASSERT_EQ(bench.run("hide_rules", R"("hidden":false,"rules":)" + level), "");
    EXPECT_FALSE(hidden());
    EXPECT_NE(bench.run("remove_rules", R"("rules":["c-99"])"), "");
    EXPECT_NE(bench.run("hide_rules", R"("hidden":true,"rules":["c-99"])"), "");
}

// What the picker shows before it is chosen.
TEST(sketch_rules, a_rule_can_be_seen_before_it_is_added) {
    Bench bench;
    ASSERT_EQ(bench.run("draw_shape", R"("shape":"line","points":[[60,0],[90,8]],"automatic":false)"), "");
    const auto seen = bench.read("sketch_rule", R"({"feature":"sketch-1","type":"horizontal","items":[{"entity":"line-5"}]})");
    ASSERT_TRUE(seen.member("entities"));
    EXPECT_EQ(seen.member("entities")->as<json::Array>()->size(), 1u);
    const auto wrong = bench.read("sketch_rule", R"({"feature":"sketch-1","type":"horizontal","items":[{"entity":"line-2"}]})");
    EXPECT_EQ(*wrong.member("problem")->as<std::string>(), "Right edge is horizontal, but right edge is vertical");
    EXPECT_EQ(wrong.member("rules")->as<json::Array>()->size(), 1u);
    const auto fits = bench.read("sketch_fits", R"({"feature":"sketch-1","items":[{"entity":"line-2"}]})");
    EXPECT_EQ(json::write(*fits.member("already")), R"(["vertical"])");
}

// The list and the choice of rules stay quick in a large sketch.
TEST(sketch_rules, quick_with_200_shapes) {
    const auto s = sketch_200();
    const auto took = [](const auto &work) {
        const auto from = std::chrono::steady_clock::now();
        work();
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
    };
    const double list = timing::best_within(100, [&] { return took([&] { EXPECT_GT(sketch::rows(s, sketch::Names(s), millimetres).size(), 300u); }); });
    const double state = took([&] { sketch::analyse(s); });
    const double choice = timing::best_within(2000, [&] { return took([&] { sketch::fits(s, {spot("line-11"), spot("line-42")}); }); });
    std::printf("200 entities: list %.1f ms, state %.1f ms, choice %.1f ms\n", list, state, choice);
    if (timing::SLOW_BUILD.empty()) {
        EXPECT_LT(list, 100);
        EXPECT_LT(choice, 2000);
    }
}
