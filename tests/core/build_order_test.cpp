// The build order and the exploded view (R-WOOD-012).
#include "assembly_work.h"

#include <array>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace {

using namespace assembly_work;
using params_fixtures::refusal;
using params_fixtures::run;

std::array<double, 3> way_of(const json::Value &step, const char *name) {
    const auto &list = *step.member(name)->as<json::Array>();
    return {*list[0].as<double>(), *list[1].as<double>(), *list[2].as<double>()};
}

/** Whether any two parts overlap when each is moved by its whole offset. */
bool overlap_apart(const joint_work::Shop &shop, const json::Array &steps) {
    std::vector<std::array<std::array<double, 3>, 2>> boxes;
    for (const auto &step : steps) {
        const auto box = kernel::bounding_box(shop.shape(text_of(step, "body")));
        const auto by = way_of(step, "offset");
        boxes.push_back({{{box->low.x + by[0], box->low.y + by[1], box->low.z + by[2]}, {box->high.x + by[0], box->high.y + by[1], box->high.z + by[2]}}});
    }
    for (std::size_t i = 0; i < boxes.size(); ++i)
        for (std::size_t k = i + 1; k < boxes.size(); ++k) {
            bool all = true;
            for (std::size_t axis = 0; axis < 3; ++axis)
                all = all && boxes[i][0][axis] < boxes[k][1][axis] - 1e-6 && boxes[k][0][axis] < boxes[i][1][axis] - 1e-6;
            if (all)
                return true;
        }
    return false;
}

std::string order_command(const std::vector<std::string> &bodies) {
    json::Array list;
    for (const auto &one : bodies)
        list.push_back({one});
    return command("set_build_order", {{"bodies", {std::move(list)}}});
}

/** A drawer: a bottom in grooves on four sides, which only it holds together. */
struct Drawer : joint_work::Shop {
    std::vector<std::string> sides;
    std::string bottom;
    Drawer() {
        sides.push_back(board("Left side", {0, 0.5, 0}, {0.5, 15, 4}));
        sides.push_back(board("Right side", {15.5, 0.5, 0}, {0.5, 15, 4}));
        sides.push_back(board("Front", {0, 0, 0}, {16, 0.5, 4}));
        sides.push_back(board("Back", {0, 15.5, 0}, {16, 0.5, 4}));
        bottom = board("Bottom", {0.5, 0.5, 0.5}, {15, 15, 0.25});
        for (const auto &side : sides)
            run(*this, join("dado", side, bottom));
    }
};

// R-WOOD-012 TC-1: C1, C2
TEST(build_order, a_bookshelf_begins_with_a_side) {
    const Bookshelf shop;
    const auto all = steps(shop);
    EXPECT_EQ(names(all), (std::vector<std::string>{"Left side", "Shelf", "Shelf 2", "Shelf 3", "Right side"}));
    EXPECT_EQ(way_of(all[0], "offset"), (std::array<double, 3>{0, 0, 0}));
    for (std::size_t i = 1; i < all.size(); ++i) {
        const auto way = way_of(all[i], "way"), offset = way_of(all[i], "offset");
        EXPECT_NEAR(way[0], 1, 1e-9);
        EXPECT_NEAR(std::hypot(offset[1], offset[2]), 0, 1e-9);
        EXPECT_GE(offset[0], 18 * INCH - 1e-6); // half of 36 in, the longest side
        EXPECT_EQ(text_of(all[i], "warning"), "");
    }
    EXPECT_NEAR(way_of(all[1], "offset")[0], 18 * INCH, 1e-6);
    EXPECT_GT(way_of(all[4], "offset")[0], 18 * INCH + 1);
    EXPECT_FALSE(overlap_apart(shop, all));
    EXPECT_EQ(text_of(all[1], "onto"), "Left side");
}

// R-WOOD-012 TC-2: C3, C4
TEST(build_order, a_bottom_that_comes_last_does_not_go_in) {
    Drawer shop;
    auto wanted = shop.sides;
    wanted.push_back(shop.bottom);
    run(shop, order_command(wanted));
    const auto read = core::read(core::write(*shop.document().snapshot()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read));
    const core::Session again(core::Project{std::get<core::Model>(read), nullptr});
    const auto all = steps(again);
    EXPECT_EQ(names(all), (std::vector<std::string>{"Left side", "Right side", "Front", "Back", "Bottom"}));
    for (const auto *side : {"Left side", "Right side", "Front", "Back"})
        EXPECT_NE(text_of(all[4], "warning").find(side), std::string::npos) << text_of(all[4], "warning");
    EXPECT_TRUE(*look(again, "build_order").member("changed")->as<bool>());

    std::swap(wanted[3], wanted[4]);
    run(shop, order_command(wanted));
    const auto better = steps(shop);
    EXPECT_EQ(names(better), (std::vector<std::string>{"Left side", "Right side", "Front", "Bottom", "Back"}));
    for (const auto &one : better)
        EXPECT_EQ(text_of(one, "warning"), "") << text_of(one, "name");
    EXPECT_FALSE(overlap_apart(shop, better));
}

// R-WOOD-012: C3 (deleted parts go, new ones come last)
TEST(build_order, a_changed_order_follows_the_parts) {
    Drawer shop;
    auto wanted = shop.sides;
    wanted.push_back(shop.bottom);
    run(shop, order_command(wanted));
    shop.board("Handle", {6, -1, 1}, {4, 1, 1});
    EXPECT_EQ(names(steps(shop)).back(), "Handle");
    run(shop, command("delete_part", {{"part", {std::string("part-2")}}}));
    EXPECT_EQ(names(steps(shop)).front(), "Left side");
    EXPECT_EQ(std::ranges::count(names(steps(shop)), "Right side"), 0);
    EXPECT_NE(refusal(shop, order_command({"extrude-77"})), "");
}

// R-WOOD-012: C3, A-DOC-1
TEST(build_order, a_changed_order_is_one_step_of_undo) {
    Drawer shop;
    const auto before = core::write(*shop.document().snapshot());
    run(shop, order_command({shop.bottom, shop.sides[0]}));
    EXPECT_EQ(names(steps(shop)).front(), "Bottom");
    EXPECT_EQ(steps(shop).size(), 5u);
    const auto after = core::write(*shop.document().snapshot());
    ASSERT_TRUE(shop.undo());
    EXPECT_EQ(core::write(*shop.document().snapshot()), before);
    ASSERT_TRUE(shop.redo());
    EXPECT_EQ(core::write(*shop.document().snapshot()), after);
}

} // namespace
