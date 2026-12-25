// Bringing the sizes of the model into a drawing (R-DRW-005): each driving size once in a view that shows it, labels that keep
// clear of one another, what is listed instead, and doing it again.
#include "core/drawing/dimension_room.h"
#include "core/json.h"
#include "core/model.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "drawing_parts.h"
#include "drawing_work.h"

namespace {

using commands::make;
using namespace drawings;

/** The sources of a list of dimensions, each as `sketch-1/size-1`, as often as it is there. */
std::multiset<std::string> sources_of(const json::Array &dimensions) {
    std::multiset<std::string> all;
    for (const auto &one : dimensions)
        for (const auto &source : array(one, "sources"))
            all.insert(text(source, "feature") + "/" + text(source, "size"));
    return all;
}
std::multiset<std::string> listed(const json::Value &plan) {
    std::multiset<std::string> all;
    for (const auto &one : array(plan, "unplaced"))
        all.insert(text(*one.member("source"), "feature") + "/" + text(*one.member("source"), "size"));
    return all;
}

struct Import : commands::Work {
    json::Value plan() const { return drawings::read(model(), "import_plan", R"({"sheet":"sheet-1"})"); }
    /** Imports in one step, as the button does; gives what could not be placed. */
    json::Value import() {
        const auto made = plan();
        if (!array(made, "dimensions").empty())
            good(make("add_dimensions", R"({"sheet":"sheet-1","dimensions":)" + json::write(*made.member("dimensions")) + "}"));
        return made;
    }
    json::Array dimensions() const { return array(sheet(model(), "sheet-1"), "dimensions"); }
};

/** C3: no two labels share room, and no label lies over a visible straight edge of its view or of another. */
void expect_clear(const core::Model &model) {
    const auto read = sheet(model, "sheet-1");
    const auto &all = array(read, "dimensions");
    for (std::size_t i = 0; i < all.size(); ++i) {
        const auto &rect = *all[i].member("rect");
        for (std::size_t j = 0; j < i; ++j)
            EXPECT_FALSE(overlap(rect, *all[j].member("rect"))) << text(all[i], "text") << " and " << text(all[j], "text");
        const double left = number(rect, "x"), low = number(rect, "y"), right = left + number(rect, "width"), high = low + number(rect, "height");
        for (const auto &one : array(read, "views"))
            for (const auto &line : visible_lines(one))
                for (int k = 0; k <= 200; ++k) {
                    const double x = line[0] + (line[2] - line[0]) * k / 200, y = line[1] + (line[3] - line[1]) * k / 200;
                    ASSERT_FALSE(x > left && x < right && y > low && y < high) << text(all[i], "text") << " covers an edge at " << x << ", " << y;
                }
    }
}

/** The router table top of scenario S3. */
Import s3() {
    Import work;
    for (const auto &command : router_table())
        work.good(command);
    return work;
}

// Without a section the depths that no view shows are listed.
TEST(dimension_import, the_router_table_without_a_section) {
    auto work = s3();
    work.good(add_sheet_of("Tabloid", 0.25, view_at("top", 105, 190) + "," + view_at("bottom", 105, 70) + "," + view_at("iso", 330, 200)));
    const auto plan = work.import();
    const auto placed = sources_of(work.dimensions()), rest = listed(plan);
    for (const auto *one : {"sketch-1/width", "sketch-1/depth", "sketch-2/slot", "sketch-2/slot2", "sketch-2/left", "sketch-2/right", "sketch-3/opening",
                            "sketch-4/recess", "hole-1/hole"})
        EXPECT_EQ(placed.count(one), 1U) << one << " in " << json::write(plan);
    for (const auto *depth : {"extrude-1/distance", "extrude-2/distance", "extrude-3/distance", "extrude-4/distance"}) {
        EXPECT_EQ(placed.count(depth), 0U) << depth;
        EXPECT_EQ(rest.count(depth), 1U) << depth;
    }
    std::size_t callouts = 0;
    for (const auto &one : work.dimensions())
        if (sources_of({one}).contains("hole-1/hole")) {
            ++callouts;
            EXPECT_TRUE(text(one, "text").starts_with("4X")) << text(one, "text");
        }
    EXPECT_EQ(callouts, 1U);
    expect_clear(work.model());
}

// R-DRW-005 TC-1: with a section through the opening every size of the part is on the sheet once.
TEST(dimension_import, the_router_table_gets_each_size_once) {
    auto work = s3();
    work.good(add_sheet_of("Tabloid", 0.25, view_at("top", 105, 190) + "," + view_at("bottom", 105, 70) + "," + view_at("iso", 330, 200)));
    work.good(commands::make("add_section", R"({"sheet":"sheet-1","view":"top","from":{"x":30,"y":190},"to":{"x":180,"y":190},"at":{"x":105,"y":125}})"));
    const auto plan = work.import();
    const auto placed = sources_of(work.dimensions());
    for (const auto *one : {"sketch-1/width", "sketch-1/depth", "sketch-2/slot", "sketch-2/slot2", "sketch-2/left", "sketch-2/right", "sketch-3/opening",
                            "sketch-4/recess", "hole-1/hole", "extrude-1/distance", "extrude-2/distance", "extrude-4/distance"})
        EXPECT_EQ(placed.count(one), 1U) << one << " in " << json::write(plan);
    expect_clear(work.model());
}

// C1: the same with a view from the front, which shows the depths.
TEST(dimension_import, a_view_from_the_side_takes_the_depths) {
    auto work = s3();
    work.good(add_sheet_of("Tabloid", 0.25, view_at("top", 120, 180) + "," + view_at("front", 120, 60)));
    const auto plan = work.import();
    const auto placed = sources_of(work.dimensions());
    for (const auto *depth : {"extrude-1/distance", "extrude-2/distance", "extrude-4/distance"})
        EXPECT_EQ(placed.count(depth), 1U) << depth << " in " << json::write(plan);
    expect_clear(work.model());
}

/** A block of 30 x 30 x 10 whose sketch has as many circles for construction as asked for, each with a size, and references. */
Import crowded(int circles, int references) {
    Import work;
    work.good(commands::part("Block"));
    std::string more, rules = size_rule("width", "length", ref("line-1"), 30) + "," + size_rule("depth", "length", ref("line-2"), 30);
    for (int i = 0; i < circles + references; ++i) {
        const auto id = "circle-" + std::to_string(i + 1);
        const double radius = 0.5 + 0.03 * i;
        more += "," + circle(id, 3 + 4 * (i % 7), 3 + 4 * (i / 7), radius, true);
        rules += "," + size_rule((i < circles ? "size-" : "reference-") + std::to_string(i + 1), "diameter", ref(id), 2 * radius, i < circles);
    }
    work.good(outline({{0, 0}, {30, 0}, {30, 30}, {0, 30}}, rules, more));
    work.good(make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":10})"));
    return work;
}

// R-DRW-005 TC-2 with the model: 40 driving sizes and 2 references into one view of 30 mm. Which faces are machined comes with #87.
TEST(dimension_import, what_has_no_room_is_listed) {
    auto work = crowded(37, 2);
    work.good(add_sheet_of("A4", 1, view_at("top", 100, 120)));
    const auto plan = work.import();
    const auto placed = sources_of(work.dimensions()), rest = listed(plan);
    EXPECT_EQ(placed.size() + rest.size(), 40U);
    EXPECT_GT(placed.size(), 5U);
    for (const auto &one : placed) {
        EXPECT_FALSE(rest.contains(one)) << one;
        EXPECT_EQ(placed.count(one), 1U) << one;
    }
    for (const auto &all : {placed, rest})
        for (const auto &one : all)
            EXPECT_EQ(one.find("reference"), std::string::npos) << one;
    for (const auto &one : array(plan, "unplaced"))
        EXPECT_FALSE(text(one, "reason").empty() || text(one, "name").empty() || text(one, "text").empty()) << json::write(one);
    expect_clear(work.model());
}

// R-DRW-005 C5 and TC-2 where labels get their places: those of machined faces go first, so they are never what is left over.
TEST(dimension_import, machined_faces_go_first) {
    using namespace core::drawing;
    const OnPaper paper{.x = 60, .y = 60, .scale = 1, .middle = {15, 15}};
    std::vector<Wish> wishes;
    for (int i = 0; i < 40; ++i) {
        const double length = 5 + 0.5 * i;
        Measured measured{.first = {{0, 0}}, .second = {{length, 0}}, .way = {1, 0}, .value = length};
        if (i % 2)
            measured = {.first = {{0, 0}}, .second = {{0, length}}, .way = {0, 1}, .value = length};
        wishes.push_back({.measured = measured, .text = std::to_string(i), .view = 0, .paper = paper, .machined = i >= 35});
    }
    std::stable_sort(wishes.begin(), wishes.end(), goes_before);
    Room room{.border = {0, 0, 120, 120}, .views = {{45, 45, 30, 30}}, .labels = {}, .edges = {}, .lines = {}, .extensions = {}};
    int placed = 0, machined = 0;
    for (const auto &wish : wishes)
        if (find_room(room, wish)) {
            ++placed;
            machined += wish.machined;
        }
    EXPECT_EQ(machined, 5);
    EXPECT_GT(placed, 5);
    EXPECT_LT(placed, 40);
}

// R-DRW-005 C3: lengths outside the outline, the first 10 mm from it and the next 8 mm further, at any scale.
TEST(dimension_import, lengths_stack_on_tracks) {
    auto work = crowded(0, 0);
    work.good(add_sheet_of("A4", 2, view_at("front", 100, 120)));
    work.import();
    const auto all = work.dimensions();
    ASSERT_FALSE(all.empty());
    for (const auto &one : all) {
        const auto &line = *array(one, "dimensionLines").front().as<json::Array>();
        const double x = *line[0].as<double>(), y = *line[1].as<double>();
        const double away = std::max({70 - x, x - 130, 110 - y, y - 130});
        EXPECT_NEAR(std::fmod(away - 10, 8), 0, CLOSE) << text(one, "text") << " is " << away << " from the outline";
    }
}

// R-DRW-005 TC-3: only what is new comes when it is done again, and one undo takes that back.
TEST(dimension_import, again_brings_only_what_is_new) {
    auto work = crowded(3, 0);
    work.good(add_sheet_of("A4", 1, view_at("front", 60, 60) + "," + view_at("top", 60, 130)));
    work.import();
    ASSERT_EQ(work.dimensions().size(), 6U);
    EXPECT_TRUE(array(work.plan(), "dimensions").empty());
    work.good(make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":6,"through":true,"face":)"
                               R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"positions":[{"x":24,"y":24}]})"));
    work.import();
    EXPECT_EQ(work.dimensions().size(), 7U);
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(work.dimensions().size(), 6U);
}

} // namespace
