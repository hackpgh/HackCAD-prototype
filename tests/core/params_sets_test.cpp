// Sets of parameters that go from one project to another (R-PRM-011).
#include "core/json.h"
#include "core/params/names.h"
#include "params_fixtures.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

using namespace params_fixtures;
namespace params = core::params;

namespace {

// The text of some parameters of a project; with `why`, the reason that there is none.
std::string copy(const core::Session &session, const std::vector<std::string> &ids, const std::string &name = "Gridfinity",
                 std::string *why = nullptr) {
    json::Array list;
    for (const auto &id : ids)
        list.push_back({id});
    const auto result = view(session, "parameter_set", {json::Object{{"parameters", {std::move(list)}}, {"name", {name}}}});
    if (why)
        *why = text(result, "problem");
    else
        EXPECT_EQ(text(result, "problem"), "");
    return text(result, "text");
}

json::Value args(const std::string &set, const std::string &choices = "{}") {
    return {json::Object{{"text", {set}}, {"choices", *json::parse(choices)}}};
}

std::string paste(const std::string &set, const std::string &choices = "{}") {
    return commands::make("paste_parameters", json::write(args(set, choices)));
}

std::string id(const core::Session &session, const std::string &name) { return id_of(session.document(), name); }
double worth_of(const core::Session &session, const std::string &name) { return value(session.document(), name); }

} // namespace

// R-PRM-011 TC-1
TEST(params_sets, a_group_goes_to_another_project_in_one_step) {
    core::Session a, b;
    run(a, add("grid", "42", "length", "Gridfinity"));
    run(a, add("height_unit", "7", "length", "Gridfinity"));
    const auto before = core::write(*b.document().snapshot());
    run(b, paste(copy(a, {id(a, "grid"), id(a, "height_unit")})));
    EXPECT_EQ(named(b.document(), "grid").group, "Gridfinity");
    run(a, edit(id(a, "grid"), "50"));
    EXPECT_EQ(worth_of(b, "grid"), 42);
    EXPECT_EQ(worth_of(b, "height_unit"), 7);
    ASSERT_TRUE(b.undo());
    EXPECT_EQ(core::write(*b.document().snapshot()), before);
    EXPECT_FALSE(b.undo());
}

// R-PRM-011 TC-2
TEST(params_sets, what_a_formula_needs_comes_as_a_value) {
    core::Session a, b;
    run(a, add("wall", "1.2", "length"));
    run(a, add("grid", "42", "length"));
    run(a, add("inner", "grid - 2 * wall", "length"));
    const auto set = copy(a, {id(a, "grid"), id(a, "inner")});
    const auto seen = view(b, "parameter_paste", args(set));
    const auto &added = *seen.member("added")->as<json::Array>();
    ASSERT_EQ(added.size(), 1u);
    EXPECT_EQ(text(added[0], "name"), "wall");
    EXPECT_EQ(text(added[0], "shown"), "1.2 mm");
    run(b, paste(set));
    EXPECT_EQ(named(b.document(), "wall").formula, "1.2");
    EXPECT_DOUBLE_EQ(worth_of(b, "inner"), 39.6);

    // A project that has the name uses its own, and is told so.
    core::Session c;
    run(c, add("Wall", "2", "length"));
    const auto other = view(c, "parameter_paste", args(set));
    EXPECT_TRUE(other.member("added")->as<json::Array>()->empty());
    EXPECT_EQ(*other.member("used")->as<json::Array>()->front().as<std::string>(), "Wall");
    run(c, paste(set));
    EXPECT_EQ(named(c.document(), "inner").formula, "grid - 2 * Wall");
    EXPECT_EQ(worth_of(c, "inner"), 38);
}

// R-PRM-011 TC-3, without the window
TEST(params_sets, a_clash_is_decided_by_the_member) {
    core::Session a;
    run(a, add("grid", "42", "length"));
    run(a, add("cell", "grid * 2", "length"));
    const auto set = copy(a, {id(a, "grid"), id(a, "cell")});
    const auto target = [] {
        auto session = std::make_unique<core::Session>();
        run(*session, add("grid", "25", "length", "Mine"));
        return session;
    };
    const auto keep = target(), theirs = target(), renamed = target();
    const auto seen = view(*keep, "parameter_paste", args(set));
    const auto &row = seen.member("rows")->as<json::Array>()->front();
    EXPECT_EQ(text(row, "state"), "clash");
    EXPECT_EQ(text(row, "mine"), "25 mm");
    EXPECT_EQ(text(row, "shown"), "42 mm");
    EXPECT_EQ(text(row, "suggestion"), "grid_2");

    run(*keep, paste(set)); // without a choice nothing is overwritten
    EXPECT_EQ(worth_of(*keep, "grid"), 25);
    EXPECT_EQ(worth_of(*keep, "cell"), 50);

    const auto own = id(*theirs, "grid");
    run(*theirs, paste(set, R"({"grid":{"take":"theirs"}})"));
    EXPECT_EQ(worth_of(*theirs, "grid"), 42);
    EXPECT_EQ(worth_of(*theirs, "cell"), 84);
    EXPECT_EQ(id(*theirs, "grid"), own);
    EXPECT_EQ(named(theirs->document(), "grid").group, "Mine");

    run(*renamed, paste(set, R"({"grid":{"take":"new"}})"));
    EXPECT_EQ(worth_of(*renamed, "grid"), 25);
    EXPECT_EQ(worth_of(*renamed, "grid_2"), 42);
    EXPECT_EQ(named(renamed->document(), "cell").formula, "grid_2 * 2");
    EXPECT_EQ(worth_of(*renamed, "cell"), 84);

    // Again: grid clashes as before, the others are there with the same value.
    EXPECT_EQ(refusal(*keep, paste(set)), "There is nothing to add, because you keep all of yours");
    EXPECT_EQ(refusal(*theirs, paste(set)), "You already have all of these");
    EXPECT_EQ(refusal(*target(), paste(set, R"({"grid":{"take":"new","name":"grid"}})")), "There is already a parameter called grid");
    EXPECT_EQ(refusal(*target(), paste(set, R"({"grid":{"take":"new","name":"cell"}})")), "Two parameters would be called cell");
    EXPECT_FALSE(refusal(*target(), paste(set, R"({"grid":{"take":"new","name":"2 grids"}})")).empty());
}

// R-PRM-011 TC-4
TEST(params_sets, other_text_changes_nothing) {
    core::Session a, b;
    run(a, add("grid", "42", "length"));
    const auto set = copy(a, {id(a, "grid")});
    run(b, add("wall", "2", "length"));
    const auto before = core::write(*b.document().snapshot());
    for (const auto &text : std::vector<std::string>{"hello", "", "{}", "[]", set.substr(0, set.size() / 2),
                                                     R"({"hackcadParameters":2,"name":"x","needs":[],"parameters":[]})"}) {
        EXPECT_EQ(refusal(b, paste(text)), "This isn't a set of parameters") << text;
        EXPECT_EQ(params_fixtures::text(view(b, "parameter_paste", args(text)), "problem"), "This isn't a set of parameters");
    }
    EXPECT_EQ(core::write(*b.document().snapshot()), before);
}

// A set means the same length in a project with other units.
TEST(params_sets, units_are_kept) {
    core::Session a, b;
    run(a, commands::make("set_units", R"({"units":"in_fractions"})"));
    run(a, add("slot", "3", "length"));
    run(a, add("slip", "0.5", "length"));
    run(a, add("half", "slot / 2 + slip", "length"));
    run(b, paste(copy(a, {id(a, "slot"), id(a, "half")})));
    EXPECT_DOUBLE_EQ(worth_of(b, "slot"), 76.2);
    EXPECT_DOUBLE_EQ(worth_of(b, "slip"), 12.7);
    EXPECT_DOUBLE_EQ(worth_of(b, "half"), 2 * 25.4);
}

// Values that only the first project has are written into the formulas.
TEST(params_sets, values_from_outside_are_written_out) {
    core::Session a, b;
    run(a, commands::make("set_printer", R"({"printer":{"id":"P1","name":"P1","values":{"slip":0.2}}})"));
    run(a, add("fit_w", "20 + printer.slip", "length"));
    const auto set = copy(a, {id(a, "fit_w")});
    EXPECT_EQ(view(b, "parameter_paste", args(set)).member("writtenOut")->as<json::Array>()->size(), 1u);
    run(b, paste(set));
    EXPECT_DOUBLE_EQ(worth_of(b, "fit_w"), 20.2);
    core::Session c; // this one has a printer
    run(c, commands::make("set_printer", R"({"printer":{"id":"P2","name":"P2","values":{"slip":0.3}}})"));
    run(c, paste(set));
    EXPECT_DOUBLE_EQ(worth_of(c, "fit_w"), 20.3);
}

// Theirs never takes a value away from what is there, and makes no loop.
TEST(params_sets, theirs_is_refused_when_it_breaks_something) {
    core::Session a, b;
    run(a, add("a", "1", "length"));
    run(a, add("b", "a * 2", "length"));
    run(b, add("b", "5", "length"));
    run(b, add("a", "b + 1", "length"));
    const auto before = core::write(*b.document().snapshot());
    const auto set = copy(a, {id(a, "b")});
    EXPECT_NE(refusal(b, paste(set, R"({"b":{"take":"theirs"}})")), "");
    EXPECT_EQ(core::write(*b.document().snapshot()), before);
}

// Two that share a name in different scopes do not fit into one set.
TEST(params_sets, one_name_means_one_thing_in_a_set) {
    core::Session a;
    run(a, commands::part("Back"));
    run(a, add("wall", "2", "length"));
    run(a, add_to("part-1", "wall", "3 mm"));
    run(a, add_to("part-1", "rib", "wall * 2"));
    std::string why;
    const auto own = in_part(a.document(), "part-1", "wall").id, rib = in_part(a.document(), "part-1", "rib").id;
    copy(a, {id(a, "wall"), own}, "x", &why);
    EXPECT_EQ(why, "Two of these are called wall. Copy them one after the other.");
    copy(a, {id(a, "wall"), rib}, "x", &why);
    EXPECT_FALSE(why.empty());
    core::Session b;
    run(b, paste(copy(a, {own, rib})));
    EXPECT_EQ(named(b.document(), "rib").scope, "document");
    EXPECT_EQ(worth_of(b, "rib"), 6);
}

// R-LIB-010 TC-2: the built-in Gridfinity set comes in one step of undo, and a project's own grid is kept and listed.
TEST(params_sets, the_gridfinity_set_is_built_in) {
    const auto gridfinity = commands::make("paste_parameters", R"({"set":"Gridfinity"})");
    core::Session empty;
    const auto before = core::write(*empty.document().snapshot());
    run(empty, gridfinity);
    EXPECT_EQ(worth_of(empty, "grid"), 42);
    EXPECT_EQ(worth_of(empty, "unit_h"), 7);
    EXPECT_EQ(worth_of(empty, "r_cell"), 4);
    EXPECT_EQ(worth_of(empty, "base_h"), 5);
    EXPECT_EQ(named(empty.document(), "base_h").group, "Gridfinity");
    EXPECT_EQ(empty.document().snapshot()->parameters.size(), 4u);
    ASSERT_TRUE(empty.undo());
    EXPECT_EQ(core::write(*empty.document().snapshot()), before);

    core::Session mine;
    run(mine, add("grid", "50 mm", "length"));
    const auto shown = view(mine, "parameter_paste", {json::Object{{"set", {std::string("Gridfinity")}}}});
    const auto *rows = shown.member("rows")->as<json::Array>();
    ASSERT_EQ(rows->size(), 4u);
    EXPECT_EQ(text(rows->front(), "name"), "grid");
    EXPECT_EQ(text(rows->front(), "state"), "clash");
    run(mine, gridfinity);
    EXPECT_EQ(worth_of(mine, "grid"), 50);
    EXPECT_EQ(worth_of(mine, "r_cell"), 4);
    EXPECT_EQ(mine.document().snapshot()->parameters.size(), 4u);
}
