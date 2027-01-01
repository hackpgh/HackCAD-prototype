// The stock library and the stock of a project (R-WOOD-001, R-WOOD-002).
#include "core/stock/library.h"

#include "core/disk.h"
#include "core/library/space.h"
#include "core/stock/project.h"
#include "hackcad/hc_api.h"
#include "joint_work.h"
#include "params_fixtures.h"
#include "temporary.h"

#include <filesystem>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

using namespace params_fixtures;

namespace {

constexpr double INCH = 25.4;
constexpr double NEAR = 0.0005; // in inches

const stock::Entry &entry(const stock::Library &library, const std::string &id) {
    const auto *found = stock::find(library, id);
    if (!found)
        throw std::runtime_error("no stock " + id);
    return *found;
}

const stock::Entry &shipped(const std::string &id) { return entry(stock::builtin_library(), id); }

std::string command(const std::string &type, json::Object args) { return commands::make(type, json::write(json::Value{std::move(args)})); }

// `use_stock` of an entry with more arguments, such as {"project", true}.
std::string use(const stock::Entry &chosen, json::Object more) {
    more.emplace("stock", stock::source_json(chosen));
    return command("use_stock", std::move(more));
}

json::Value parts(std::vector<std::string> ids) {
    json::Array list;
    for (auto &id : ids)
        list.push_back(json::Value{std::move(id)});
    return {std::move(list)};
}

std::string mill(const std::string &id, const std::string &kind, const std::string &formula) {
    return command("change_stock", {{"id", {id}}, {"milled", {json::Object{{"kind", {kind}}, {"formula", {formula}}}}}});
}

std::string resize(const std::string &id, const std::string &field, double inches) {
    return command("change_stock", {{"id", {id}}, {"actual", {json::Object{{field, {inches * INCH}}}}}});
}

core::Document inches() {
    core::Model model;
    model.units = core::Units::inch_fractions;
    return core::Document(std::move(model));
}

json::Value stock_view(const core::Document &document) {
    const auto result = stock::project_json(*document.snapshot());
    EXPECT_EQ(schema::check(result, *schema::definition("view:stock")).value_or(""), "") << json::write(result);
    return result;
}

stock::Change sized(const std::string &id, const std::string &field, double inches) {
    stock::Change change;
    change.id = id;
    change.actual[field] = inches * INCH;
    return change;
}

std::string refused(const std::optional<core::Refusal> &refusal) { return refusal ? refusal->reason : ""; }

stock::Library load(const std::string &space, const std::string &member) { return stock::load_library({.space = space, .member = member}); }

} // namespace

// [R-ELEC-017 C5] The blanks that a board can be milled from, which say that no standard gives them.
TEST(stock, ships_two_circuit_board_blanks) {
    for (const auto &[id, length, width] : {std::tuple("circuit-board-70-50", 70, 50), std::tuple("circuit-board-100-70", 100, 70)}) {
        const auto &blank = shipped(id);
        EXPECT_EQ(blank.form, "sheet") << id;
        EXPECT_EQ(blank.material, "Circuit board") << id;
        EXPECT_NEAR(blank.actual.length, length, NEAR) << id;
        EXPECT_NEAR(blank.actual.width, width, NEAR) << id;
        EXPECT_NE(blank.note.find("Measure yours"), std::string::npos) << id;
    }
}

// R-WOOD-001 TC-1
TEST(stock, the_shipped_sizes_are_right_and_name_a_source) {
    const std::vector<std::pair<std::string, std::pair<double, double>>> boards{
        {"softwood-1x2", {0.75, 1.5}}, {"softwood-1x3", {0.75, 2.5}}, {"softwood-1x4", {0.75, 3.5}}, {"softwood-1x6", {0.75, 5.5}},
        {"softwood-1x8", {0.75, 7.25}}, {"softwood-1x10", {0.75, 9.25}}, {"softwood-1x12", {0.75, 11.25}},
        {"softwood-2x2", {1.5, 1.5}}, {"softwood-2x3", {1.5, 2.5}}, {"softwood-2x4", {1.5, 3.5}}, {"softwood-2x6", {1.5, 5.5}},
        {"softwood-2x8", {1.5, 7.25}}, {"softwood-2x10", {1.5, 9.25}}, {"softwood-2x12", {1.5, 11.25}}};
    for (const auto &[id, size] : boards) {
        EXPECT_NEAR(shipped(id).actual.thickness / INCH, size.first, NEAR) << id;
        EXPECT_NEAR(shipped(id).actual.width / INCH, size.second, NEAR) << id;
        EXPECT_NEAR(shipped(id).actual.length / INCH, 96, NEAR) << id;
        EXPECT_EQ(shipped(id).form, "board");
        EXPECT_TRUE(shipped(id).grain);
    }
    const std::vector<std::pair<std::string, double>> sheets{
        {"plywood-1-4", 7.0 / 32}, {"plywood-1-2", 15.0 / 32}, {"plywood-3-4", 23.0 / 32}, {"plywood-birch-3-4", 0.71},
        {"mdf-1-4", 0.25}, {"mdf-1-2", 0.5}, {"mdf-3-4", 0.75}, {"hardboard-1-8", 0.125}, {"hardboard-1-4", 0.25}};
    for (const auto &[id, thickness] : sheets) {
        EXPECT_NEAR(shipped(id).actual.thickness / INCH, thickness, NEAR) << id;
        EXPECT_NEAR(shipped(id).actual.width / INCH, 48, NEAR) << id;
        EXPECT_NEAR(shipped(id).actual.length / INCH, 96, NEAR) << id;
        EXPECT_EQ(shipped(id).form, "sheet");
        EXPECT_EQ(shipped(id).grain, id.starts_with("plywood")) << id;
    }
    std::size_t rough = 0;
    for (const std::string wood : {"walnut", "maple", "oak", "cherry"})
        for (const auto &[quarters, thickness] : {std::pair("4-4", 1.0), {"5-4", 1.25}, {"6-4", 1.5}, {"8-4", 2.0}, {"12-4", 3.0}}) {
            const auto &board = shipped(wood + "-" + quarters);
            EXPECT_NEAR(board.actual.thickness / INCH, thickness, NEAR) << board.id;
            EXPECT_EQ(board.form, "rough");
            EXPECT_FALSE(board.note.empty()) << "its width is not a standard one";
            ++rough;
        }
    std::size_t wood = 0;
    for (const auto &one : stock::builtin_library().entries) {
        if (stock::is_metal(one.form) || one.material == "Circuit board") // see metal_stock_test.cpp, and below
            continue;
        ++wood;
        EXPECT_FALSE(one.source.empty()) << one.id;
        EXPECT_FALSE(one.material.empty()) << one.id;
        EXPECT_GT(one.nominal.thickness, 0) << one.id;
        EXPECT_GT(one.nominal.width, 0) << one.id;
        EXPECT_FALSE(one.sold.empty()) << one.id;
    }
    EXPECT_EQ(wood, boards.size() + sheets.size() + rough);
    // What no standard confirms says so.
    for (const auto *id : {"plywood-1-4", "plywood-birch-3-4"})
        EXPECT_NE(shipped(id).note.find("Not confirmed"), std::string::npos) << id;
}

// R-WOOD-001 TC-2: C5, C6
TEST(stock, a_space_and_a_member_change_sizes_and_go_back) {
    const Temporary space, member;
    const auto at_space = space.path(""), at_member = member.path("");
    EXPECT_EQ(refused(stock::save(at_space, sized("plywood-3-4", "thickness", 0.70))), "");
    auto now = load(at_space, at_member);
    EXPECT_NEAR(entry(now, "plywood-3-4").actual.thickness / INCH, 0.70, NEAR);
    EXPECT_NEAR(entry(now, "plywood-3-4").actual.width / INCH, 48, NEAR);
    EXPECT_EQ(entry(now, "plywood-3-4").owner, stock::Owner::space);
    ASSERT_TRUE(entry(now, "plywood-3-4").below);
    EXPECT_NEAR(entry(now, "plywood-3-4").below->thickness / INCH, 23.0 / 32, NEAR);

    // The member's own size counts for the member, over that of the space.
    EXPECT_EQ(refused(stock::save(at_member, sized("plywood-3-4", "thickness", 0.69))), "");
    now = load(at_space, at_member);
    EXPECT_NEAR(entry(now, "plywood-3-4").actual.thickness / INCH, 0.69, NEAR);
    EXPECT_NEAR(entry(now, "plywood-3-4").below->thickness / INCH, 0.70, NEAR);
    EXPECT_EQ(refused(stock::remove(at_member, "plywood-3-4")), "");
    EXPECT_EQ(refused(stock::remove(at_space, "plywood-3-4")), "");
    now = load(at_space, at_member);
    EXPECT_NEAR(entry(now, "plywood-3-4").actual.thickness / INCH, 23.0 / 32, NEAR);
    EXPECT_FALSE(entry(now, "plywood-3-4").below);

    for (const auto &[field, said] : {std::pair("thickness", "actual thickness"), {"width", "actual width"}, {"length", "length"}})
        for (const double wrong : {0.0, -1.0}) {
            const auto reason = refused(stock::save(at_member, sized("plywood-3-4", field, wrong)));
            EXPECT_NE(reason.find(said), std::string::npos) << reason;
        }
    EXPECT_FALSE(entry(load(at_space, at_member), "plywood-3-4").below);
}

// R-WOOD-001 C5: an entry of one's own, and faulty files.
TEST(stock, new_entries_are_added_and_faulty_files_are_named) {
    const Temporary member;
    stock::Change baltic;
    baltic.name = "Baltic birch, 18 mm";
    baltic.like = "plywood-birch-3-4";
    baltic.actual = {{"thickness", 17.8}, {"width", 1525}, {"length", 1525}};
    std::string id;
    EXPECT_EQ(refused(stock::save(member.path(""), baltic, &id)), "");
    EXPECT_EQ(id, "baltic-birch-18-mm");
    put(member.path("stock/zero.json"), R"({"id":"plywood-3-4","actual":{"thickness":0}})");
    put(member.path("stock/broken.json"), "{");
    const auto now = load("", member.path(""));
    EXPECT_EQ(entry(now, id).name, baltic.name);
    EXPECT_EQ(entry(now, id).form, "sheet");
    EXPECT_TRUE(entry(now, id).grain);
    EXPECT_EQ(entry(now, id).owner, stock::Owner::member);
    EXPECT_DOUBLE_EQ(entry(now, id).actual.width, 1525);
    EXPECT_FALSE(entry(now, id).below);
    ASSERT_EQ(now.faulty.size(), 2u);
    EXPECT_NE(now.faulty[1].reason.find("actual thickness"), std::string::npos) << now.faulty[1].reason;
    // Another with the same name gets an ID of its own, and a name is needed.
    EXPECT_EQ(refused(stock::save(member.path(""), baltic, &id)), "There is already a stock called Baltic birch, 18 mm in this library.");
    baltic.name = " ";
    EXPECT_NE(refused(stock::save(member.path(""), baltic, &id)), "");
}

// R-WOOD-001 C5 and the space folder: a copy serves while it is away, and the member's own entries always do.
TEST(stock, the_space_is_read_from_a_copy_while_it_is_away) {
    const Temporary space, member;
    ASSERT_EQ(refused(stock::save(space.path(""), sized("mdf-3-4", "thickness", 0.74))), "");
    ASSERT_EQ(refused(stock::save(member.path(""), sized("mdf-1-2", "thickness", 0.49))), "");
    stock::Reading reading{.space = space.path(""), .member = member.path(""), .cache = member.path("cache/space-stock.json")};
    EXPECT_EQ(stock::load_library(reading).state, "reached");
    const auto away = [](const std::string &) -> std::optional<stock::SpaceFiles> { return std::nullopt; };
    const auto offline = stock::load_library(reading, away);
    EXPECT_EQ(offline.state, "offline");
    EXPECT_NEAR(entry(offline, "mdf-3-4").actual.thickness / INCH, 0.74, NEAR);
    EXPECT_NEAR(entry(offline, "mdf-1-2").actual.thickness / INCH, 0.49, NEAR);
    reading.try_space = false;
    EXPECT_EQ(stock::load_library(reading, away).state, "waiting");
}

// R-WOOD-001 TC-4: C9. What everyone uses goes in at once, unless the space asks for approval and the member cannot give it.
TEST(stock, a_change_for_the_space_is_refused_with_the_reason) {
    const Temporary space;
    EXPECT_EQ(refused(stock::refuse_space(space.path(""))), "");
    EXPECT_EQ(refused(stock::refuse_space("")), "There is no space folder.");
    EXPECT_EQ(refused(stock::refuse_space(space.path("gone"))), "The space folder cannot be reached.");
    const auto shelf = disk::native(space.path("library"));
    std::filesystem::create_directories(shelf);
    ASSERT_EQ(refused(library::set_ask_for_approval(space.path(""), true)), "");
    EXPECT_EQ(refused(stock::refuse_space(space.path(""))), "") << "who may approve changes it at once";
#ifndef _WIN32 // a folder that cannot be written to
    std::filesystem::permissions(shelf, std::filesystem::perms::owner_read | std::filesystem::perms::owner_exec);
    EXPECT_NE(refused(stock::refuse_space(space.path(""))).find("Your space approves what everyone uses"), std::string::npos);
    std::filesystem::permissions(shelf, std::filesystem::perms::owner_all);
#endif
}

// R-WOOD-001: the texts that a card shows (C7).
TEST(stock, sizes_are_written_as_fractions_only_when_they_are_ones) {
    EXPECT_EQ(stock::length_text(23.0 / 32 * INCH, core::Units::inch_fractions), "23/32 in");
    EXPECT_EQ(stock::length_text(0.71 * INCH, core::Units::inch_fractions), "0.71 in");
    EXPECT_EQ(stock::length_text(1.5 * INCH, core::Units::inch_fractions), "1 1/2 in");
    EXPECT_EQ(stock::length_text(18.0, core::Units::mm), "18 mm");
}

// The library through the C interface, as the shell reads and changes it.
TEST(stock, the_c_interface_reads_and_changes_the_library) {
    const Temporary member;
    const auto folder = json::write(json::Value{member.path("")});
    ASSERT_EQ(hc_change_stock_library((R"({"do":"save","to":"mine","folder":)" + folder +
                                       R"(,"id":"plywood-3-4","actual":{"thickness":17.78}})").c_str()), HC_OK) << hc_last_error();
    auto *library = hc_load_stock((R"({"member":)" + folder + "}").c_str());
    ASSERT_NE(library, nullptr);
    const auto text = json::parse(hc_stock_text(library));
    hc_free_stock(library);
    ASSERT_TRUE(text);
    EXPECT_EQ(schema::check(*text, *schema::definition("stock_library")).value_or(""), "");
    EXPECT_NE(hc_change_stock_library((R"({"do":"save","to":"mine","folder":)" + folder +
                                       R"(,"id":"plywood-3-4","actual":{"thickness":0}})").c_str()), HC_OK);
    EXPECT_NE(std::string(hc_last_error()).find("actual thickness"), std::string::npos);
    EXPECT_EQ(hc_change_stock_library((R"({"do":"remove","to":"mine","folder":)" + folder + R"(,"id":"plywood-3-4"})").c_str()), HC_OK);
}

// R-WOOD-002 TC-1: C1 to C3
TEST(stock, formulas_read_the_project_stock_and_that_of_a_part) {
    auto document = inches();
    run(document, commands::part("Rail"));
    run(document, use(shipped("plywood-birch-3-4"), {{"project", {true}}}));
    run(document, use(shipped("walnut-4-4"), {{"parts", parts({"part-1"})}}));
    run(document, mill("walnut-4-4", "thickness", "3/4"));
    run(document, add("in_project", "stock.thickness"));
    run(document, add_to("part-1", "in_part", "stock.thickness"));
    run(document, add("wide", "stock.width"));
    EXPECT_NEAR(value(document, "in_project") / INCH, 0.71, NEAR);
    EXPECT_NEAR(value(document, "wide") / INCH, 48, NEAR);
    EXPECT_NEAR(worth(in_part(document, "part-1", "in_part")) / INCH, 0.75, NEAR);
    EXPECT_EQ(refusal(document, edit("stock.thickness", "1")), "stock.thickness is set in the stock Plywood, 3/4 in (birch)");
    EXPECT_EQ(refusal(document, add("called", "stock.name")), "stock.name is a name and not a size, so a formula cannot use it");

    // The Material group has the name too; the copy keeps the rough size and the milled one.
    const core::Session session(core::Project{.model = *document.snapshot(), .extras = nullptr});
    const auto rows = view(session, "parameters");
    std::map<std::string, std::string> shown;
    for (const auto &row : *rows.member("outside")->as<json::Array>())
        shown.emplace(text(row, "id"), text(*row.member("result"), "shown"));
    EXPECT_EQ(shown["stock.name"], "Plywood, 3/4 in (birch)");
    EXPECT_EQ(shown["part-1.stock.name"], "Walnut 4/4");
    const auto project = stock_view(document);
    EXPECT_EQ(text(project, "project"), "plywood-birch-3-4");
    ASSERT_EQ(project.member("stocks")->as<json::Array>()->size(), 2u);
    const auto &walnut = (*project.member("stocks")->as<json::Array>())[1];
    EXPECT_EQ(text(walnut, "id"), "walnut-4-4");
    EXPECT_NEAR(*walnut.member("actual")->member("thickness")->as<double>() / INCH, 1, NEAR);
    EXPECT_NEAR(*walnut.member("milled")->member("value")->as<double>() / INCH, 0.75, NEAR);

    run(document, command("use_stock", {{"project", {true}}}));
    EXPECT_FALSE(document.snapshot()->stock);
    EXPECT_EQ(refusal(document, add("none", "stock.thickness")), "No project stock is chosen");
}

// R-WOOD-002 TC-2: C4
TEST(stock, a_board_is_milled_by_a_number_or_an_expression_and_never_thicker) {
    auto document = inches();
    run(document, commands::part("Leg"));
    run(document, use(shipped("maple-12-4"), {{"parts", parts({"part-1"})}}));
    run(document, add("leg_sq", "2 1/4"));
    run(document, mill("maple-12-4", "square", "leg_sq"));
    run(document, add_to("part-1", "side", "stock.thickness"));
    run(document, add_to("part-1", "wide", "stock.width"));
    EXPECT_NEAR(worth(in_part(document, "part-1", "side")) / INCH, 2.25, NEAR);
    run(document, edit(id_of(document, "leg_sq"), "2 1/2"));
    EXPECT_NEAR(worth(in_part(document, "part-1", "side")) / INCH, 2.5, NEAR);
    EXPECT_NEAR(worth(in_part(document, "part-1", "wide")) / INCH, 2.5, NEAR);
    const auto before = core::write(*document.snapshot());
    const std::string too_thick = "A board can't be milled thicker than it is";
    EXPECT_EQ(refusal(document, edit(id_of(document, "leg_sq"), "3 1/4")), too_thick);
    EXPECT_EQ(refusal(document, mill("maple-12-4", "thickness", "3 1/8")), too_thick);
    EXPECT_NE(refusal(document, mill("maple-12-4", "thickness", "0")), "");
    EXPECT_NE(refusal(document, mill("maple-12-4", "thickness", "stock.width / 4")), "");
    EXPECT_EQ(core::write(*document.snapshot()), before);
    EXPECT_NEAR(worth(in_part(document, "part-1", "side")) / INCH, 2.5, NEAR);

    // The formula is a use like any other: it follows a new name, and its parameter cannot be deleted.
    run(document, rename(id_of(document, "leg_sq"), "leg"));
    EXPECT_NE(refusal(document, remove(id_of(document, "leg"))), "");
    run(document, edit(id_of(document, "leg"), "2"));
    EXPECT_NEAR(worth(in_part(document, "part-1", "side")) / INCH, 2, NEAR);
    // Edited thinner than it is milled: refused too. Milling nothing gives the rough size back.
    EXPECT_EQ(refusal(document, resize("maple-12-4", "thickness", 1.5)), too_thick);
    run(document, command("change_stock", {{"id", {std::string("maple-12-4")}}, {"milled", {json::Object{{"kind", {std::string("none")}}}}}}));
    EXPECT_NEAR(worth(in_part(document, "part-1", "side")) / INCH, 3, NEAR);
    // Only a rough board is milled.
    run(document, use(shipped("mdf-3-4"), {{"project", {true}}}));
    EXPECT_NE(refusal(document, mill("mdf-3-4", "thickness", "1/2")), "");
}

// R-WOOD-002 TC-3: C1, C5.
TEST(stock, a_shelf_in_a_dado_follows_a_new_thickness_without_the_library) {
    joint_work::Shop shop;
    const auto side = shop.board("Side", {24, 0, 0}, {0, 11.25, 30}, "3/4 in", "right");
    run(shop, use(shipped("plywood-3-4"), {{"project", {true}}, {"parts", parts({"part-1"})}}));
    const auto shelf = shop.board("Shelf", {0, 0, 12}, {24, 11.25, 0}, "stock.thickness");
    run(shop, joint_work::Shop::join("dado", side, shelf));
    auto read = core::read(core::write(*shop.document().snapshot()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    joint_work::Shop opened(std::get<core::Model>(std::move(read)));
    const auto groove = [&] { return (0.75 * 11.25 * 30 - opened.volume(side)) / (0.25 * 11.25); };
    EXPECT_NEAR(opened.size(shelf)[2], 23.0 / 32, NEAR);
    EXPECT_NEAR(groove(), 23.0 / 32, NEAR);
    run(opened, resize("plywood-3-4", "thickness", 0.70));
    EXPECT_NEAR(opened.size(shelf)[2], 0.70, NEAR);
    EXPECT_NEAR(groove(), 0.70, NEAR);
    EXPECT_NEAR(opened.size(shelf)[0], 24.25, NEAR);
    const auto all = joints::worked(*opened.document().snapshot());
    ASSERT_EQ(all.size(), 1U);
    EXPECT_EQ(all.front().problem, "");
}

// R-WOOD-002 TC-3 and C3, C4: the sizes that a formula takes from the stock, and back to those of the library.
TEST(stock, a_saved_project_opens_without_the_library_and_follows_a_new_thickness) {
    auto document = inches();
    run(document, commands::part("Side"));
    run(document, use(shipped("plywood-3-4"), {{"project", {true}}, {"parts", parts({"part-1"})}}));
    run(document, commands::part("Shelf"));
    run(document, extrude("part-2", "24", "11 1/4", "stock.thickness"));
    run(document, extrude("part-1", "stock.thickness", "11 1/4", "3/8"));
    EXPECT_NEAR(setting(document, "extrude-1", "distance") / INCH, 23.0 / 32, NEAR);
    auto read = core::read(core::write(*document.snapshot()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    core::Document opened(std::get<core::Model>(std::move(read)));
    EXPECT_EQ(core::write(*opened.snapshot()), core::write(*document.snapshot()));
    run(opened, resize("plywood-3-4", "thickness", 0.70));
    EXPECT_NEAR(setting(opened, "extrude-1", "distance") / INCH, 0.70, NEAR);
    EXPECT_NEAR(setting(opened, "extrude-2", "width") / INCH, 0.70, NEAR);
    const auto after = stock_view(opened);
    const auto &plywood = (*after.member("stocks")->as<json::Array>())[0];
    EXPECT_NEAR(*plywood.member("library")->member("thickness")->as<double>() / INCH, 23.0 / 32, NEAR);
    run(opened, command("change_stock", {{"id", {std::string("plywood-3-4")}}, {"reset", {true}}}));
    EXPECT_NEAR(setting(opened, "extrude-1", "distance") / INCH, 23.0 / 32, NEAR);
    ASSERT_TRUE(opened.undo());
    EXPECT_NEAR(setting(opened, "extrude-1", "distance") / INCH, 0.70, NEAR);
    EXPECT_NE(refusal(opened, resize("plywood-3-4", "thickness", 0)).find("actual thickness"), std::string::npos);
    EXPECT_NE(refusal(opened, resize("oak-4-4", "thickness", 1)), "");
}

// R-WOOD-002 C6, C7: what is drawn next, and the sheet at the origin.
TEST(stock, new_parts_take_the_next_stock_or_that_of_the_project) {
    auto document = inches();
    const auto stock_of = [&](std::size_t i) {
        const auto &part = document.snapshot()->parts.at(i);
        return part->stock ? part->stock->id : std::string();
    };
    run(document, commands::part("Bare"));
    run(document, use(shipped("mdf-3-4"), {{"project", {true}}}));
    run(document, commands::part("One"));
    run(document, use(shipped("plywood-3-4"), {{"next", {true}}, {"laid", {true}}}));
    run(document, commands::part("Two"));
    EXPECT_EQ(stock_of(0), "");
    EXPECT_EQ(stock_of(1), "mdf-3-4");
    EXPECT_EQ(stock_of(2), "plywood-3-4");
    auto project = stock_view(document);
    EXPECT_EQ(text(project, "laid"), "plywood-3-4");
    EXPECT_EQ(text(project, "next"), "plywood-3-4");
    EXPECT_EQ(document.snapshot()->parts.size(), 3u) << "the sheet is not a part";
    // The project's stock chosen again counts for what is drawn next.
    run(document, use(shipped("oak-4-4"), {{"project", {true}}}));
    run(document, commands::part("Three"));
    EXPECT_EQ(stock_of(3), "oak-4-4");
    // A stock that the project has already keeps the sizes it has there.
    run(document, resize("plywood-3-4", "thickness", 0.70));
    run(document, use(shipped("plywood-3-4"), {{"parts", parts({"part-1"})}}));
    EXPECT_NEAR(document.snapshot()->parts[0]->stock->values.at("thickness") / INCH, 0.70, NEAR);
    EXPECT_NE(refusal(document, use(shipped("plywood-3-4"), {{"parts", parts({"part-9"})}})), "");
    EXPECT_NE(refusal(document, use(shipped("plywood-3-4"), {})), "");
}
