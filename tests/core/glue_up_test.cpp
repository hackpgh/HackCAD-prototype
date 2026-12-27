// A panel glued up from boards (R-WOOD-010).
#include "cabinet_work.h"
#include "core/print/process.h"
#include "core/stock/glue_up.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

using namespace cabinet_work;
using params_fixtures::refusal;
using params_fixtures::run;

namespace {

json::Value viewed(const core::Session &session, const std::string &name, const json::Value &args = {json::Object{}}) {
    for (const auto &one : stock::glue_up_views())
        if (one.name == name) {
            const auto result = one.read(session, args);
            EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "");
            EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result);
            return result;
        }
    throw std::runtime_error("no view " + name);
}

std::vector<double> widths(const json::Value &panel) {
    std::vector<double> all;
    for (const auto &board : *panel.member("boards")->as<json::Array>())
        all.push_back(*board.member("width")->as<double>() / INCH);
    return all;
}

void expect_widths(const json::Value &panel, const std::vector<double> &wanted) {
    const auto all = widths(panel);
    ASSERT_EQ(all.size(), wanted.size());
    for (std::size_t i = 0; i < all.size(); ++i)
        EXPECT_NEAR(all[i], wanted[i], 0.001) << i;
}

std::string panel(const std::string &length, const std::string &width, json::Object more = {}) {
    more.insert_or_assign("length", text(length));
    more.insert_or_assign("width", text(width));
    return command("add_glue_up", std::move(more));
}

/** A project with walnut 4/4 milled to 3/4 in. */
struct Walnut : Workshop {
    Walnut() : Workshop(WALNUT) {
        run(*this, command("change_stock", {{"id", text(WALNUT)}, {"milled", {json::Object{{"kind", text("thickness")}, {"formula", text("3/4 in")}}}}}));
    }
    static constexpr const char *WALNUT = "walnut-4-4";
};

json::Array panels(const core::Session &session) { return *viewed(session, "glue_ups").member("panels")->as<json::Array>(); }

} // namespace

// R-WOOD-010 TC-1: C1, C2, C4.
TEST(glue_up, as_few_boards_of_one_width_as_do) {
    Walnut shop;
    run(shop, panel("44 in", "22 in", {{"board", text("5.5 in")}, {"name", text("Top")}}));
    const auto all = panels(shop);
    ASSERT_EQ(all.size(), 1U);
    expect_widths(all[0], {5.5, 5.5, 5.5, 5.5});
    EXPECT_NEAR(*all[0].member("length")->as<double>() / INCH, 44, 0.001);
    EXPECT_NEAR(*all[0].member("thickness")->as<double>() / INCH, 0.75, 0.001);
    EXPECT_EQ(*all[0].member("text")->as<std::string>(), "4 boards, 5 1/2 in each");
    std::string rings;
    for (const auto &board : *all[0].member("boards")->as<json::Array>())
        rings += *board.member("rings")->as<std::string>() + " ";
    EXPECT_EQ(rings, "up down up down ");
    EXPECT_EQ(shop.bodies().size(), 1U);
    const auto size = shop.size("glue_up-1");
    EXPECT_NEAR(size[0], 44, 0.001);
    EXPECT_NEAR(size[1], 22, 0.001);
    EXPECT_EQ(core::print::bodies_for(*shop.document().snapshot(), core::print::Output::cut_lists).size(), 1U);
}

// R-WOOD-010 TC-2: C3, C5.
TEST(glue_up, a_joint_can_be_moved_and_pieces_are_split_again) {
    Walnut shop;
    run(shop, panel("44 in", "22 in", {{"board", text("5.5 in")}}));
    const auto moved = [](double by) {
        return command("edit_glue_up", {{"feature", text("glue_up-1")},
                                        {"moved", {json::Array{json::Value{0.0}, json::Value{by * INCH}, json::Value{0.0}}}}});
    };
    run(shop, moved(1));
    expect_widths(panels(shop)[0], {5.5, 6.5, 4.5, 5.5});
    EXPECT_NE(refusal(shop, moved(5)).find("1 in"), std::string::npos);
    expect_widths(panels(shop)[0], {5.5, 6.5, 4.5, 5.5});
    // Split across its width, 14 in from the front: the front plane looks towards the viewer.
    run(shop, command("add_split", {{"part", text("part-1")}, {"body", text("glue_up-1")}, {"plane", text("front")}, {"offset", json::Value{-14 * INCH}}}));
    const auto pieces = panels(shop);
    ASSERT_EQ(pieces.size(), 2U);
    auto one = widths(pieces[0]), other = widths(pieces[1]);
    if (one.size() < other.size())
        std::swap(one, other);
    ASSERT_EQ(one.size(), 3U);
    ASSERT_EQ(other.size(), 2U);
    EXPECT_NEAR(one[0], 14.0 / 3, 0.001);
    EXPECT_NEAR(other[0], 4, 0.001);
}

// R-WOOD-010 C1: a dressed board is no wider than it is, a rough one can be.
TEST(glue_up, a_dressed_board_has_its_own_width) {
    Workshop shop("softwood-1x6");
    EXPECT_NE(refusal(shop, panel("44 in", "22 in", {{"board", text("7 in")}})).find("5 1/2 in"), std::string::npos);
    run(shop, panel("44 in", "22 in"));
    expect_widths(panels(shop)[0], {5.5, 5.5, 5.5, 5.5});
}

// SCR-WOOD-05 S1 and S2, and the preview.
TEST(glue_up, the_preview_says_what_comes_out) {
    Walnut shop;
    const auto preview = [&](const std::string &width) {
        return viewed(shop, "glue_up_preview", {json::Object{{"args", {json::Object{{"length", text("44 in")}, {"width", text(width)}, {"board", text("5.5 in")}}}}}});
    };
    EXPECT_EQ(*preview("22 in").member("hint")->as<std::string>(), "Alternating rings keep the top flatter");
    EXPECT_EQ(*preview("5 in").member("hint")->as<std::string>(), "One board is wide enough");
    expect_widths(preview("5 in"), {5});
    EXPECT_TRUE(shop.document().snapshot()->parts.empty());
    EXPECT_TRUE(preview("0 in").member("problem"));
    Workshop sheets;
    EXPECT_EQ(refusal(sheets, panel("44 in", "22 in")), "Pick a lumber stock first");
}
