// Rules that cannot hold together, the ways out, and rules that the others say already: R-SKT-023 TC-1, TC-2 and TC-4,
// R-SKT-024 TC-1 to TC-3, R-SKT-025 TC-2 and TC-3.
#include "core/sketch/clash.h"
#include "core/sketch/fits.h"
#include "core/sketch/measure.h"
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
#include <memory>
#include <numbers>
#include <set>
#include <string>
#include <thread>
#include <tuple>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "sketch_fixtures.h"
#include "temporary.h"
#include "timing.h"

namespace {

using namespace fixtures;
using Ids = std::vector<std::string>;

// Whole numbers without decimals, as a project with such sizes shows them.
std::string millimetres(double size) {
    auto text = std::to_string(std::lround(size * 100));
    while (text.size() < 3)
        text.insert(text.begin(), '0');
    const auto cents = text.substr(text.size() - 2);
    text.resize(text.size() - 2);
    return text + (cents == "00" ? "" : "." + cents) + " mm";
}

// A rectangle 60 x 40 with an upright construction line from edge to edge, and both halves 30 wide (c-11, c-12).
Sketch halves(double left = 30, double right = 30) {
    Sketch s = rectangle(0, 0, left + right, 40);
    s.entities.push_back(line("line-5", left, 0, left, 40));
    s.entities.back().construction = true;
    rule(s, "on", {start("line-5"), whole("line-1")});
    rule(s, "vertical", {whole("line-5")});
    s.constraints.pop_back();
    rule(s, "on", {end("line-5"), whole("line-3")});
    rule(s, "horizontal_distance", {start("line-1"), start("line-5")}, left);
    rule(s, "horizontal_distance", {start("line-5"), end("line-1")}, right);
    return s;
}

std::string id_of(const Sketch &s, std::size_t from_end) { return s.constraints[s.constraints.size() - 1 - from_end].id; }

sketch::Wish width(double size) { return {.type = "length", .items = {whole("line-1")}, .value = size}; }

sketch::Clash clash(const Sketch &s, const sketch::Wish &wish) {
    auto made = sketch::add_rule(s, wish, millimetres);
    EXPECT_TRUE(std::holds_alternative<sketch::Clash>(made));
    return std::holds_alternative<sketch::Clash>(made) ? std::get<sketch::Clash>(std::move(made)) : sketch::Clash{};
}

sketch::Ruled ruled(const Sketch &s, const sketch::Wish &wish) {
    auto made = sketch::add_rule(s, wish, millimetres);
    if (const auto *no = std::get_if<sketch::Clash>(&made))
        ADD_FAILURE() << no->why;
    return std::holds_alternative<sketch::Ruled>(made) ? std::get<sketch::Ruled>(std::move(made)) : sketch::Ruled{};
}

const Constraint &rule_of(const Sketch &s, const std::string &id) {
    const auto found = std::find_if(s.constraints.begin(), s.constraints.end(), [&](const Constraint &one) { return one.id == id; });
    EXPECT_NE(found, s.constraints.end()) << id;
    return found == s.constraints.end() ? s.constraints.front() : *found;
}

bool sizes(const Sketch &s, const Ref &from, const Ref &to) {
    return std::any_of(s.constraints.begin(), s.constraints.end(), [&](const Constraint &one) { return one.value && one.refs == std::vector<Ref>{from, to}; });
}

double wide(const Sketch &s, const std::string &id = "line-1") { return std::abs(s.find(id)->numbers[2] - s.find(id)->numbers[0]); }

std::set<std::string> set_of(const Ids &ids) { return {ids.begin(), ids.end()}; }

std::vector<std::string> removed(const sketch::Clash &clash) {
    std::vector<std::string> out;
    for (const auto &way : clash.ways)
        out.push_back(way.text);
    return out;
}

// None of the rules can be left out of the set, and the whole set is too much.
void expect_least(const Sketch &s, const sketch::Wish &wish, const sketch::Clash &clash) {
    for (const auto &way : clash.ways) {
        auto other = wish;
        other.remove = way.rules;
        const auto after = ruled(s, other).sketch;
        EXPECT_EQ(sketch::solve(after).status, sketch::Status::solved);
        EXPECT_LT(worst_miss(after), 1e-6);
    }
}

} // namespace

// R-SKT-023 TC-1
TEST(sketch_clash, names_the_two_halves_and_nothing_else) {
    auto s = halves();
    const auto left = id_of(s, 1), right = id_of(s, 0);
    for (int i = 0; i < 5; ++i) { // ten rules that have nothing to do with it
        const auto a = "line-" + std::to_string(10 + 2 * i), b = "line-" + std::to_string(11 + 2 * i);
        s.entities.insert(s.entities.end(), {line(a, 100, 10.0 * i, 120, 10.0 * i), line(b, 130, 10.0 * i, 130, 10.0 * i + 5)});
        rule(s, "horizontal", {whole(a)});
        rule(s, "vertical", {whole(b)});
    }
    const auto found = clash(s, width(50));
    EXPECT_EQ(found.why, "Width is 50, but the two halves are 30 + 30 = 60");
    EXPECT_EQ(set_of(found.rules), (std::set<std::string>{left, right}));
    EXPECT_EQ(removed(found), (std::vector<std::string>{"right half is 30", "left half is 30"}));
    EXPECT_EQ(found.keep_new, "50");
    EXPECT_EQ(found.keep_old, "60");
    std::vector<std::string> named;
    for (const auto &piece : found.said)
        if (!piece.rules.empty())
            named.push_back(piece.text + "=" + piece.rules[0]);
    EXPECT_EQ(named, (std::vector<std::string>{"30=" + left, "30=" + right}));
    expect_least(s, width(50), found);
}

// R-SKT-023.C3 where the parts are not halves
TEST(sketch_clash, names_the_parts_of_a_chain) {
    EXPECT_EQ(clash(halves(25, 35), width(50)).why, "Width is 50, but the two parts are 25 + 35 = 60");
    EXPECT_EQ(removed(clash(halves(25, 35), width(50))), (std::vector<std::string>{"right part is 35", "left part is 25"}));
    // The whole first, and then a part that has no room.
    auto s = halves();
    s.constraints.pop_back();
    rule(s, "length", {whole("line-1")}, 60);
    const auto part = clash(s, {.type = "horizontal_distance", .items = {start("line-5"), end("line-1")}, .value = 40});
    EXPECT_EQ(part.rules.size(), 2u);
    EXPECT_EQ(part.ways.size(), 2u);
    EXPECT_EQ(part.keep_new, "40");
    // Three above each other, the first dimension named last.
    Sketch up;
    up.entities = {point("point-1", 0, 0), point("point-2", 0, 10), point("point-3", 0, 30), point("point-4", 0, 60)};
    rule(up, "vertical_distance", {whole("point-3"), whole("point-4")}, 30);
    rule(up, "vertical_distance", {whole("point-1"), whole("point-2")}, 10);
    rule(up, "vertical_distance", {whole("point-2"), whole("point-3")}, 20);
    const auto three = clash(up, {.type = "vertical_distance", .items = {whole("point-1"), whole("point-4")}, .value = 70});
    EXPECT_EQ(three.why, "Height is 70, but the 3 parts are 10 + 20 + 30 = 60");
    EXPECT_EQ(removed(three), (std::vector<std::string>{"middle part is 20", "lower part is 10", "upper part is 30"}));
}

// R-SKT-023 TC-2
TEST(sketch_clash, names_the_rules_that_hold_each_other) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 0, 20), line("line-2", 5, 0, 30, 0)};
    rule(s, "horizontal", {whole("line-2")});
    rule(s, "perpendicular", {whole("line-1"), whole("line-2")});
    const sketch::Wish wish{.type = "horizontal", .items = {whole("line-1")}};
    const auto found = clash(s, wish);
    EXPECT_EQ(found.why, "Line 1 is horizontal, but Line 1 and Line 2 are perpendicular and Line 2 is horizontal");
    EXPECT_EQ(set_of(found.rules), (std::set<std::string>{"c-1", "c-2"}));
    EXPECT_TRUE(found.keep_new.empty()); // no dimension
    expect_least(s, wish, found);
}

// A rule that fights in two places needs two others gone, and the button names both.
TEST(sketch_clash, a_way_out_may_take_more_than_one_rule) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 20, 0), line("line-2", 0, 5, 0, 30), line("line-3", 5, 5, 5, 30)};
    rule(s, "horizontal", {whole("line-1")});
    rule(s, "horizontal", {whole("line-1")}); // the same once more, as a file may have it
    const sketch::Wish wish{.type = "vertical", .items = {whole("line-1")}};
    const auto found = clash(s, wish);
    ASSERT_EQ(found.ways.size(), 1u);
    EXPECT_EQ(found.ways[0].rules.size(), 2u);
    EXPECT_EQ(found.ways[0].text, "Line 1 is horizontal and Line 1 is horizontal");
}

// Equal lines stand in one line of the list, and go as one.
TEST(sketch_clash, rules_of_one_line_of_the_list_go_together) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 30, 0), line("line-2", 0, 5, 30, 5), line("line-3", 0, 9, 30, 9)};
    rule(s, "equal", {whole("line-1"), whole("line-2")});
    rule(s, "equal", {whole("line-2"), whole("line-3")});
    rule(s, "length", {whole("line-1")}, 30);
    const auto found = clash(s, {.type = "length", .items = {whole("line-3")}, .value = 40});
    ASSERT_EQ(found.ways.size(), 2u);
    EXPECT_EQ(found.ways[0].rules, (Ids{"c-3"}));
    EXPECT_EQ(set_of(found.ways[1].rules), (std::set<std::string>{"c-1", "c-2"}));
    EXPECT_EQ(found.ways[1].text, "Line 1, Line 2 and Line 3 are equal");
}

// R-SKT-024 TC-1
TEST(sketch_clash, keep_new_takes_one_rule_out) {
    const auto s = halves();
    const auto found = clash(s, width(50));
    ASSERT_EQ(found.ways.size(), 2u);
    auto wish = width(50);
    wish.remove = found.ways[0].rules;
    auto after = ruled(s, wish).sketch;
    EXPECT_FALSE(sizes(after, start("line-5"), end("line-1")));
    EXPECT_NEAR(wide(after), 50, 1e-6);
    EXPECT_NEAR(after.find("line-5")->numbers[0] - after.find("line-1")->numbers[0], 30, 1e-6);
    wish.remove = found.ways[1].rules;
    after = ruled(s, wish).sketch;
    EXPECT_FALSE(sizes(after, start("line-1"), start("line-5")));
    EXPECT_NEAR(after.find("line-1")->numbers[2] - after.find("line-5")->numbers[0], 30, 1e-6);
    EXPECT_NEAR(wide(found.ways[0].sketch), 50, 1e-6); // what is shown while the button is hovered
}

// A dimension that changes: it keeps its ID and its place, and its former size is named.
TEST(sketch_clash, another_size_for_a_dimension) {
    Sketch s = rectangle(0, 0, 60, 40);
    rule(s, "length", {whole("line-1")}, 60);
    const auto id = s.constraints.back().id;
    rule(s, "length", {whole("line-2")}, 40);
    const auto after = ruled(s, {.type = {}, .items = {}, .value = 50, .rule = id});
    EXPECT_EQ(after.sketch.constraints[8].id, id);
    EXPECT_NEAR(wide(after.sketch), 50, 1e-6);
    rule(s, "length", {whole("line-3")}, 60);
    const auto found = clash(s, {.type = {}, .items = {}, .value = 50, .rule = id});
    EXPECT_EQ(found.why, "Bottom edge is 50 mm long, but top edge is 60 mm long");
    EXPECT_EQ(found.keep_old, "60");
    // To the other side of where it is measured from: the size says how far.
    Sketch two;
    two.entities = {point("point-1", 0, 0), point("point-2", -20, 5)};
    rule(two, "horizontal_distance", {whole("point-1"), whole("point-2")}, -20);
    EXPECT_NEAR(ruled(two, {.type = {}, .items = {}, .value = 30, .rule = "c-1"}).sketch.constraints[0].value.value(), -30, 1e-9);
}

// R-SKT-024 TC-3
TEST(sketch_clash, a_reference_shows_and_holds_nothing) {
    auto s = halves();
    const auto left = id_of(s, 1);
    auto wish = width(50);
    wish.measure = true;
    wish.value.reset();
    const auto with = ruled(s, wish);
    ASSERT_EQ(with.rules.size(), 1u);
    const auto shown = [&](const Sketch &sketch) {
        for (const auto &row : sketch::rows(sketch, sketch::Names(sketch), millimetres))
            if (row.rules == with.rules)
                return row.size;
        return std::string("missing");
    };
    EXPECT_EQ(shown(with.sketch), "(60 mm)");
    EXPECT_EQ(sketch::analyse(with.sketch).freedoms, sketch::analyse(s).freedoms);
    const auto after = ruled(with.sketch, {.type = {}, .items = {}, .value = 35, .rule = left});
    EXPECT_EQ(shown(after.sketch), "(65 mm)");
    EXPECT_NEAR(wide(after.sketch), 65, 1e-6);
}

// What each dimension measures is what it holds when it is enforced.
TEST(sketch_clash, measures_every_kind_of_size) {
    Sketch s;
    s.entities = {line("line-1", 1, 2, 5, 5), point("point-2", -3, 7), circle("circle-3", 20, 5, 4), arc("arc-4", 40, 5, 3, 0.2, 1.9),
                  ellipse("ellipse-5", 0, 40, 5, 43, 4), line("line-6", 10, 20, 4, 31), arc("arc-7", 60, 8, 5, 0.2, 1.9)};
    const std::vector<std::pair<std::string, std::vector<Ref>>> all{
        {"length", {whole("line-1")}}, {"horizontal_distance", {whole("line-6")}}, {"vertical_distance", {whole("line-1")}},
        {"horizontal_distance", {whole("point-2")}}, {"vertical_distance", {start("line-1"), whole("point-2")}},
        {"distance", {start("line-1"), whole("point-2")}}, {"distance", {whole("point-2"), whole("line-1")}}, {"distance", {whole("circle-3"), whole("point-2")}},
        {"radius", {whole("arc-4")}}, {"diameter", {whole("circle-3")}}, {"angle", {whole("line-1"), whole("line-6")}}, {"angle", {whole("line-6")}},
        {"angle", {whole("point-2"), end("line-1")}}, {"angle", {whole("ellipse-5")}}, {"overall_length", {whole("arc-4"), whole("arc-7")}},
        {"major_diameter", {whole("ellipse-5")}}, {"minor_diameter", {whole("ellipse-5")}},
        {"turning_diameter", {whole("point-2"), whole("line-1")}}};
    for (const auto &[type, refs] : all) {
        auto with = s;
        rule(with, type, refs, 1);
        ASSERT_FALSE(sketch::problem(with)) << type << *sketch::problem(with);
        with.constraints[0].driving = false;
        sketch::measure(with);
        with.constraints[0].driving = true;
        const auto solved = sketch::solve(with);
        ASSERT_EQ(solved.status, sketch::Status::solved) << type;
        for (std::size_t i = 0; i < s.entities.size(); ++i)
            for (std::size_t k = 0; k < s.entities[i].numbers.size(); ++k)
                EXPECT_NEAR(solved.sketch.entities[i].numbers[k], s.entities[i].numbers[k], 1e-7) << type << " moves " << s.entities[i].id;
    }
}

// R-SKT-025 TC-2
TEST(sketch_clash, what_follows_from_others_is_not_added) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 20, 0), line("line-2", 0, 5, 20, 5), line("line-3", 30, 0, 30, 20)};
    rule(s, "parallel", {whole("line-1"), whole("line-2")});
    rule(s, "perpendicular", {whole("line-2"), whole("line-3")});
    const auto found = clash(s, {.type = "perpendicular", .items = {whole("line-1"), whole("line-3")}});
    EXPECT_EQ(found.why, "Line 1 and Line 3 are perpendicular already, so this rule wasn't added");
    EXPECT_TRUE(found.rules.empty());
}

// R-SKT-025 TC-3: the side of a box 6 in deep, 1 1/2 in high at the front, with a top that rises by 30 degrees.
TEST(sketch_clash, a_size_that_follows_only_measures) {
    const double inch = 25.4, rise = 6 * std::tan(std::numbers::pi / 6);
    Sketch s;
    s.entities = {line("line-1", 0, 0, 6 * inch, 0), line("line-2", 6 * inch, 0, 6 * inch, (1.5 + rise) * inch),
                  line("line-3", 6 * inch, (1.5 + rise) * inch, 0, 1.5 * inch), line("line-4", 0, 1.5 * inch, 0, 0)};
    for (int i = 1; i <= 4; ++i)
        rule(s, "coincident", {end("line-" + std::to_string(i)), start("line-" + std::to_string(i % 4 + 1))});
    hold(s, start("line-1"));
    rule(s, "horizontal", {whole("line-1")});
    rule(s, "vertical", {whole("line-2")});
    rule(s, "vertical", {whole("line-4")});
    rule(s, "length", {whole("line-1")}, 6 * inch);
    rule(s, "length", {whole("line-4")}, 1.5 * inch);
    rule(s, "angle", {whole("line-3")}, std::numbers::pi / 6 - std::numbers::pi);
    ASSERT_EQ(sketch::analyse(s).state, sketch::State::defined);
    const auto with = ruled(s, {.type = "length", .items = {whole("line-2")}});
    ASSERT_EQ(with.rules.size(), 1u);
    const auto &rear = rule_of(with.sketch, with.rules[0]);
    EXPECT_FALSE(rear.driving);
    EXPECT_NEAR(*rear.value / inch, 4.96, 0.005);
    // Where it does not follow, it holds.
    s.constraints.pop_back();
    EXPECT_TRUE(rule_of(ruled(s, {.type = "length", .items = {whole("line-2")}}).sketch, "c-11").driving);
}

namespace {

// The halves as a document.
struct Project {
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};

    Project() {
        hc_execute(context.get(), commands::part("Plate").c_str(), nullptr);
        auto params = sketch::to_json(halves());
        params.insert_or_assign("part", json::Value{std::string("part-1")});
        EXPECT_EQ(send("add_sketch", json::write(json::Value{params})), "");
    }
    std::string send(const std::string &type, const std::string &args) {
        return hc_execute(context.get(), commands::make(type, args).c_str(), nullptr) == HC_OK ? "" : hc_last_error();
    }
    json::Value read(const std::string &view, const std::string &args) {
        const char *text = nullptr;
        EXPECT_EQ(hc_query(context.get(), view.c_str(), args.c_str(), &text), HC_OK) << hc_last_error();
        auto value = json::parse(text).value();
        const auto wrong = schema::check(value, *schema::definition("view:" + view));
        EXPECT_FALSE(wrong) << *wrong;
        return value;
    }
    std::string sketch() { return json::write(read("sketch", R"({"sketch":"sketch-1"})")); }
};

const std::string WIDTH = R"({"feature":"sketch-1","type":"length","items":[{"entity":"line-1"}],"value":50)";

} // namespace

// R-SKT-023 TC-1 and TC-4, R-SKT-024 TC-1, TC-2 and C7, through the C interface.
TEST(sketch_clash, through_commands) {
    Project project;
    const auto before = project.sketch();
    EXPECT_EQ(project.send("add_rule", WIDTH + "}"), "Width is 50, but the two halves are 30 + 30 = 60");
    const auto card = project.read("sketch_clash", WIDTH + "}");
    EXPECT_EQ(project.sketch(), before);
    const auto text = [&](const char *name) { return card.member(name) ? *card.member(name)->as<std::string>() : std::string(); };
    EXPECT_EQ(text("old"), "Keep 60");
    EXPECT_EQ(text("measure"), "Show (60), don't enforce it");
    EXPECT_EQ(*card.member("added")->member("text")->as<std::string>(), "Bottom edge is 50 mm long");
    EXPECT_EQ(*card.member("added")->member("size")->as<std::string>(), "50 mm");
    EXPECT_FALSE(card.member("added")->member("items")->as<json::Array>()->empty());
    ASSERT_EQ(card.member("ways")->as<json::Array>()->size(), 1u); // the others are looked for beside the window
    EXPECT_TRUE(card.member("more"));
    const auto all = project.read("sketch_clash_ways", WIDTH + "}");
    EXPECT_FALSE(all.member("more"));
    const auto &ways = *all.member("ways")->as<json::Array>();
    ASSERT_EQ(ways.size(), 2u);
    EXPECT_EQ(json::write(ways[0]), json::write((*card.member("ways")->as<json::Array>())[0]));
    EXPECT_EQ(*ways[0].member("text")->as<std::string>(), "Keep 50 · removes: right half is 30");
    EXPECT_FALSE(ways[0].member("entities")->as<json::Array>()->empty());

    // A file that is written meanwhile knows nothing of it.
    const Temporary files;
    ASSERT_EQ(hc_save(project.context.get(), files.path("plate.hackcad").c_str()), HC_OK) << hc_last_error();
    Project reopened;
    ASSERT_EQ(hc_open(reopened.context.get(), files.path("plate.hackcad").c_str()), HC_OK) << hc_last_error();
    EXPECT_EQ(reopened.sketch(), before);

    const auto chosen = WIDTH + R"(,"remove":)" + json::write(*ways[0].member("rules")) + "}";
    ASSERT_EQ(project.send("add_rule", chosen), "");
    EXPECT_NE(project.sketch(), before);
    ASSERT_EQ(hc_undo(project.context.get(), nullptr), HC_OK);
    EXPECT_EQ(project.sketch(), before);

    ASSERT_EQ(project.send("add_rule", WIDTH + R"(,"measure":true})"), "");
    ASSERT_EQ(hc_undo(project.context.get(), nullptr), HC_OK);
    EXPECT_EQ(project.sketch(), before);
}

// R-SKT-023 TC-7: the ways are read beside the window, on a copy of the document taken when they were asked for, and the reading
// stops when it is not wanted any more.
TEST(sketch_clash, ways_read_apart) {
    Project project;
    const auto all = json::write(project.read("sketch_clash_ways", WIDTH + "}"));
    hc_apart *apart = nullptr;
    ASSERT_EQ(hc_query_apart(project.context.get(), "sketch_clash_ways", (WIDTH + "}").c_str(), &apart), HC_OK) << hc_last_error();
    const std::unique_ptr<hc_apart, decltype(&hc_free_apart)> owned(apart, &hc_free_apart);
    ASSERT_EQ(project.send("add_rule", WIDTH + R"(,"measure":true})"), ""); // the document changes meanwhile; the copy does not
    const char *text = nullptr;
    std::thread([&] { EXPECT_EQ(hc_read_apart(apart, nullptr, nullptr, &text), HC_OK) << hc_last_error(); }).join();
    ASSERT_TRUE(text);
    EXPECT_EQ(text, all);

    const auto always = [](void *) { return 1; };
    EXPECT_EQ(hc_read_apart(apart, always, nullptr, &text), HC_STOPPED);
    EXPECT_FALSE(text);

    hc_apart *none = nullptr;
    EXPECT_EQ(hc_query_apart(project.context.get(), "sketch_rules", R"({"sketch":"sketch-1"})", &none), HC_NOT_FOUND);
    EXPECT_FALSE(none);
    EXPECT_EQ(hc_query_apart(project.context.get(), "sketch_clash", "{}", &none), HC_BAD_ARGUMENT);
    ASSERT_EQ(hc_query_apart(project.context.get(), "sketch_clash", (WIDTH + "}").c_str(), &none), HC_OK);
    project.context.reset(); // it outlives its context
    EXPECT_EQ(hc_read_apart(none, nullptr, nullptr, &text), HC_OK);
    EXPECT_NE(std::string(text).find(R"("more":true)"), std::string::npos);
    hc_free_apart(none);
}

// R-SKT-023 TC-2 and R-SKT-024 TC-5: no size to show. And the two answers that are no clash.
TEST(sketch_clash, what_the_view_says_without_a_size) {
    Project project;
    const auto level = project.read("sketch_clash", R"({"feature":"sketch-1","type":"horizontal","items":[{"entity":"line-2"}]})");
    EXPECT_EQ(json::write(*level.member("old")), R"("Keep the drawing as it is")");
    EXPECT_FALSE(level.member("measure"));
    EXPECT_EQ(*(*level.member("ways")->as<json::Array>())[0].member("text")->as<std::string>(), "Keep the new rule · removes: left edge is vertical and right edge is vertical");
    EXPECT_TRUE(project.read("sketch_clash", R"({"feature":"sketch-1","type":"length","items":[{"entity":"line-2"}],"value":50})").as<json::Object>()->empty());
    const auto known = project.read("sketch_clash", R"({"feature":"sketch-1","type":"vertical","items":[{"entity":"line-2"}]})");
    EXPECT_EQ(*known.member("problem")->as<std::string>(), "Right edge is vertical already, so this rule wasn't added");
}

// Projected edges never move, so what is drawn between them fights with the joints that hold it there (R-SKT-026).
TEST(sketch_clash, projected_edges_stay_where_they_are) {
    Sketch s;
    for (const auto &[id, x, high] : {std::tuple("line-1", 0.0, 40.0), std::tuple("line-2", 60.0, 30.0)}) {
        s.entities.push_back(line(id, x, 0, x, high));
        s.entities.back().reference = true;
        s.entities.back().source = sketch::Source{.feature = "extrude-1", .path = id, .part = "Part 1"};
    }
    s.entities.push_back(line("line-3", 0, 20, 60, 20)); // from edge to edge
    s.entities.push_back(line("line-4", 0, 40, 60, 30)); // from corner to corner
    rule(s, "on", {start("line-3"), whole("line-1")});
    rule(s, "on", {end("line-3"), whole("line-2")});
    rule(s, "horizontal", {whole("line-3")});
    rule(s, "coincident", {start("line-4"), end("line-1")});
    rule(s, "coincident", {end("line-4"), end("line-2")});
    const auto expect_still = [&](const Sketch &after) {
        for (const char *id : {"line-1", "line-2"})
            EXPECT_EQ(after.find(id)->numbers, s.find(id)->numbers);
    };

    const sketch::Wish size{.type = "length", .items = {whole("line-3")}, .value = 50}, level{.type = "horizontal", .items = {whole("line-4")}};
    const char *on_both = "Line 1 is 50 mm long, but the start of Line 1 is on projected edge 1 of Part 1 and the end of Line 1 is on projected edge 2 of Part 1";
    const char *joined = "Line 2 is horizontal, but Line 2 and projected edge 1 of Part 1 are joined and Line 2 and projected edge 2 of Part 1 are joined";
    for (const auto &[wish, why, rules] : {std::tuple(size, on_both, Ids{"c-1", "c-2"}), std::tuple(level, joined, Ids{"c-4", "c-5"})}) {
        const auto found = clash(s, wish);
        EXPECT_EQ(found.why, why);
        EXPECT_EQ(set_of(found.rules), set_of(rules));
        EXPECT_EQ(found.ways.size(), 2u);
        expect_least(s, wish, found);
        for (const auto &way : found.ways)
            expect_still(way.sketch);
    }
    // Nothing can be asked of the two edges themselves.
    EXPECT_TRUE(clash(s, {.type = "horizontal_distance", .items = {start("line-1"), start("line-2")}, .value = 50}).ways.empty());

    // The equations alone blame the same, and also a rule between the edges that a source which moved has broken.
    auto with = s;
    rule(with, "length", {whole("line-3")}, 50);
    EXPECT_EQ(set_of(sketch::contradicting(with)), (std::set<std::string>{"c-1", "c-2", "c-6"}));
    rule(s, "horizontal_distance", {start("line-1"), start("line-2")}, 60);
    EXPECT_EQ(sketch::contradicting(s), Ids{});
    s.constraints.back().value = 55;
    EXPECT_EQ(sketch::contradicting(s), Ids{"c-6"});
}

// The same far apart in a large sketch, where only the rules that the equations blame are solved thoroughly.
TEST(sketch_clash, projected_edges_far_apart) {
    auto s = sketch::solve(sketch_200()).sketch;
    for (auto &entity : s.entities)
        entity.reference = entity.id == "line-1" || entity.id == "line-121";
    const sketch::Wish wish{.type = "vertical_distance", .items = {start("line-61"), start("line-121")}, .value = 5};
    sketch::effort() = {};
    const auto found = clash(s, wish);
    EXPECT_LE(sketch::effort().largest, sketch::LARGE);
    EXPECT_FALSE(found.rules.empty());
    EXPECT_FALSE(found.ways.empty());
    expect_least(s, wish, found);
    for (const auto &way : found.ways)
        for (const char *id : {"line-1", "line-121"})
            EXPECT_EQ(way.sketch.find(id)->numbers, s.find(id)->numbers);
}

// The card comes at once in a large sketch (UXR-SKETCH-003), however far apart the rules are that fight.
TEST(sketch_clash, quick_with_200_shapes) {
    auto s = sketch_200();
    const auto timed = [&](const char *what, std::size_t most, const sketch::Wish &wish) {
        sketch::Clash found;
        const double took = timing::best_within(1000, [&] {
            sketch::effort() = {};
            const auto from = std::chrono::steady_clock::now();
            found = clash(s, wish);
            return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
        });
        const auto effort = sketch::effort();
        std::printf("200 entities, %s: %.1f ms, %zu solves, the largest thorough one of %zu entities, %zu rules: %s\n", what, took, effort.solves, effort.largest,
                    found.rules.size(), found.why.c_str());
        EXPECT_FALSE(found.ways.empty());
        // The same on every machine: how often it solves, and that no thorough solve, which takes the cube of its size, is of the whole sketch.
        EXPECT_LE(effort.solves, most);
        EXPECT_LE(effort.largest, sketch::LARGE);
        if (timing::SLOW_BUILD.empty()) {
            EXPECT_LT(took, 1000);
        }
    };
    const auto sized = std::find_if(s.constraints.begin(), s.constraints.end(), [](const Constraint &one) { return one.type == "length"; });
    ASSERT_NE(sized, s.constraints.end());
    timed("a size beside it", 25, {.type = "length", .items = sized->refs, .value = *sized->value + 5});
    const auto level = std::find_if(s.constraints.begin(), s.constraints.end(), [](const Constraint &one) { return one.type == "horizontal" && one.refs.size() == 1; });
    ASSERT_NE(level, s.constraints.end());
    timed("a rule beside it", 130, {.type = "vertical", .items = level->refs});
    timed("through half of it", 170, {.type = "vertical_distance", .items = {start("line-1"), start("line-121")}, .value = 5});
}
