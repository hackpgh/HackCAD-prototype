// The hole table of a view (R-DRW-008) and the callouts and simplified threads of holes (R-DRW-009).
#include "core/json.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "drawing_parts.h"
#include "drawing_work.h"
#include "hole_parts.h"
#include "sheet_work.h"

namespace {

using commands::make;
using namespace drawings;

struct Table : Sheet {
    explicit Table(const std::vector<std::string> &part, double scale = 1)
        : Sheet(part, scale, view_at("front", 100, 50) + "," + view_at("top", 100, 120), "A3") {}
    json::Value read() const { return sheet(model(), "sheet-1"); }
    std::string add_table(const std::string &view = "top") { return run(make("add_hole_table", R"({"sheet":"sheet-1","view":")" + view + "\"}")); }
    json::Value table() const {
        const auto all = array(read(), "holeTables");
        return all.empty() ? json::Value{json::Object{{"rows", {json::Array{}}}}} : all.front();
    }
    /** The rows as `A1 10 50 M5×0.8 THRU`. */
    std::vector<std::string> rows() const {
        std::vector<std::string> all;
        const auto table = this->table();
        for (const auto &row : array(table, "rows"))
            all.push_back(text(row, "tag") + " " + text(row, "x") + " " + text(row, "y") + " " + text(row, "size") + " " + text(row, "depth"));
        return all;
    }
};

/** C5: no tag covers another one, a visible straight edge, a label of a dimension or the table. */
void expect_clear(const Table &work) {
    const auto read = work.read();
    const auto table = work.table();
    const auto &rows = array(table, "rows");
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto &rect = *rows[i].member("rect");
        for (std::size_t j = 0; j < i; ++j)
            EXPECT_FALSE(overlap(rect, *rows[j].member("rect"))) << text(rows[i], "tag") << " and " << text(rows[j], "tag");
        for (const auto &dimension : array(read, "dimensions"))
            EXPECT_FALSE(overlap(rect, *dimension.member("rect"))) << text(rows[i], "tag") << " and " << text(dimension, "text");
        EXPECT_FALSE(overlap(rect, *table.member("rect")));
        for (const auto &view : array(read, "views"))
            for (const auto &line : visible_lines(view)) // upright and level ones
                EXPECT_FALSE(std::max(line[0], line[2]) > number(rect, "x") && std::min(line[0], line[2]) < number(rect, "x") + number(rect, "width") &&
                             std::max(line[1], line[3]) > number(rect, "y") && std::min(line[1], line[3]) < number(rect, "y") + number(rect, "height"))
                    << text(rows[i], "tag") << " lies on an edge";
    }
}

using Rows = std::vector<std::string>;

TEST(HoleTable, listsTheHolesOfAPlate) { // R-DRW-008 TC-1
    Table work(known_plate());
    ASSERT_EQ(work.add_table(), "ok");
    EXPECT_EQ(work.rows(), (Rows{"A1 10 10 M5×0.8 THRU", "A2 10 50 M5×0.8 THRU", "A3 90 10 M5×0.8 THRU", "A4 90 50 M5×0.8 THRU",
                                 "B1 40 30 ⌀6.6 ⌴⌀11 ↧6 THRU", "B2 60 30 ⌀6.6 ⌴⌀11 ↧6 THRU"}));
    expect_clear(work);
    const auto table = work.table();
    const auto &origin = *table.member("origin"); // C3: the lower left corner of a view of 100 x 60 round (100, 120)
    EXPECT_NEAR(number(origin, "x"), 50, CLOSE);
    EXPECT_NEAR(number(origin, "y"), 90, CLOSE);
    work.document.undo();
    EXPECT_EQ(work.read().member("holeTables")->as<json::Array>()->size(), 0U);
}

TEST(HoleTable, tagsStayWhenAHoleMovesOrChanges) { // R-DRW-008 TC-2
    Table work(plate({hole("tapped", R"("M5")", THROUGH, {{10, 10}}), hole("tapped", R"("M5")", THROUGH, {{90, 10}, {10, 50}, {90, 50}}),
                      hole("counterbore", R"("custom","diameter":6.6,"head":11,"headDepth":6)", THROUGH, {{40, 30}, {60, 30}})}));
    ASSERT_EQ(work.add_table(), "ok");
    work.good(make("edit_hole", R"({"feature":"hole-2",)" + positions({{90, 10}, {10, 50}, {80, 50}}) + "}"));
    work.good(make("edit_hole", R"({"feature":"hole-1","size":"M6"})"));
    const Rows changed{"A2 10 50 M5×0.8 THRU", "A3 90 10 M5×0.8 THRU", "A4 80 50 M5×0.8 THRU", "B1 40 30 ⌀6.6 ⌴⌀11 ↧6 THRU",
                       "B2 60 30 ⌀6.6 ⌴⌀11 ↧6 THRU", "C1 10 10 M6×1 THRU"};
    EXPECT_EQ(work.rows(), changed);
    expect_clear(work);
    // Without the first of three positions the others are counted anew by the step, and still keep their tags.
    work.good(make("edit_hole", R"({"feature":"hole-2",)" + positions({{10, 50}, {80, 50}}) + "}"));
    EXPECT_EQ(work.rows(), (Rows{"A2 10 50 M5×0.8 THRU", "A4 80 50 M5×0.8 THRU", "B1 40 30 ⌀6.6 ⌴⌀11 ↧6 THRU", "B2 60 30 ⌀6.6 ⌴⌀11 ↧6 THRU", "C1 10 10 M6×1 THRU"}));
    // A tag that was given is not given again to another hole.
    work.good(hole("tapped", R"("M5")", THROUGH, {{50, 50}}));
    EXPECT_EQ(work.rows()[2], "A5 50 50 M5×0.8 THRU");
    work.good(make("edit_hole", R"({"feature":"hole-1","size":"M5"})"));
    EXPECT_EQ(work.rows()[0], "A1 10 10 M5×0.8 THRU"); // as it was before
}

TEST(HoleTable, aViewWithoutHolesGetsNone) { // R-DRW-008 C7
    Table work(plate({}));
    EXPECT_EQ(work.add_table("front"), "No holes face this view");
    EXPECT_TRUE(array(work.read(), "holeTables").empty());
    EXPECT_EQ(work.add_table("side"), "`args.view` names no view of this sheet: side");
}

TEST(HoleTable, whichHolesFaceAView) { // R-DRW-008 C1, C4
    // From above: a blind hole from the top, not the one from below, and one that a circle of a sketch cut through.
    Table work(plate({hole("simple", R"("custom","diameter":8)", R"("depth":6)", {{20, 20}}),
                      hole("simple", R"("custom","diameter":5)", R"("depth":4)", {{60, -40}},
                           R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/start"})"),
                      make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" + circle("circle-1", 80, 30, 6) + R"(],"constraints":[]})"),
                      make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":10,"operation":"cut","body":"extrude-1"})")}));
    ASSERT_EQ(work.add_table(), "ok");
    EXPECT_EQ(work.rows(), (Rows{"A1 20 20 ⌀8 6", "B1 80 30 ⌀12 THRU"}));
    EXPECT_EQ(work.add_table(), "This view has a hole table already");
    work.good(make("remove_view", R"({"sheet":"sheet-1","view":"top"})"));
    EXPECT_TRUE(array(work.read(), "holeTables").empty());
}

TEST(HoleTable, measuredFromAPickedPoint) { // R-DRW-008 C3
    Table work(known_plate());
    ASSERT_EQ(work.add_table(), "ok");
    const auto corner = work.pick("top", [](const std::string &form, const auto &n) { return form == "point" && n[0] > 49 && n[1] > 29; });
    work.good(make("set_hole_origin", R"({"sheet":"sheet-1","table":"hole-table-1","of":)" + corner + "}"));
    EXPECT_EQ(work.rows()[0], "A1 -90 -50 M5×0.8 THRU");
    EXPECT_NEAR(number(*work.table().member("origin"), "x"), 150, CLOSE);
    work.good(make("set_hole_origin", R"({"sheet":"sheet-1","table":"hole-table-1"})"));
    EXPECT_EQ(work.rows()[0], "A1 10 10 M5×0.8 THRU");
}

TEST(HoleTable, isMovedAndRemoved) {
    Table work(known_plate());
    ASSERT_EQ(work.add_table(), "ok");
    work.good(make("move_hole_table", R"({"sheet":"sheet-1","table":"hole-table-1","at":{"x":200,"y":250}})"));
    const auto rect = *work.table().member("rect");
    EXPECT_NEAR(number(rect, "x"), 200, CLOSE);
    EXPECT_NEAR(number(rect, "y") + number(rect, "height"), 250, CLOSE);
    work.good(make("remove_hole_table", R"({"sheet":"sheet-1","table":"hole-table-1"})"));
    EXPECT_TRUE(array(work.read(), "holeTables").empty());
}

TEST(HoleTable, countsEveryCopyOfAPattern) {
    Table work(plate({hole("simple", R"("custom","diameter":5)", THROUGH, {{10, 10}}),
                      make("add_pattern", R"({"part":"part-1","items":"steps","steps":["hole-1"],"kind":"linear","direction1":[1,0,0],"count1":4,"spacing1":20})")}));
    ASSERT_EQ(work.add_table(), "ok");
    EXPECT_EQ(work.rows(), (Rows{"A1 10 10 ⌀5 THRU", "A2 30 10 ⌀5 THRU", "A3 50 10 ⌀5 THRU", "A4 70 10 ⌀5 THRU"}));
}

/** Puts what Import model dims offers on a sheet of a part. */
void import_sizes(commands::Work &work, const std::vector<std::string> &part) {
    for (const auto &command : part)
        work.good(command);
    work.good(add_sheet_of("A3", 1, view_at("front", 100, 50) + "," + view_at("top", 100, 120)));
    const auto plan = drawings::read(work.model(), "import_plan", R"({"sheet":"sheet-1"})");
    work.good(make("add_dimensions", R"({"sheet":"sheet-1","dimensions":)" + json::write(*plan.member("dimensions")) + "}"));
}

/** The callouts of holes on it, by their text. */
Rows callouts(const commands::Work &work) {
    Rows found;
    const auto read = sheet(work.model(), "sheet-1");
    for (const auto &one : array(read, "dimensions"))
        if (const auto &sources = array(one, "sources"); !sources.empty() && text(sources.front(), "size") == "hole")
            found.push_back(text(one, "text"));
    return found;
}

Rows callouts(const std::vector<std::string> &part, const std::string &units = "") {
    commands::Work work;
    if (!units.empty())
        work.good(make("set_units", R"({"units":")" + units + "\"}"));
    import_sizes(work, part);
    return callouts(work);
}

TEST(HoleCallout, fiveTexts) { // R-DRW-009 TC-1
    EXPECT_EQ(callouts(plate({hole("simple", R"("custom","diameter":6)", THROUGH, {{10, 10}, {90, 10}, {10, 50}, {90, 50}})})), (Rows{"4X ⌀6 THRU"}));
    EXPECT_EQ(callouts(plate({hole("tapped", R"("M5")", R"("depth":10)", {{50, 30}})}, 100, 60, 20)), (Rows{"M5×0.8 ↧10"}));
    EXPECT_EQ(callouts(plate({hole("tapped", R"("1/4")", THROUGH, {{50, 30}})}), "in_decimals"), (Rows{"1/4-20 UNC THRU"}));
    EXPECT_EQ(callouts(plate({hole("counterbore", R"("custom","diameter":6.6,"head":11,"headDepth":6)", THROUGH, {{50, 30}})})), (Rows{"⌀6.6 THRU\n⌴⌀11 ↧6"}));
    EXPECT_EQ(callouts(plate({hole("countersink", R"("custom","diameter":"0.19 in","head":"0.385 in","sinkAngle":82)", THROUGH, {{50, 30}})}), "in_decimals"),
              (Rows{"⌀0.190 THRU\n⌵⌀0.385 × 82°"}));
}

TEST(HoleCallout, followsItsPattern) { // R-DRW-009 TC-2
    commands::Work work;
    import_sizes(work, plate({hole("tapped", R"("M5")", R"("depth":10)", {{10, 10}}),
                              make("add_pattern", R"({"part":"part-1","items":"steps","steps":["hole-1"],"kind":"linear","direction1":[1,0,0],"count1":4,"spacing1":15})")}, 100, 60, 20));
    EXPECT_EQ(callouts(work), (Rows{"4X M5×0.8 ↧10"}));
    work.good(make("edit_pattern", R"({"feature":"pattern-1","count1":6})"));
    work.good(make("edit_hole", R"({"feature":"hole-1","size":"M6","depth":12})"));
    EXPECT_EQ(callouts(work), (Rows{"6X M6×1 ↧12"}));
}

/** The thread lines of a view, with their numbers from its middle. */
std::vector<std::pair<std::string, std::vector<double>>> threads(const json::Value &view, const std::string &style) {
    std::vector<std::pair<std::string, std::vector<double>>> all;
    for (const auto &one : array(view, "threads"))
        if (text(one, "style") == style) {
            std::vector<double> numbers;
            for (const auto &n : array(one, "numbers"))
                numbers.push_back(*n.as<double>());
            all.emplace_back(text(one, "form"), numbers);
        }
    return all;
}

TEST(SimplifiedThread, fromAboveAndCutOpen) { // R-DRW-009 TC-3
    Table work(plate({hole("tapped", R"("M5")", R"("depth":10)", {{50, 30}})}, 100, 60, 20));
    const auto top = view(work.read(), "top");
    const auto arcs = threads(top, "thread");
    ASSERT_EQ(arcs.size(), 1U);
    EXPECT_EQ(arcs[0].first, "arc");
    EXPECT_NEAR(arcs[0].second[2], 2.5, CLOSE);
    EXPECT_NEAR(std::abs(arcs[0].second[4] - arcs[0].second[3]) * 180 / std::numbers::pi, 270, 5);
    const auto drill = std::count_if(array(top, "lines").begin(), array(top, "lines").end(), [](const auto &line) {
        return text(line, "form") == "circle" && text(line, "style") == "visible" && std::abs(*array(line, "numbers")[2].template as<double>() - 2.1) < CLOSE;
    });
    EXPECT_EQ(drill, 1);
    // From the side the thread is hidden, and so are its lines.
    EXPECT_EQ(threads(view(work.read(), "front"), "thread").size(), 0U);
    EXPECT_EQ(threads(view(work.read(), "front"), "hidden").size(), 2U);
    work.good(make("add_section", R"({"sheet":"sheet-1","view":"top","from":{"x":40,"y":120},"to":{"x":160,"y":120},"at":{"x":250,"y":60}})"));
    const auto lines = threads(view(work.read(), "section-A"), "thread");
    ASSERT_EQ(lines.size(), 2U);
    for (const auto &[form, n] : lines) {
        EXPECT_EQ(form, "line");
        EXPECT_NEAR(std::hypot(n[2] - n[0], n[3] - n[1]), 10, CLOSE);
        EXPECT_NEAR(n[0], n[2], CLOSE);
    }
    EXPECT_NEAR(std::abs(lines[0].second[0] - lines[1].second[0]), 5, CLOSE);
}

} // namespace
