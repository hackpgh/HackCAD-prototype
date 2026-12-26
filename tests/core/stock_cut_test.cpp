// A part cut from a stock with its grain (R-WOOD-003, R-WOOD-004), and the saw profiles its defaults come from (A-PROF-1).
#include "core/bodies.h"
#include "core/print/process.h"
#include "core/saws/profile.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/stock/cut.h"
#include "core/stock/library.h"
#include "hackcad/hc_library.h"
#include "params_fixtures.h"
#include "temporary.h"

#include <chrono>
#include <cmath>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

using namespace params_fixtures;

namespace {

constexpr double INCH = 25.4;
constexpr double NEAR = 0.0005; // in inches

std::string command(const std::string &type, json::Object args) { return commands::make(type, json::write(json::Value{std::move(args)})); }

core::Model in_inches() {
    core::Model model;
    model.units = core::Units::inch_fractions;
    return model;
}

/** A project in inches with a shipped stock chosen for it; none for an empty ID. */
struct Stocked : core::Session {
    explicit Stocked(const std::string &id) : core::Session(core::Project{in_inches(), nullptr}) {
        if (id.empty())
            return;
        const auto *chosen = stock::find(stock::builtin_library(), id);
        if (!chosen)
            throw std::runtime_error("no stock " + id);
        run(*this, command("use_stock", {{"stock", stock::source_json(*chosen)}, {"project", {true}}}));
    }
};

Stocked with_stock(const std::string &id) { return Stocked(id); }

/** `add_stock_cut` with a length and more, such as {"width", "14 in"}. */
std::string cut(const std::string &length, json::Object more = {}) {
    more.emplace("length", json::Value{length});
    return command("add_stock_cut", std::move(more));
}

json::Value cuts(const core::Session &session) {
    const auto result = stock::read_cuts(session, json::Value{json::Object{}});
    EXPECT_EQ(schema::check(result, *schema::definition("view:stock_cuts")).value_or(""), "") << json::write(result);
    return result;
}

/** The first part cut from a stock as the view gives it. */
json::Value first(const core::Session &session) {
    const auto all = cuts(session);
    const auto &list = *all.member("cuts")->as<json::Array>();
    if (list.empty())
        throw std::runtime_error("no part cut from a stock");
    return list.front();
}

std::string word(const json::Value &object, const char *name) {
    const auto *member = object.member(name);
    const auto *text = member ? member->as<std::string>() : nullptr;
    return text ? *text : "(none)";
}

/** The finished size in inches: length, width, thickness. */
std::vector<double> finished(const json::Value &one) {
    std::vector<double> sizes;
    for (const auto *name : {"length", "width", "thickness"})
        sizes.push_back(*one.member("finished")->member(name)->as<double>() / INCH);
    return sizes;
}

void expect_size(const json::Value &one, double length, double width, double thickness) {
    const auto sizes = finished(one);
    EXPECT_NEAR(sizes[0], length, NEAR);
    EXPECT_NEAR(sizes[1], width, NEAR);
    EXPECT_NEAR(sizes[2], thickness, NEAR);
}

/** Where the grain runs in the project. */
std::vector<double> direction(const json::Value &one) {
    std::vector<double> numbers;
    for (const auto &number : *one.member("arrow")->member("direction")->as<json::Array>())
        numbers.push_back(*number.as<double>());
    return numbers;
}

/** A rectangle drawn in a part, extruded; in inches. */
void block(core::Session &session, double x, double y, double wide, double deep, double high, const std::string &operation, int number) {
    const auto at = [](double u, double v) { return json::Value{json::Array{json::Value{u * INCH}, json::Value{v * INCH}}}; };
    const std::vector<json::Value> corners{at(x, y), at(x + wide, y), at(x + wide, y + deep), at(x, y + deep)};
    json::Array lines;
    for (std::size_t i = 0; i < 4; ++i)
        lines.push_back({json::Object{{"id", {"line-" + std::to_string(i + 1)}}, {"kind", {std::string("line")}},
                                      {"start", corners[i]}, {"end", corners[(i + 1) % 4]}}});
    run(session, command("add_sketch", {{"part", {std::string("part-1")}}, {"entities", {std::move(lines)}}, {"constraints", {json::Array{}}}}));
    run(session, command("add_extrude", {{"part", {std::string("part-1")}},
                                         {"sketch", {"sketch-" + std::to_string(number)}},
                                         {"regions", {json::Array{json::Value{std::string("line-1+line-2+line-3+line-4")}}}},
                                         {"distance", {high * INCH}},
                                         {"operation", {operation}}}));
}

} // namespace

// R-WOOD-003 TC-1, its core half: C1, C3 and one undo.
TEST(stock_cut, a_part_is_as_thick_as_the_stock_and_one_undo_removes_it) {
    auto session = with_stock("mdf-3-4");
    const auto before = session.document().snapshot();
    run(session, cut("20 in", {{"width", {std::string("14 in")}}, {"name", {std::string("Table top")}}}));
    const auto one = first(session);
    expect_size(one, 20, 14, 0.75);
    EXPECT_EQ(word(one, "name"), "Table top");
    EXPECT_EQ(word(*one.member("stock"), "id"), "mdf-3-4");
    const auto model = session.document().snapshot();
    ASSERT_EQ(model->parts.size(), 1U);
    EXPECT_EQ(model->parts[0]->name, "Table top");
    ASSERT_TRUE(model->parts[0]->stock);
    EXPECT_EQ(model->parts[0]->stock->id, "mdf-3-4");
    const auto bodies = core::print::bodies_for(*model, core::print::Output::cut_lists);
    ASSERT_EQ(bodies.size(), 1U); // cut, in a project whose own process is print
    ASSERT_TRUE(session.undo());
    EXPECT_TRUE(session.document().snapshot()->parts.empty());
    EXPECT_EQ(session.document().snapshot()->parts, before->parts);
}

// R-WOOD-003 C1: the sizes are settings of a step, and take formulas.
TEST(stock_cut, the_sizes_follow_their_formulas) {
    auto session = with_stock("mdf-3-4");
    run(session, add("side", "20 in"));
    run(session, cut("side", {{"width", {std::string("side / 2")}}}));
    expect_size(first(session), 20, 10, 0.75);
    run(session, edit(core::params::named(*session.document().snapshot(), "side")->id, "30 in"));
    expect_size(first(session), 30, 15, 0.75);
    run(session, command("edit_stock_cut", {{"feature", {std::string("stock_cut-1")}}, {"width", {std::string("8 in")}}}));
    expect_size(first(session), 30, 8, 0.75);
}

// R-WOOD-003 TC-2
TEST(stock_cut, a_board_gives_the_width) {
    auto session = with_stock("softwood-2x4");
    run(session, cut("36 in"));
    expect_size(first(session), 36, 3.5, 1.5);
    auto sheet = with_stock("mdf-3-4");
    EXPECT_NE(refusal(sheet, cut("36 in")), ""); // a sheet has no width of its own for a part
}

// R-WOOD-003 TC-3, C4 and the core half of C7
TEST(stock_cut, a_part_that_the_sheet_cannot_give_is_refused) {
    auto session = with_stock("plywood-3-4");
    const auto along = [](const char *side) { return json::Value{std::string(side)}; };
    EXPECT_EQ(refusal(session, cut("97 in", {{"width", {std::string("20 in")}}, {"grain", along("length")}})), "Longer than the sheet (96 in)");
    EXPECT_EQ(refusal(session, cut("50 in", {{"width", {std::string("60 in")}}, {"grain", along("width")}})), "Wider than the sheet (48 in)");
    EXPECT_TRUE(session.document().snapshot()->parts.empty());
    run(session, cut("40 in", {{"width", {std::string("90 in")}}, {"grain", along("width")}}));
    expect_size(first(session), 40, 90, 0.75 * 23 / 24);
    EXPECT_EQ(refusal(session, command("edit_stock_cut", {{"feature", {std::string("stock_cut-1")}}, {"grain", along("length")}})),
              "Wider than the sheet (48 in)");
    run(session, cut("96 in", {{"width", {std::string("48 in")}}})); // the whole sheet

    auto plain = with_stock("mdf-3-4"); // without grain it fits either way
    run(plain, cut("40 in", {{"width", {std::string("90 in")}}}));
    EXPECT_EQ(refusal(plain, cut("50 in", {{"width", {std::string("60 in")}}})), "Wider than the sheet (48 in)");

    auto board = with_stock("softwood-2x4");
    EXPECT_EQ(refusal(board, cut("97 in")), "Longer than the board (96 in)");

    auto none = with_stock("");
    EXPECT_EQ(refusal(none, cut("20 in", {{"width", {std::string("14 in")}}})), "Pick a stock first");
}

// R-WOOD-003 TC-4, C5
TEST(stock_cut, the_finished_size_counts_what_later_steps_do) {
    auto session = with_stock("mdf-3-4");
    run(session, cut("20 in", {{"width", {std::string("14 in")}}}));
    block(session, 5, 5, 6, 4, 0.375, "cut", 1);
    expect_size(first(session), 20, 14, 0.75);
    block(session, 20, 2, 1, 10, 0.25, "join", 2);
    const auto one = first(session);
    expect_size(one, 21, 14, 0.75);
    EXPECT_EQ(word(*one.member("stock"), "id"), "mdf-3-4");
    EXPECT_EQ(cuts(session).member("cuts")->as<json::Array>()->size(), 1U);
}

// R-WOOD-004 TC-2, C3
TEST(stock_cut, the_grain_turns_with_the_part) {
    auto session = with_stock("plywood-3-4");
    run(session, cut("20 in", {{"width", {std::string("14 in")}}, {"grain", {std::string("length")}}}));
    auto one = first(session);
    EXPECT_EQ(word(one, "grain"), "length");
    EXPECT_NEAR(std::abs(direction(one)[0]), 1, 1e-9);
    run(session, command("edit_stock_cut", {{"feature", {std::string("stock_cut-1")}}, {"angle", {90.0}}}));
    one = first(session);
    EXPECT_EQ(word(one, "grain"), "length"); // still along the 20 in side
    EXPECT_NEAR(direction(one)[0], 0, 1e-9);
    EXPECT_NEAR(std::abs(direction(one)[1]), 1, 1e-9);
    expect_size(one, 20, 14, 23.0 / 32);
}

// R-WOOD-004 C3, C6: what is not picked comes from the stock, and a direction on a stock without grain is kept.
TEST(stock_cut, the_grain_that_nobody_picked) {
    auto plywood = with_stock("plywood-3-4");
    run(plywood, cut("20 in", {{"width", {std::string("14 in")}}}));
    EXPECT_EQ(word(first(plywood), "grain"), "length");
    auto mdf = with_stock("mdf-3-4");
    run(mdf, cut("20 in", {{"width", {std::string("14 in")}}}));
    EXPECT_EQ(word(first(mdf), "grain"), "(none)");
    EXPECT_FALSE(first(mdf).member("arrow"));
    run(mdf, command("edit_stock_cut", {{"feature", {std::string("stock_cut-1")}}, {"grain", {std::string("width")}}}));
    EXPECT_EQ(word(first(mdf), "grain"), "width");
    EXPECT_NEAR(std::abs(direction(first(mdf))[1]), 1, 1e-9);
}

// The part follows its stock: another thickness of the stock is that of the part.
TEST(stock_cut, a_change_of_the_stock_reaches_the_part) {
    auto session = with_stock("plywood-3-4");
    run(session, cut("20 in", {{"width", {std::string("14 in")}}}));
    run(session, command("change_stock", {{"id", {std::string("plywood-3-4")}}, {"actual", {json::Object{{"thickness", {0.7 * INCH}}}}}}));
    expect_size(first(session), 20, 14, 0.7);
}

// Names: the next free "Part n" without one, a number after one that is taken.
TEST(stock_cut, every_part_gets_a_name_of_its_own) {
    auto session = with_stock("mdf-3-4");
    const json::Object wide{{"width", {std::string("14 in")}}};
    run(session, cut("20 in", wide));
    run(session, cut("20 in", wide));
    auto named_so = wide;
    named_so.emplace("name", json::Value{std::string(" Part 1 ")});
    run(session, cut("20 in", named_so));
    const auto model = session.document().snapshot();
    EXPECT_EQ(model->parts[0]->name, "Part 1");
    EXPECT_EQ(model->parts[1]->name, "Part 2");
    EXPECT_NE(model->parts[2]->name, "Part 1");
}

// R-WOOD-004 TC-3, its core half: C4 and A-PROF-1.
TEST(saw_profile, the_shipped_saw_and_that_of_a_space) {
    const auto shipped = core::saws::make_saw_profiles({});
    ASSERT_EQ(shipped.profiles.size(), 1U);
    EXPECT_EQ(shipped.profiles[0].name, "Table saw");
    EXPECT_NEAR(shipped.profiles[0].kerf, INCH / 8, 1e-9);
    EXPECT_TRUE(shipped.profiles[0].keep_grain);
    EXPECT_FALSE(shipped.profiles[0].space);

    const Temporary space;
    std::filesystem::create_directories(space.folder() / "saws");
    put(space.path("saws/table-saw.json"), R"({"id":"table-saw","name":"Table saw","kerf":2.38125,"keepGrain":false})");
    put(space.path("saws/broken.json"), R"({"id":"broken","name":"Broken","kerf":-1,"keepGrain":true})");
    const std::unique_ptr<hc_saw_profiles, decltype(&hc_free_saw_profiles)> read{hc_load_saw_profiles(disk::utf8(space.folder()).c_str()),
                                                                                &hc_free_saw_profiles};
    const auto text = json::parse(hc_saw_profiles_text(read.get()));
    ASSERT_TRUE(text);
    EXPECT_EQ(schema::check(*text, *schema::definition("saw_profiles")).value_or(""), "");
    const auto &saw = text->member("profiles")->as<json::Array>()->front();
    EXPECT_NEAR(*saw.member("kerf")->as<double>(), INCH * 3 / 32, 1e-9);
    EXPECT_FALSE(*saw.member("keepGrain")->as<bool>());
    EXPECT_EQ(word(saw, "owner"), "space");
    ASSERT_EQ(text->member("problems")->as<json::Array>()->size(), 1U); // skipped as a whole, and said
    EXPECT_TRUE(*text->member("reached")->as<bool>());
}

// A share that does not answer leaves the built-in saw, and says so.
TEST(saw_profile, a_space_that_does_not_answer) {
    const auto slow = [](const std::string &) -> std::optional<std::vector<core::ProfileFile>> {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        return std::vector<core::ProfileFile>{};
    };
    const auto read = core::saws::load_saw_profiles("/a/space", slow, std::chrono::milliseconds(20));
    EXPECT_FALSE(read.reached);
    ASSERT_EQ(read.profiles.size(), 1U);
}
