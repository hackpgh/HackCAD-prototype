// Dimensions of drawing sheets (R-DRW-004): what picks measure, how they follow the model, what is shown when what they measure
// is gone, and how a label is written.
#include "core/drawing/dimensions.h"
#include "core/json.h"
#include "core/model.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "drawing_parts.h"
#include "drawing_work.h"

namespace {

using commands::make;
using namespace drawings;

/** A part on a sheet at 1:2 with a top view, a front view and an isometric one. */
struct Sheet : commands::Work {
    explicit Sheet(const std::vector<std::string> &part, const std::string &scale = "0.5") {
        for (const auto &command : part)
            good(command);
        good(make("add_sheet", R"({"parts":["part-1"],"size":"A4","projection":"third","layout":"plain","scale":)" + scale +
                                   R"(,"views":[{"kind":"front","x":80,"y":60},{"kind":"top","x":80,"y":130},{"kind":"iso","x":220,"y":140}]})"));
    }

    /** The name of what can be picked in a view and passes a test of its form and numbers on paper; the numbers from its middle. */
    template <typename Test> std::string pick(const std::string &kind, Test test) const {
        const auto edges = drawings::read(model(), "sheet_edges", R"({"sheet":"sheet-1"})");
        const auto place = view(sheet(model(), "sheet-1"), kind);
        for (const auto &one : array(edges, "views"))
            if (text(one, "view") == kind)
                for (const auto &item : array(one, "items")) {
                    std::vector<double> numbers;
                    for (const auto &n : array(item, "numbers"))
                        numbers.push_back(*n.as<double>());
                    numbers[0] -= number(place, "x");
                    numbers[1] -= number(place, "y");
                    if (text(item, "form") == "line") {
                        numbers[2] -= number(place, "x");
                        numbers[3] -= number(place, "y");
                    }
                    if (test(text(item, "form"), numbers))
                        return json::write(*item.member("of"));
                }
        ADD_FAILURE() << "nothing to pick in " << json::write(edges);
        return "{}";
    }
    /** A straight edge of a view through two places from its middle, on paper, whichever way it runs. */
    std::string line(const std::string &kind, double x1, double y1, double x2, double y2) const {
        return pick(kind, [&](const std::string &form, const std::vector<double> &n) {
            const auto close = [&](double a, double b, double c, double d) {
                return std::hypot(n[0] - a, n[1] - b) < CLOSE && std::hypot(n[2] - c, n[3] - d) < CLOSE;
            };
            return form == "line" && (close(x1, y1, x2, y2) || close(x2, y2, x1, y1));
        });
    }
    std::string round(const std::string &kind, const std::string &wanted) const {
        return pick(kind, [&](const std::string &form, const auto &) { return form == wanted; });
    }
    std::string add(const std::string &kind, const std::string &of, double x = 80, double y = 160) {
        return run(make("add_dimension", R"({"sheet":"sheet-1","view":")" + kind + R"(","of":[)" + of + R"(],"at":{"x":)" + std::to_string(x) +
                                             R"(,"y":)" + std::to_string(y) + "}}"));
    }
    json::Array dimensions(const std::string &more = "") const {
        return array(drawings::read(model(), "sheet", R"({"sheet":"sheet-1")" + more + "}"), "dimensions");
    }
    /** What the label of the newest dimension says. */
    std::string label() const {
        const auto all = dimensions();
        return all.empty() ? "none" : text(all.back(), "text");
    }
};

// R-DRW-004 C1, C2 and TC-1 below the shell: each kind of pick at 1:2 measures the model.
TEST(sheet_dimension, picks_measure_the_model) {
    Sheet work(plate_with_slope());
    const auto base = work.line("top", -15, -10, 15, -10);
    EXPECT_EQ(work.add("top", base, 80, 105), "ok");
    EXPECT_EQ(work.label(), "60");
    EXPECT_EQ(work.add("top", work.round("top", "circle"), 100, 140), "ok");
    EXPECT_EQ(work.label(), "Ø8");
    EXPECT_EQ(work.add("top", work.round("top", "arc"), 105, 145), "ok");
    EXPECT_EQ(work.label(), "R5");
    const auto left = work.line("top", -15, -10, -15, 0), right = work.line("top", 15, -10, 15, 7.5);
    EXPECT_EQ(work.add("top", left + "," + right), "ok");
    EXPECT_EQ(work.label(), "60");
    const auto slope = work.line("top", -15, 0, 34.64101615137755 / 2 - 15, 10);
    EXPECT_EQ(work.add("top", slope + "," + base, 100, 125), "ok");
    EXPECT_EQ(work.label(), "30°");
    for (const auto &one : work.dimensions()) {
        EXPECT_EQ(text(one, "state"), "ok") << json::write(one);
        EXPECT_NEAR(number(one, "height"), 3.5, CLOSE);
    }
}

// R-DRW-004 C1: two corners, also level and upright by where the label is put.
TEST(sheet_dimension, two_points_along_level_and_upright) {
    Sheet work(plate_with_hole(), "1");
    const auto corner = [&](double x, double y) {
        return work.pick("top", [&](const std::string &form, const std::vector<double> &n) {
            return form == "point" && std::hypot(n[0] - x, n[1] - y) < CLOSE;
        });
    };
    const auto both = corner(-30, -20) + "," + corner(30, 20);
    ASSERT_EQ(work.add("top", both, 80, 165), "ok");
    EXPECT_EQ(work.label(), "60") << "above both points: level";
    ASSERT_EQ(work.add("top", both, 130, 130), "ok");
    EXPECT_EQ(work.label(), "40") << "beside both points: upright";
    ASSERT_EQ(work.add("top", both, 78, 133), "ok");
    EXPECT_EQ(work.label(), "72.11") << "between them: along the line of both";
    EXPECT_EQ(work.run(make("move_dimension", R"({"sheet":"sheet-1","dimension":"dimension-3","at":{"x":80,"y":165}})")), "ok");
    EXPECT_EQ(work.label(), "60") << "moved above both points";
}

// R-DRW-004 C7: no dimension in an isometric view, and what else is refused.
TEST(sheet_dimension, refusals_say_what_to_do) {
    Sheet work(plate_with_hole());
    const auto base = work.line("top", -15, -10, 15, -10);
    EXPECT_EQ(work.add("iso", base), "Dimension a flat view instead");
    const auto hole = work.round("top", "circle");
    EXPECT_NE(work.add("top", base + "," + base), "ok") << "an edge and itself";
    EXPECT_NE(work.add("front", hole), "ok") << "a circle seen from its side";
    EXPECT_TRUE(work.dimensions().empty());
    EXPECT_EQ(work.model().sheets.front()->dimensions.size(), 0U);
}

// R-DRW-004 TC-2: the plate gets wider and its hole is suppressed.
TEST(sheet_dimension, values_follow_and_a_lost_hole_is_kept_in_amber) {
    Sheet work(plate_with_hole());
    ASSERT_EQ(work.add("top", work.line("top", -15, -10, 15, -10), 80, 105), "ok");
    ASSERT_EQ(work.add("top", work.round("top", "circle"), 100, 140), "ok");
    const auto edge = work.model().sheets.front()->dimensions.front().of;
    work.good(make("edit_extrude", R"({"feature":"extrude-1","width":75})"));
    work.good(make("suppress_steps", R"({"features":["hole-1"],"suppressed":true})"));
    auto all = work.dimensions();
    ASSERT_EQ(all.size(), 2U);
    EXPECT_EQ(text(all[0], "text"), "75");
    EXPECT_EQ(text(all[0], "state"), "ok");
    EXPECT_EQ(work.model().sheets.front()->dimensions.front().of.front().path, edge.front().path);
    EXPECT_EQ(text(all[1], "state"), "lost");
    EXPECT_EQ(text(all[1], "text"), "Ø8");
    EXPECT_NE(text(all[1], "message").find("The edge this measured is gone"), std::string::npos) << text(all[1], "message");
    const auto exported = work.dimensions(R"(,"exported":true)");
    ASSERT_EQ(exported.size(), 1U);
    EXPECT_EQ(text(exported[0], "text"), "75");

    work.good(make("suppress_steps", R"({"features":["hole-1"],"suppressed":false})"));
    all = work.dimensions();
    EXPECT_EQ(text(all[1], "state"), "ok");
    EXPECT_EQ(text(all[1], "message"), "");
    EXPECT_EQ(work.dimensions(R"(,"exported":true)").size(), 2U);
}

// R-DRW-004 C4: a lost dimension measures another edge or is removed; undo brings it back.
TEST(sheet_dimension, a_lost_one_is_repaired_or_removed) {
    Sheet work(plate_with_hole());
    ASSERT_EQ(work.add("top", work.round("top", "circle"), 100, 140), "ok");
    work.good(make("delete_feature", R"({"feature":"hole-1"})"));
    ASSERT_EQ(text(work.dimensions().front(), "state"), "lost");
    EXPECT_EQ(text(work.dimensions().front(), "text"), "Ø8") << "deleting the step noted what it measured";
    const std::string which = R"({"sheet":"sheet-1","dimension":"dimension-1")";
    EXPECT_NE(work.run(make("repair_dimension", which + "}")).find("Pick another edge or Remove"), std::string::npos);
    work.good(make("repair_dimension", which + R"(,"of":[)" + work.line("top", -15, -10, 15, -10) + "]}"));
    EXPECT_EQ(text(work.dimensions().front(), "state"), "ok");
    EXPECT_EQ(work.label(), "60");
    work.good(make("remove_dimension", which + "}"));
    EXPECT_TRUE(work.dimensions().empty());
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(work.label(), "60");
}

// R-DRW-004 C8 (R-HIST-005 C7): an edge that is only like the one it measured is a guess, which waits for a person.
TEST(sheet_dimension, a_guess_keeps_the_last_value_until_somebody_accepts_it) {
    Sheet work(plate_with_hole());
    ASSERT_EQ(work.add("top", work.line("top", -15, -10, 15, -10), 80, 105), "ok");
    // As after a change of the program: the edge has another name than the sheet says, and the plate is a little wider.
    work.good(make("edit_extrude", R"({"feature":"extrude-1","width":61})"));
    auto renamed = work.model();
    auto changed = *renamed.sheets.front();
    auto &anchor = changed.dimensions.front().of.front();
    const auto name = anchor.path;
    anchor.path = "extrude-1/line-9/start";
    renamed.sheets.front() = std::make_shared<const core::drawing::Sheet>(std::move(changed));
    core::Document document{std::move(renamed), core::builtin_commands()};
    const auto dimensions = [&](const std::string &more = "") {
        return array(drawings::read(*document.snapshot(), "sheet", R"({"sheet":"sheet-1")" + more + "}"), "dimensions");
    };
    auto one = dimensions().front();
    EXPECT_EQ(text(one, "state"), "likely") << text(one, "message");
    EXPECT_EQ(text(one, "text"), "60");
    EXPECT_TRUE(dimensions(R"(,"exported":true)").empty());

    const auto done = document.execute(make("repair_dimension", R"({"sheet":"sheet-1","dimension":"dimension-1"})"));
    ASSERT_FALSE(std::holds_alternative<core::Refusal>(done));
    one = dimensions().front();
    EXPECT_EQ(text(one, "state"), "ok");
    EXPECT_EQ(text(one, "text"), "61");
    EXPECT_EQ(document.snapshot()->sheets.front()->dimensions.front().of.front().path, name);
    ASSERT_TRUE(document.undo());
    EXPECT_EQ(text(dimensions().front(), "state"), "likely");
}

// Removing a view takes its dimensions along; a sheet keeps one view.
TEST(sheet_dimension, a_removed_view_takes_its_dimensions) {
    Sheet work(plate_with_hole());
    ASSERT_EQ(work.add("top", work.round("top", "circle"), 100, 140), "ok");
    const auto remove = [&](const std::string &kind) { return work.run(make("remove_view", R"({"sheet":"sheet-1","view":")" + kind + "\"}")); };
    EXPECT_EQ(remove("top"), "ok");
    EXPECT_TRUE(work.dimensions().empty());
    EXPECT_EQ(remove("iso"), "ok");
    EXPECT_NE(remove("front"), "ok");
    ASSERT_TRUE(work.document.undo());
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(work.label(), "Ø8");
}

// R-DRW-004 TC-3, C5 and C6: fractions for woodworking, three decimals for machining, never a parameter's name.
TEST(sheet_dimension, labels_are_in_the_documents_units) {
    struct Case {
        std::string type, units, label;
    };
    for (const auto &[type, units, label] : std::vector<Case>{
             {"woodworking", "in_fractions", "23/32"}, {"machining", "in_decimals", "0.710"}, {"print3d", "mm", "18.03"}}) {

        const std::vector<std::string> commands{make("set_type", R"({"type":")" + type + R"(","basedOn":")" + type + R"(","toolSets":[]})"),
                                                make("set_units", R"({"units":")" + units + "\"}"), commands::part("Plate"),
                                                make("add_parameter", R"({"name":"plate_w","formula":"0.71 in","kind":"length"})"),
                                                make("add_extrude", R"({"part":"part-1","width":"plate_w","depth":40,"distance":10})")};
        Sheet work(commands, "1");
        const double half = 0.71 * INCH / 2;
        ASSERT_EQ(work.add("top", work.line("top", -half, -20, half, -20), 80, 100), "ok");
        const auto all = work.dimensions();
        EXPECT_TRUE(text(all[0], "text").starts_with(label)) << text(all[0], "text");
        EXPECT_EQ(json::write(all[0]).find("plate_w"), std::string::npos);
        EXPECT_NEAR(number(all[0], "height"), 3.5, CLOSE);
    }
}

// The dimensions of a sheet are written in the document and read back the same.
TEST(sheet_dimension, kept_in_the_document) {
    Sheet work(plate_with_slope());
    ASSERT_EQ(work.add("top", work.round("top", "circle"), 100, 140), "ok");
    ASSERT_EQ(work.add("top", work.line("top", -15, -10, 15, -10), 80, 105), "ok");
    for (const auto &one : work.model().sheets.front()->dimensions)
        EXPECT_EQ(json::write(to_json(core::drawing::dimension_of(to_json(one)))), json::write(to_json(one)));
}

} // namespace
