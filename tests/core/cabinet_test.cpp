// A cabinet from its outside sizes (R-WOOD-008) and the drawers for its opening (R-WOOD-009).
#include "cabinet_work.h"
#include "core/queries.h"
#include "core/print/process.h"
#include "core/stock/cut.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

using namespace cabinet_work;
using params_fixtures::add;
using params_fixtures::edit;
using params_fixtures::refusal;
using params_fixtures::run;

namespace {

constexpr double CLEAR = 1e-6; // cubic inches

json::Value number(double value) { return {value}; }

/** Slides as add_drawers takes them, from their length in inches. */
json::Value slide(double length) {
    const auto size = std::to_string(static_cast<int>(length)) + " in";
    return {json::Object{{"id", text("slide")}, {"size", text(size)}, {"name", text(size)}, {"length", number(length * INCH)},
                         {"gap", number(0.5 * INCH)}, {"travel", number(length * INCH)}, {"height", number(1.75 * INCH)}}};
}

} // namespace

// R-WOOD-008 TC-1: C1, C2, C3.
TEST(cabinet, five_parts_from_the_outside_size_with_their_joints) {
    Workshop shop;
    run(shop, Workshop::cabinet("21 in", "26 in", "27 in"));
    expect_size(shop.finished("left"), 27, 26, 0.71);
    expect_size(shop.finished("right"), 27, 26, 0.71);
    expect_size(shop.finished("top"), 20.08, 26, 0.71);
    expect_size(shop.finished("bottom"), 20.08, 26, 0.71);
    expect_size(shop.finished("back"), 26.08, 20.08, 0.25);
    const auto all = shop.around(shop.bodies());
    EXPECT_NEAR(all[3] - all[0], 21, 1e-6);
    EXPECT_NEAR(all[4] - all[1], 26, 1e-6);
    EXPECT_NEAR(all[5] - all[2], 27, 1e-6);
    EXPECT_LT(shop.overlaps(), CLEAR);
    // Both sides lose, without counting twice where they cross, a dado and a rabbet as wide as the panels are thick, and the groove of the back.
    const double whole = 26 * 27 * 0.71, across = 26 * 0.25 * 0.71, groove = (27 - 2 * 0.71) * 0.25 * 0.25;
    EXPECT_NEAR(shop.volume(shop.body("left")), whole - 2 * across - groove, 0.001);
    EXPECT_NEAR(shop.volume(shop.body("right")), whole - 2 * across - groove, 0.001);
    const auto model = shop.document().snapshot();
    EXPECT_EQ(core::print::bodies_for(*model, core::print::Output::cut_lists).size(), 5U);
    ASSERT_TRUE(shop.undo());
    EXPECT_TRUE(shop.document().snapshot()->parts.empty()); // one entry in the undo list
}

// R-WOOD-008 TC-2: C4 and C5.
TEST(cabinet, a_changed_panel_stays_changed_when_the_size_changes) {
    Workshop shop;
    run(shop, add("mill_w", "17 in"));
    run(shop, add("clear", "2 in"));
    run(shop, Workshop::cabinet("mill_w + 2*clear", "26 in", "27 in"));
    run(shop, command("edit_panel", {{"feature", text(shop.feature("bottom"))}, {"stock", sheet("plywood-1-2")}}));
    expect_size(shop.finished("bottom"), 20.08, 26, 0.46875);
    const auto mill = core::params::named(*shop.document().snapshot(), "mill_w")->id;
    run(shop, edit(mill, "20 in"));
    const auto all = shop.around(shop.bodies());
    EXPECT_NEAR(all[3] - all[0], 24, 1e-6);
    expect_size(shop.finished("top"), 23.08, 26, 0.71);
    expect_size(shop.finished("bottom"), 23.08, 26, 0.46875);
    EXPECT_EQ(*shop.part("bottom").member("stock")->member("id")->as<std::string>(), "plywood-1-2");
    EXPECT_LT(shop.overlaps(), CLEAR);
    const double whole = 26 * 27 * 0.71, groove = (27 - 0.71 - 0.46875) * 0.25 * 0.25;
    EXPECT_NEAR(shop.volume(shop.body("left")), whole - 26 * 0.25 * (0.71 + 0.46875) - groove, 0.001);
}

// R-WOOD-008 C5: an offset and a joint of one panel.
TEST(cabinet, one_panel_can_be_moved_and_joined_another_way) {
    Workshop shop;
    run(shop, Workshop::cabinet("21 in", "26 in", "27 in"));
    run(shop, command("edit_panel", {{"feature", text(shop.feature("top"))}, {"offset", text("1 in")}}));
    EXPECT_NEAR(shop.finished("top")[1], 27, 0.0005);
    EXPECT_NEAR(shop.around({shop.body("top")})[1], -1, 0.0005);
    const auto joint = *shop.part("bottom").member("joint")->as<std::string>();
    run(shop, command("edit_joint", {{"feature", text(joint)}, {"depth", text("3/8 in")}}));
    EXPECT_NEAR(shop.finished("bottom")[0], 20.205, 0.0005); // one of its two joints
    run(shop, command("edit_cabinet", {{"feature", text("cabinet-1")}, {"width", text("24 in")}}));
    EXPECT_NEAR(shop.finished("bottom")[0], 23.205, 0.0005);
    EXPECT_NEAR(shop.finished("top")[0], 23.08, 0.0005);
    EXPECT_NEAR(shop.finished("top")[1], 27, 0.0005);
    EXPECT_LT(shop.overlaps(), CLEAR);
}

// R-WOOD-008 C5: the front edge goes back too.
TEST(cabinet, a_panel_can_be_set_back) {
    Workshop shop;
    run(shop, Workshop::cabinet("21 in", "26 in", "27 in"));
    for (const auto &role : {"top", "left"}) {
        run(shop, command("edit_panel", {{"feature", text(shop.feature(role))}, {"offset", json::Value{-INCH}}}));
        EXPECT_NEAR(shop.finished(role)[1], 25, 0.0005) << role;
    }
    EXPECT_LT(shop.overlaps(), CLEAR);
}

// The window reads the previews on another thread.
TEST(cabinet, the_previews_can_be_read_apart) {
    for (const auto &name : {"cabinet_preview", "glue_up_preview"})
        EXPECT_TRUE(core::apart_views().contains(std::string(name))) << name;
}

// R-WOOD-008 C3: the grain of the sides runs upwards.
TEST(cabinet, the_grain_of_the_sides_runs_upwards) {
    Workshop shop;
    run(shop, Workshop::cabinet("21 in", "26 in", "27 in"));
    const auto cuts = stock::read_cuts(shop, json::Value{json::Object{}});
    EXPECT_EQ(schema::check(cuts, *schema::definition("view:stock_cuts")).value_or(""), "");
    const auto &list = *cuts.member("cuts")->as<json::Array>();
    ASSERT_EQ(list.size(), 5U);
    for (const auto &one : list) {
        const auto name = *one.member("name")->as<std::string>();
        ASSERT_TRUE(one.member("arrow")) << name;
        const double up = *(*one.member("arrow")->member("direction")->as<json::Array>())[2].as<double>();
        EXPECT_EQ(up, name == "Top" || name == "Bottom" ? 0 : 1) << name;
    }
}

// R-WOOD-008 TC-4: C7.
TEST(cabinet, a_size_without_room_inside_is_refused_with_the_smallest) {
    Workshop shop;
    const auto message = refusal(shop, Workshop::cabinet("1.4 in", "26 in", "27 in"));
    EXPECT_NE(message.find("1.42"), std::string::npos) << message;
    EXPECT_TRUE(shop.document().snapshot()->parts.empty());
    const auto preview = shop.read("cabinet_preview", {json::Object{{"command", text("add_cabinet")},
        {"args", {json::Object{{"width", text("1.4 in")}, {"depth", text("26 in")}, {"height", text("27 in")}}}}}});
    EXPECT_EQ(*preview.member("field")->as<std::string>(), "width");
    EXPECT_NE(refusal(shop, Workshop::cabinet("21 in", "1/4 in", "27 in")), "");
    EXPECT_NE(refusal(shop, Workshop::cabinet("21 in", "26 in", "1 in")), "");
}

// DLG-WOOD-01 S1.
TEST(cabinet, it_needs_a_sheet) {
    Workshop shop("softwood-2x4");
    EXPECT_EQ(refusal(shop, Workshop::cabinet("21 in", "26 in", "27 in")), "Pick a sheet stock first");
}

// A second cabinet stands beside the first one.
TEST(cabinet, a_second_one_stands_beside_the_first) {
    Workshop shop;
    run(shop, Workshop::cabinet("21 in", "26 in", "27 in"));
    run(shop, Workshop::cabinet("30 in", "24 in", "34.5 in"));
    EXPECT_NEAR(shop.around({"cabinet-2"})[0], 25, 0.0005);
    EXPECT_LT(shop.overlaps(), CLEAR);
}

// R-WOOD-009 TC-1: C1, C3, C4.
TEST(drawers, graduated_fronts_and_boxes_that_leave_room_for_the_slides) {
    Workshop shop;
    run(shop, Workshop::cabinet("21 in", "26 in", "27 in"));
    run(shop, Workshop::drawers(3, "graduated", "overlay", {{"slides", slide(22)}}));
    const std::array<double, 3> heights{26.08 * 3 / 12, 26.08 * 4 / 12, 26.08 * 5 / 12};
    for (int drawer = 1; drawer <= 3; ++drawer) {
        const auto role = std::to_string(drawer);
        const auto front = shop.around({shop.body(role + ".front")});
        EXPECT_NEAR(front[3] - front[0], 20.33, 0.001);
        EXPECT_NEAR(front[5] - front[2], heights[static_cast<std::size_t>(drawer - 1)], 0.001);
        const auto box = shop.around({shop.body(role + ".left"), shop.body(role + ".right"), shop.body(role + ".boxfront"), shop.body(role + ".boxback"),
                                      shop.body(role + ".bottom")});
        EXPECT_NEAR(box[3] - box[0], 18.58, 0.001);
        EXPECT_NEAR(box[4] - box[1], 22, 0.001);
        EXPECT_NEAR(box[5] - box[2], heights[static_cast<std::size_t>(drawer - 1)] - 1, 0.001);
    }
    EXPECT_LT(shop.overlaps(), CLEAR);
}

// R-WOOD-009 TC-2: C5, C6.
TEST(drawers, fronts_and_boxes_are_cut_and_slides_are_bought) {
    Workshop shop;
    run(shop, Workshop::cabinet("21 in", "26 in", "27 in"));
    run(shop, Workshop::drawers(3, "graduated", "overlay", {{"slides", slide(22)}}));
    const auto model = shop.document().snapshot();
    const auto plan = eval::plan_of(*model);
    std::map<std::string, int> count;
    for (const auto &body : plan.bodies)
        ++count[core::print::process_of(*model, plan, body)];
    EXPECT_EQ(count["cut"], 5 + 3 * 6);
    EXPECT_EQ(count["bought"], 3);
    EXPECT_EQ(shop.first().member("drawers")->member("slides")->as<json::Array>()->size(), 3U);
    EXPECT_EQ(*shop.part("2.left").member("stock")->member("id")->as<std::string>(), "plywood-1-2");
    EXPECT_EQ(*shop.part("2.bottom").member("stock")->member("id")->as<std::string>(), "plywood-1-4");
    run(shop, command("edit_cabinet", {{"feature", text("cabinet-1")}, {"width", text("24 in")}}));
    const auto box = shop.around({shop.body("3.left"), shop.body("3.right")});
    EXPECT_NEAR(box[3] - box[0], 21.58, 0.001);
    EXPECT_LT(shop.overlaps(), CLEAR);
}

// R-WOOD-009 TC-3: C2, C7.
TEST(drawers, slides_that_are_too_long_are_refused_with_the_longest_that_fits) {
    Workshop shop;
    run(shop, Workshop::cabinet("21 in", "20.5 in", "27 in")); // 20 in inside
    const json::Value choices{json::Array{slide(22), slide(18), slide(16)}};
    const auto message = refusal(shop, Workshop::drawers(2, "even", "overlay", {{"slides", slide(22)}, {"choices", choices}}));
    EXPECT_NE(message.find("22 1/2 in"), std::string::npos) << message;
    EXPECT_NE(message.find("18 in"), std::string::npos) << message;
    // The shipped slides are in the library, and the longest that fits is taken when none is named.
    run(shop, Workshop::drawers(2, "even"));
    EXPECT_EQ(*shop.first().member("drawers")->member("slide")->as<std::string>(), "18 in");
}

// R-WOOD-009 C2: the shelf has a slide of 22 in with 1/2 in of room on each side.
TEST(drawers, slides_are_in_the_library) {
    const auto all = cabinets::slides_in(library::builtin_library());
    const auto found = std::ranges::find_if(all, [](const json::Object &one) { return *one.at("size").as<std::string>() == "22 in"; });
    ASSERT_NE(found, all.end());
    EXPECT_NEAR(*found->at("gap").as<double>(), 0.5 * INCH, 1e-9);
    EXPECT_NEAR(*found->at("length").as<double>(), 22 * INCH, 1e-9);
    EXPECT_NEAR(*found->at("travel").as<double>(), 22 * INCH, 1e-9);
}

// R-WOOD-009 C4: inset fronts leave 1/8 in on every side.
TEST(drawers, inset_fronts_stay_inside_the_opening) {
    Workshop shop;
    run(shop, Workshop::cabinet("21 in", "26 in", "27 in"));
    run(shop, Workshop::drawers(2, "even", "inset", {{"slides", slide(20)}}));
    const auto top = shop.around({shop.body("1.front")}), low = shop.around({shop.body("2.front")});
    EXPECT_NEAR(top[3] - top[0], 19.58 - 0.25, 0.001);
    EXPECT_NEAR(top[5], 27 - 0.71 - 0.125, 0.001);
    EXPECT_NEAR(low[2], 0.71 + 0.125, 0.001);
    EXPECT_NEAR(top[2] - low[5], 0.125, 0.001);
    EXPECT_LT(shop.overlaps(), CLEAR);
}

// R-WOOD-009 C3: the number changes, and what was changed on the first drawer goes on.
TEST(drawers, more_drawers_are_like_the_first_and_fewer_take_their_parts_away) {
    Workshop shop;
    run(shop, Workshop::cabinet("21 in", "26 in", "27 in"));
    run(shop, Workshop::drawers(2, "even"));
    run(shop, command("edit_panel", {{"feature", text(shop.feature("1.bottom"))}, {"stock", sheet("plywood-1-2")}}));
    run(shop, command("edit_drawers", {{"feature", text("drawers-1")}, {"count", number(4)}}));
    EXPECT_EQ(shop.bodies().size(), 5U + 4 * 7);
    EXPECT_NEAR(shop.finished("4.bottom")[2], 0.46875, 0.0005);
    EXPECT_NEAR(shop.finished("2.bottom")[2], 0.25, /* as the copy that the back brought into the project */ 0.0005);
    EXPECT_LT(shop.overlaps(), CLEAR);
    run(shop, command("edit_drawers", {{"feature", text("drawers-1")}, {"count", number(1)}}));
    EXPECT_EQ(shop.bodies().size(), 5U + 7);
    EXPECT_NE(refusal(shop, Workshop::drawers(2, "even")), ""); // one set in a cabinet
}
