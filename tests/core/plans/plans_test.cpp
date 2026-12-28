// The printed plans (R-WOOD-019): which sheets there are, what they show and what the project keeps of them.
#include "../turning_work.h"
#include "plans_work.h"

#include <gtest/gtest.h>

using namespace plans_work;
using Lines = std::vector<std::string>;

// trace: R-WOOD-019.TC-1, C1, C2, C3, C5
TEST(plans, a_bookshelf_has_seven_pages) {
    const Bookshelf shelf;
    const auto plans = shelf.plans({{"project", text("Bookshelf")}});
    const auto &pages = list(plans, "pages");
    ASSERT_EQ(titles(plans), (Lines{"Overall", "Exploded", "Side", "Shelf", "Joinery details", "Cut list", "Sheet layout"}));
    for (std::size_t i = 0; i < pages.size(); ++i) {
        EXPECT_EQ(number(pages[i], "sheet"), i + 1);
        EXPECT_EQ(number(pages[i], "of"), 7U);
    }
    EXPECT_EQ(cell(pages[0], "sheet"), "Sheet 1 of 7");
    EXPECT_EQ(cell(pages[0], "project"), "Bookshelf");
    EXPECT_TRUE(has(sizes(pages[0]), "25 1/2"));
    EXPECT_TRUE(has(sizes(pages[0]), "11 1/4"));
    EXPECT_TRUE(has(sizes(pages[0]), "36"));
    EXPECT_EQ(list(pages[1], "rings").size(), 5U);
    EXPECT_EQ(cell(pages[2], "quantity"), "2");
    EXPECT_EQ(cell(pages[3], "quantity"), "3");
    EXPECT_TRUE(has(sizes(pages[2]), "36"));
    EXPECT_TRUE(has(sizes(pages[2]), "11 1/4"));
    EXPECT_TRUE(has(sizes(pages[3]), "24 1/2"));
    EXPECT_NE(words(pages[4]).find("Dado · Side and Shelf"), std::string::npos) << words(pages[4]);
    EXPECT_NE(words(pages[4]).find("Used 6 times"), std::string::npos) << words(pages[4]);
    EXPECT_EQ(list(pages[4], "views").size(), 2U);
    EXPECT_EQ(word(pages[5], "form"), "table");
    EXPECT_EQ(word(pages[6], "form"), "layout");
}

// trace: R-WOOD-019.TC-2, C4, C6
TEST(plans, the_choice_is_kept_and_the_sheets_follow_the_model) {
    CoffeeTable table;
    EXPECT_EQ(sheets(table.plans({{"counted", {true}}})), (Lines{"Overall 1", "Exploded 1", "Top 1", "Leg 1", "Rail 1", "Stretcher 1", "Joinery details 1", "Cut list 1", "Leg 1:1 2"}));
    table.choose({{"leftOut", {json::Array{text("part:" + table.top), text("part:" + table.rail), text("part:" + table.stretcher), text("cut_list"), text("template:" + table.leg)}}}});
    auto back = core::read(core::write(*table.document().snapshot()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(back));
    auto &model = std::get<core::Model>(back);
    model.units = table.document().snapshot()->units; // a file keeps these two beside the document
    model.type = model.based_on = table.document().snapshot()->type;
    core::Session again{core::Project{std::move(model), nullptr}};
    for (const std::string length : {"44", "48"}) {
        if (length == "48")
            params_fixtures::run(again, command("edit_parameter", {{"parameter", {again.document().snapshot()->parameters.front()->id}}, {"formula", text("48 in")}}));
        const auto plans = read(*again.document().snapshot());
        EXPECT_EQ(titles(plans), (Lines{"Overall", "Exploded", "Leg", "Joinery details"}));
        EXPECT_TRUE(has(sizes(list(plans, "pages")[0]), length));
        EXPECT_NE(words(list(plans, "pages")[2]).find("1:1 template"), std::string::npos) << words(list(plans, "pages")[2]);
    }
}

// trace: R-WOOD-019.C4
TEST(plans, the_page_of_a_part_names_the_sheets_of_its_template) {
    const CoffeeTable table;
    const auto plans = table.plans();
    const auto &pages = list(plans, "pages");
    ASSERT_EQ(pages.size(), 10U);
    EXPECT_NE(words(pages[3]).find("1:1 template: sheets 9 and 10"), std::string::npos) << words(pages[3]);
    EXPECT_EQ(words(pages[2]).find("template"), std::string::npos);
    EXPECT_EQ(word(pages[8], "form"), "tile");
    EXPECT_NE(words(pages[8]).find("Sheet 10 is"), std::string::npos) << words(pages[8]);
    EXPECT_NE(words(pages[9]).find("Sheet 9 is"), std::string::npos) << words(pages[9]);
    EXPECT_EQ(cut_list_work::number(list(pages[8], "views")[0], "scale"), 1);
}

// trace: R-WOOD-019.C4, R-WOOD-014
TEST(plans, a_turned_part_brings_its_turning_template) {
    turning_work::Lathe lathe;
    lathe.start();
    lathe.draw(turning_work::LEG, turning_work::STATIONS);
    params_fixtures::run(lathe, command("add_turning", {{"sketch", text("sketch-1")}}));
    const auto plans = read(*lathe.document().snapshot());
    ASSERT_EQ(sheets(plans).back(), "Leg 1:1 2");
    const auto &pages = list(plans, "pages");
    EXPECT_EQ(word(pages.back(), "form"), "turning");
    EXPECT_NE(plans.member("turned")->member("stock_cut-1"), nullptr);
}

// trace: R-WOOD-019.C6, C7
TEST(plans, the_order_and_what_is_left_out_can_be_tried_before_they_are_kept) {
    Bookshelf shelf;
    json::Array order{text("exploded")};
    const auto counted = shelf.plans({{"counted", {true}}});
    for (const auto &one : list(counted, "sheets"))
        if (word(one, "key") != "exploded")
            order.push_back(*one.member("key"));
    const json::Object choice{{"paper", text("Tabloid")}, {"order", {std::move(order)}}, {"leftOut", {json::Array{text("sheet_layout")}}}};
    const auto tried = shelf.plans({{"choice", {choice}}});
    EXPECT_EQ(titles(tried).front(), "Exploded");
    EXPECT_EQ(word(tried, "paper"), "Tabloid");
    EXPECT_EQ(list(tried, "pages").size(), 6U);
    EXPECT_EQ(titles(shelf.plans()).front(), "Overall");
    shelf.choose(choice);
    EXPECT_EQ(titles(shelf.plans()), titles(tried));
    EXPECT_EQ(params_fixtures::refusal(shelf, command("set_plan_set", choice)), "The plan set is like that already.");
}

// trace: R-WOOD-019.C3
TEST(plans, a_long_cut_list_goes_on_on_another_page) {
    Shop shop;
    shop.use("maple-4-4");
    for (int i = 0; i < 45; ++i)
        shop.cut("Slat " + std::to_string(i + 1), std::to_string(10 + i) + " in", "2 in");
    json::Array left_out;
    const auto counted = shop.plans({{"counted", {true}}});
    for (const auto &one : list(counted, "sheets"))
        if (word(one, "kind") != "cut_list")
            left_out.push_back(*one.member("key"));
    const auto plans = shop.plans({{"choice", {json::Object{{"leftOut", {left_out}}}}}});
    const auto &pages = list(plans, "pages");
    ASSERT_EQ(pages.size(), 2U);
    EXPECT_EQ(list(pages[0], "rows").size() + list(pages[1], "rows").size(), 46U); // and the name of the stock
}

// trace: R-FAB-002.C2, R-WOOD-019.C1
TEST(plans, what_is_not_cut_has_no_page) {
    Shop shop;
    const auto a = shop.board("Panel", {0, 0, 0}, {20, 10, 0.75}), b = shop.board("Handle", {0, 0, 5}, {4, 1, 1}), c = shop.board("Wall", {0, 12, 0}, {40, 1, 40}),
               d = shop.board("Knob", {0, 0, 10}, {2, 2, 2});
    shop.process(b, "bought");
    shop.process(c, "ref");
    shop.process(d, "print");
    const auto plans = shop.plans();
    EXPECT_EQ(titles(plans), (Lines{"Overall", "Exploded", "Panel", "Cut list"}));
    EXPECT_EQ(list(list(plans, "pages")[1], "rings").size(), 3U); // the wall is only there to measure against
    shop.process(a, "ref");
    shop.process(d, "ref");
    EXPECT_EQ(word(shop.plans(), "problem"), "Make a part first");
}

// trace: R-WOOD-019.TC-4, C8
TEST(plans, parts_that_cannot_be_computed_are_named) {
    Bookshelf shelf;
    EXPECT_EQ(shelf.plans().member("unfinished"), nullptr);
    params_fixtures::run(shelf, command("edit_extrude", {{"feature", text(shelf.bodies.back())}, {"distance", {23.5 * 25.4}}}));
    const auto plans = shelf.plans();
    EXPECT_EQ(titles(plans), (Lines{"Overall", "Exploded", "Side", "Shelf", "Joinery details", "Cut list", "Sheet layout"}));
    ASSERT_NE(plans.member("unfinished"), nullptr);
    EXPECT_EQ(list(plans, "unfinished").size(), 2U);
    EXPECT_GT(cut_list_work::number(plans, "places"), 0);
}

// trace: R-WOOD-019.C1
TEST(plans, a_mirrored_part_is_another_part) {
    Shop shop;
    const auto a = shop.board("Rail", {0, 0, 0}, {20, 4, 0.75}), b = shop.board("Rail 2", {0, 10, 0}, {20, 4, 0.75}), c = shop.board("End", {3, 0, 0.75}, {0.75, 2.5, 6}),
               d = shop.board("End 2", {3, 11.5, 0.75}, {0.75, 2.5, 6}), e = shop.board("Rail 3", {0, 20, 0}, {20, 4, 0.75}), f = shop.board("End 3", {3, 20, 0.75}, {0.75, 2.5, 6});
    for (const auto &[rail, end] : {std::pair{a, c}, std::pair{b, d}, std::pair{e, f}})
        params_fixtures::run(shop, shop.join("dado", rail, end));
    EXPECT_TRUE(has(sheets(shop.plans({{"counted", {true}}})), "Rail 1"));
    EXPECT_TRUE(has(sheets(shop.plans({{"counted", {true}}})), "Rail 2 1"));
    EXPECT_TRUE(has(sheets(shop.plans({{"counted", {true}}})), "End 1"));
}

// trace: R-WOOD-019.C2
TEST(plans, the_units_of_the_project_count) {
    CoffeeTable table;
    params_fixtures::run(table, command("set_units", {{"units", text("mm")}}));
    const auto plans = table.plans();
    const auto &page = list(plans, "pages")[0];
    EXPECT_TRUE(has(sizes(page), "1117.6"));
    EXPECT_EQ(cell(page, "projection"), "First angle");
    EXPECT_NE(words(list(plans, "pages")[8]).find("25 mm"), std::string::npos) << words(list(plans, "pages")[8]);
}

// trace: R-WOOD-019.C1
TEST(plans, a_read_can_be_stopped) {
    const Bookshelf shelf;
    int asked = 0;
    const auto result = plans::apart_views().front().read(*shelf.document().snapshot(), {json::Object{}}, [&] { return ++asked > 20; });
    ASSERT_NE(result.member("stopped"), nullptr);
}
