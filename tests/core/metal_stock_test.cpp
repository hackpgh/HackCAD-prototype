// Metal from the stock library (R-MACH-001): its shapes and sizes, a part from a length of it, and what stays out of a cut list for wood.
#include "core/eval/plan.h"
#include "core/kernel/kernel.h"
#include "core/print/process.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/stock/cut_list.h"
#include "core/stock/library.h"
#include "core/stock/project.h"
#include "joint_work.h"
#include "params_fixtures.h"
#include "temporary.h"

#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

using namespace params_fixtures;

namespace {

constexpr double INCH = 25.4;
constexpr double CUBIC_INCH = INCH * INCH * INCH;

const stock::Entry &entry(const stock::Library &library, const std::string &id) {
    const auto *found = stock::find(library, id);
    if (!found)
        throw std::runtime_error("no stock " + id);
    return *found;
}

/** A length of a stock in one alloy, with more arguments such as {"width", 40}. */
std::string bar(const stock::Entry &stock, const std::string &alloy, json::Value length, json::Object more = {}) {
    more.emplace("stock", stock::source_json(stock::in_alloy(stock, alloy)));
    more.emplace("length", std::move(length));
    return joint_work::command("add_stock_bar", std::move(more));
}

std::string bar(const std::string &id, json::Value length, json::Object more = {}) {
    const auto &stock = entry(stock::builtin_library(), id);
    return bar(stock, stock::alloys_of(stock).front(), std::move(length), std::move(more));
}

std::string edit_bar(json::Object changes) {
    changes.emplace("feature", json::Value{std::string("stock_bar-1")});
    return joint_work::command("edit_stock_bar", std::move(changes));
}

/** The volume of the first part from a length of a shipped stock, in mm³. */
double volume(const std::string &id, double length, json::Object more = {}) {
    joint_work::Shop shop;
    run(shop, bar(id, {length}, std::move(more)));
    return shop.volume("stock_bar-1") * CUBIC_INCH;
}

void expect_volume(double found, double wanted) { EXPECT_NEAR(found, wanted, wanted / 1000); }

const std::vector<std::string> SHAPES{"bar", "plate", "round", "square", "round_tube", "square_tube", "angle"};

} // namespace

// R-MACH-001 TC-1: C1, C2
TEST(metal_stock, every_shape_has_sizes_in_both_units_with_a_source) {
    std::map<std::pair<std::string, std::string>, int> sizes;
    std::set<std::string> alloys;
    for (const auto &one : stock::builtin_library().entries) {
        if (!stock::is_metal(one.form))
            continue;
        ++sizes[{one.form, one.unit}];
        EXPECT_FALSE(one.source.empty()) << one.id;
        EXPECT_TRUE(one.link.starts_with("https://")) << one.id;
        EXPECT_NE(one.source.find("2026"), std::string::npos) << one.id << " does not say when it was checked";
        EXPECT_FALSE(one.sold.empty()) << one.id;
        EXPECT_FALSE(one.grain) << one.id;
        EXPECT_EQ(one.actual.length, 0) << one.id;
        EXPECT_EQ(stock::section_problem(one.form, one.actual).value_or(""), "") << one.id;
        EXPECT_FALSE(one.alloys.empty()) << one.id;
        alloys.insert(one.alloys.begin(), one.alloys.end());
    }
    for (const auto &shape : SHAPES)
        for (const auto *unit : {"in", "mm"})
            EXPECT_GE((sizes[{shape, unit}]), 5) << shape << " in " << unit;
    for (const auto *alloy : {"Aluminium 6061-T6", "Steel 1018", "Stainless 304", "Brass 360"})
        EXPECT_TRUE(alloys.contains(alloy)) << alloy;
}

// R-MACH-001 TC-1: C3
TEST(metal_stock, a_length_has_the_exact_section) {
    expect_volume(volume("metal-flat-1-4x2", 10 * INCH) / CUBIC_INCH, 5);
    expect_volume(volume("metal-flat-6x50-mm", 100), 30000);
    expect_volume(volume("metal-round-1", 10 * INCH) / CUBIC_INCH, 7.854);
    expect_volume(volume("metal-round-tube-1x1-8", 10 * INCH) / CUBIC_INCH, 3.436);
    expect_volume(volume("metal-angle-1x1-8", 10 * INCH) / CUBIC_INCH, 2.344);
    expect_volume(volume("metal-square-tube-1x1-8", 10 * INCH) / CUBIC_INCH, 10 * (1 - 0.75 * 0.75));
    expect_volume(volume("metal-square-1", 10 * INCH) / CUBIC_INCH, 10);
    expect_volume(volume("metal-plate-1-4", 10 * INCH, {{"width", {std::string("6 in")}}}) / CUBIC_INCH, 15);
}

// R-MACH-001 C3: it lies on the ground from the origin, and the next one to the right of it.
TEST(metal_stock, a_length_lies_at_the_origin) {
    joint_work::Shop shop;
    run(shop, bar("metal-angle-1x1-8", {10 * INCH}));
    run(shop, bar("metal-round-1", {10 * INCH}));
    const auto first = *kernel::bounding_box(shop.shape("stock_bar-1")), second = *kernel::bounding_box(shop.shape("stock_bar-2"));
    EXPECT_NEAR(first.low.x, 0, 1e-3);
    EXPECT_NEAR(first.low.y, 0, 1e-3);
    EXPECT_NEAR(first.low.z, 0, 1e-3);
    EXPECT_NEAR(first.high.x, 10 * INCH, 1e-3);
    EXPECT_NEAR(first.high.z, INCH, 1e-3);
    EXPECT_GT(second.low.x, first.high.x);
    EXPECT_NEAR(second.low.z, 0, 1e-3);
    ASSERT_TRUE(shop.undo());
    EXPECT_EQ(shop.document().snapshot()->parts.size(), 1U);
    EXPECT_EQ(shop.document().snapshot()->parts[0]->features[0]->name, "Angle 1");
}

// R-MACH-001 TC-2: C4
TEST(metal_stock, a_wall_that_fills_the_tube_and_no_length_are_refused) {
    joint_work::Shop shop;
    auto tube = entry(stock::builtin_library(), "metal-square-tube-1x1-8");
    tube.id = "too-thick";
    tube.actual.wall = 0.5 * INCH;
    const auto thick = refusal(shop, bar(tube, "Stainless 304", {10 * INCH}));
    EXPECT_NE(thick.find("wall"), std::string::npos) << thick;
    for (const double length : {0.0, -5.0}) {
        const auto none = refusal(shop, bar("metal-square-tube-1x1-8", {length}));
        EXPECT_NE(none.find("length"), std::string::npos) << none;
    }
    EXPECT_TRUE(shop.document().snapshot()->parts.empty());
    auto angle = entry(stock::builtin_library(), "metal-angle-1x1-8");
    angle.id = "no-angle";
    angle.actual.thickness = INCH;
    const auto full = refusal(shop, bar(angle, "Stainless 304", {10 * INCH}));
    EXPECT_NE(full.find("thickness"), std::string::npos) << full;
    run(shop, bar("metal-square-tube-1x1-8", {10 * INCH}));
    EXPECT_NE(refusal(shop, edit_bar({{"length", {0.0}}})).find("length"), std::string::npos);

    // Nor does the library take such a size, or the project for the copy that it has.
    const Temporary member;
    stock::Change change;
    change.name = "Heavy tube";
    change.base = entry(stock::builtin_library(), "metal-square-tube-1x1-8");
    change.actual = {{"width", INCH}, {"wall", INCH / 2}};
    const auto refused = stock::save(member.path(""), change);
    ASSERT_TRUE(refused);
    EXPECT_NE(refused->reason.find("wall"), std::string::npos) << refused->reason;
    const auto id = shop.document().snapshot()->parts[0]->stock->id;
    EXPECT_NE(refusal(shop, joint_work::command("change_stock", {{"id", {id}}, {"actual", {json::Object{{"wall", {INCH / 2}}}}}})).find("wall"), std::string::npos);
}

// R-MACH-001 TC-3: C5, C6
TEST(metal_stock, a_size_of_the_space_stays_with_the_part) {
    core::Model model;
    model.type = model.based_on = "machining";
    joint_work::Shop shop(std::move(model));
    {
        const Temporary space;
        stock::Change change;
        change.name = "Flat bar 5 × 45 mm";
        change.base = entry(stock::builtin_library(), "metal-flat-6x50-mm");
        change.actual = {{"thickness", 5}, {"width", 45}};
        change.unit = "mm";
        std::string id;
        const auto refused = stock::save(space.path(""), change, &id);
        ASSERT_FALSE(refused) << refused->reason;
        const auto library = stock::load_library({.space = space.path(""), .member = ""});
        EXPECT_EQ(entry(library, id).owner, stock::Owner::space);
        EXPECT_EQ(entry(library, id).unit, "mm");
        const auto alloys = stock::alloys_of(entry(library, id));
        EXPECT_NE(std::ranges::find(alloys, "Brass 360"), alloys.end());
        run(shop, bar(entry(library, id), "Brass 360", {120.0}));
    } // the library is gone

    auto again = core::read(core::write(*shop.document().snapshot()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(again));
    joint_work::Shop opened(std::get<core::Model>(std::move(again)));
    const auto now = opened.document().snapshot();
    ASSERT_EQ(now->parts.size(), 1U);
    ASSERT_TRUE(now->parts[0]->stock);
    const auto kept = stock::entry_of(*now->parts[0]->stock);
    EXPECT_EQ(kept.material, "Brass 360");
    EXPECT_NE(now->parts[0]->stock->name.find("Brass 360"), std::string::npos);
    const auto plan = eval::plan_of(*now);
    ASSERT_EQ(plan.bodies.size(), 1U);
    EXPECT_EQ(core::print::process_of(*now, plan, plan.bodies[0]), "cnc");
    const auto part = now->parts[0]->id;
    run(opened, add_to(part, "thick", "stock.thickness"));
    run(opened, add_to(part, "wide", "stock.width"));
    EXPECT_DOUBLE_EQ(worth(in_part(opened.document(), part, "thick")), 5);
    EXPECT_DOUBLE_EQ(worth(in_part(opened.document(), part, "wide")), 45);
    expect_volume(opened.volume("stock_bar-1") * CUBIC_INCH, 5 * 45 * 120);
}

// R-MACH-001 C5: another size or alloy for the part, and a formula for its length.
TEST(metal_stock, a_part_follows_its_stock_and_its_length) {
    joint_work::Shop shop;
    run(shop, add("side", "10 in"));
    run(shop, bar("metal-flat-1-4x2", {std::string("side + 1/2 in")}));
    expect_volume(shop.volume("stock_bar-1"), 5.25);
    const auto &round = entry(stock::builtin_library(), "metal-round-1");
    const auto part = shop.document().snapshot()->parts[0]->id;
    run(shop, joint_work::command("use_stock", {{"stock", stock::source_json(stock::in_alloy(round, "Steel 1018"))}, {"parts", {json::Array{json::Value{part}}}}}));
    expect_volume(shop.volume("stock_bar-1"), 7.854 * 1.05);
    run(shop, edit_bar({{"length", {std::string("side")}}}));
    expect_volume(shop.volume("stock_bar-1"), 7.854);
    // Only a plate leaves the width open.
    EXPECT_NE(refusal(shop, edit_bar({{"width", {50.0}}})).find("width"), std::string::npos);
    EXPECT_NE(refusal(shop, bar("metal-plate-1-4", {100.0})).find("width"), std::string::npos);
}

// Metal and wood keep apart: no cut from a sheet of metal, no bar from a board, and no metal in a list with board feet, sheets and grain.
TEST(metal_stock, stays_out_of_what_is_for_wood) {
    joint_work::Shop shop;
    const auto board = stock::source_json(entry(stock::builtin_library(), "softwood-2x4"));
    EXPECT_EQ(refusal(shop, joint_work::command("add_stock_bar", {{"length", {100.0}}})), "Pick a metal stock first");
    EXPECT_EQ(refusal(shop, joint_work::command("add_stock_bar", {{"length", {100.0}}, {"stock", board}})), "Pick a metal stock first");
    const auto metal = stock::source_json(entry(stock::builtin_library(), "metal-flat-1-4x2"));
    run(shop, joint_work::command("use_stock", {{"stock", metal}, {"project", {true}}}));
    EXPECT_NE(refusal(shop, joint_work::command("add_stock_cut", {{"length", {100.0}}})).find("metal"), std::string::npos);
    EXPECT_NE(refusal(shop, joint_work::command("add_glue_up", {{"length", {600.0}}, {"width", {400.0}}})), "");
    run(shop, joint_work::command("add_stock_bar", {{"length", {100.0}}, {"name", {std::string("Rail")}}}));
    const auto pieces = stock::pieces_of(*shop.document().snapshot());
    EXPECT_TRUE(pieces.all.empty());
    EXPECT_EQ(pieces.other, std::vector<std::string>{"Rail"});
}

// R-MACH-001 C6: the member's own metal and a corrected size, as for lumber, and what the library tells the shell.
TEST(metal_stock, sizes_are_added_and_corrected_as_for_lumber) {
    const Temporary member;
    stock::Change fix;
    fix.id = "metal-round-1";
    fix.actual = {{"width", 0.998 * INCH}};
    ASSERT_FALSE(stock::save(member.path(""), fix));
    const auto library = stock::load_library({.space = "", .member = member.path("")});
    const auto &mine = entry(library, "metal-round-1");
    EXPECT_NEAR(mine.actual.width, 0.998 * INCH, 1e-9);
    EXPECT_NEAR(mine.actual.thickness, 0.998 * INCH, 1e-9); // as thick as it is wide
    ASSERT_TRUE(mine.below);
    EXPECT_NEAR(mine.below->width, INCH, 1e-9);
    const auto told = stock::to_json(library);
    EXPECT_EQ(schema::check(told, *schema::definition("stock_library")).value_or(""), "");
}
