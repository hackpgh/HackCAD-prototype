// Drawing sheets with projected views (R-DRW-001 to R-DRW-003): where the views of a new sheet go and at what scale, the lines of
// a view, the title block, and how a sheet follows changes of its part.
#include "core/document.h"
#include "core/drawing/lines.h"
#include "core/drawing/views.h"
#include "core/eval/cache.h"
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/model.h"
#include "core/queries.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "import_work.h"
#include "step_text.h"

namespace {

using commands::make;

constexpr double CLOSE = 0.001;
constexpr double INCH = 25.4;

json::Value args(const std::string &text) { return *json::parse(text); }

double number(const json::Value &value, const std::string &name) { return *value.member(name)->as<double>(); }

std::string text(const json::Value &value, const std::string &name) { return *value.member(name)->as<std::string>(); }

const json::Array &array(const json::Value &value, const std::string &name) { return *value.member(name)->as<json::Array>(); }

/** The view of a kind in a list of views; fails the test when there is none. */
const json::Value &view(const json::Value &read, const std::string &kind) {
    for (const auto &one : array(read, "views"))
        if (text(one, "kind") == kind)
            return one;
    ADD_FAILURE() << "no view " << kind << " in " << json::write(read);
    static const json::Value none{json::Object{{"kind", json::Value{std::string()}}}};
    return none;
}

json::Value plan(const core::Model &model, const std::string &wish) { return core::apart_views().at("sheet_plan")(model, args(wish), {}); }

json::Value sheet(const core::Model &model, const std::string &id) {
    return core::apart_views().at("sheet")(model, args(R"({"sheet":")" + id + R"("})"), {});
}

/** The command add_sheet that makes a sheet as a plan placed it. */
std::string add_sheet(const json::Value &planned) {
    json::Array views;
    for (const auto &one : array(planned, "views"))
        views.push_back({json::Object{{"kind", *one.member("kind")}, {"x", *one.member("x")}, {"y", *one.member("y")}}});
    const json::Object arguments{{"parts", *planned.member("parts")},
                                 {"size", *planned.member("size")},
                                 {"projection", *planned.member("projection")},
                                 {"layout", *planned.member("layout")},
                                 {"scale", *planned.member("scale")},
                                 {"views", {views}}};
    return make("add_sheet", json::write(json::Value{arguments}));
}

/** The text of a cell of the title block of a sheet as `sheet` reads it. */
std::string cell(const json::Value &read, const std::string &name) {
    for (const auto &one : array(*read.member("titleBlock"), "cells"))
        if (text(one, "cell") == name)
            return text(one, "text");
    ADD_FAILURE() << "no cell " << name;
    return {};
}

std::size_t count(const json::Value &one_view, const std::string &style) {
    std::size_t n = 0;
    for (const auto &line : array(one_view, "lines"))
        n += text(line, "style") == style;
    return n;
}

/** The numbers of the visible straight lines of a view. */
std::vector<std::vector<double>> visible_lines(const json::Value &one_view) {
    std::vector<std::vector<double>> all;
    for (const auto &line : array(one_view, "lines"))
        if (text(line, "style") == "visible" && text(line, "form") == "line") {
            std::vector<double> list;
            for (const auto &n : array(line, "numbers"))
                list.push_back(*n.as<double>());
            all.push_back(list);
        }
    return all;
}

// R-DRW-001 TC-1: the views of a bracket on A4 in third angle, then in first angle.
TEST(drawing, standard_views_in_third_and_first_angle) {
    commands::Work work;
    work.good(commands::part("Bracket"));
    work.good(commands::extrude("part-1", 60, 40, 20));
    for (const std::string projection : {"third", "first"}) {
        const auto planned = plan(work.model(), R"({"size":"A4","projection":")" + projection + R"("})");
        ASSERT_TRUE(*planned.member("fits")->as<bool>()) << json::write(planned);
        EXPECT_NEAR(number(*planned.member("paper"), "width"), 297, CLOSE);
        EXPECT_NEAR(number(*planned.member("paper"), "height"), 210, CLOSE);
        const double scale = number(planned, "scale");
        const auto &front = view(planned, "front"), &top = view(planned, "top"), &right = view(planned, "right");
        EXPECT_NEAR(number(top, "width") / scale, 60, CLOSE);
        EXPECT_NEAR(number(top, "height") / scale, 40, CLOSE);
        EXPECT_NEAR(number(front, "width") / scale, 60, CLOSE);
        EXPECT_NEAR(number(front, "height") / scale, 20, CLOSE);
        EXPECT_NEAR(number(right, "width") / scale, 40, CLOSE);
        EXPECT_NEAR(number(right, "height") / scale, 20, CLOSE);
        EXPECT_NEAR(number(top, "x"), number(front, "x"), CLOSE);
        EXPECT_NEAR(number(right, "y"), number(front, "y"), CLOSE);
        const bool third = projection == "third";
        EXPECT_EQ(number(top, "y") > number(front, "y"), third) << projection;
        EXPECT_EQ(number(right, "x") > number(front, "x"), third) << projection;
        EXPECT_EQ(text(view(planned, "iso"), "kind"), "iso");

        work.good(add_sheet(planned));
        const auto drawn = sheet(work.model(), work.model().sheets.back()->id);
        EXPECT_NEAR(number(view(drawn, "top"), "x"), number(view(drawn, "front"), "x"), CLOSE);
        EXPECT_NEAR(number(view(drawn, "right"), "y"), number(view(drawn, "front"), "y"), CLOSE);
        // the lines of a view lie round its middle
        const auto &box = *view(drawn, "top").member("box");
        EXPECT_NEAR(number(box, "x") + number(box, "width") / 2, number(view(drawn, "top"), "x"), CLOSE);
        EXPECT_NEAR(number(box, "width") / scale, 60, CLOSE);
    }
}

// R-DRW-001 C1, C4 and C7: the sizes of the sheets, the scales of both kinds of units, landscape and portrait.
TEST(drawing, sheets_and_scales) {
    commands::Work work;
    work.good(commands::part("Block"));
    work.good(commands::extrude("part-1", 60, 40, 20));
    EXPECT_EQ(text(plan(work.model(), R"({"size":"A3"})"), "scaleText"), "2:1");
    const auto portrait = plan(work.model(), R"({"size":"A3","portrait":true})");
    EXPECT_NEAR(number(*portrait.member("paper"), "width"), 297, CLOSE);
    EXPECT_NEAR(number(*portrait.member("paper"), "height"), 420, CLOSE);
    EXPECT_EQ(text(portrait, "scaleText"), "1:1") << "the views and the title block take more than 297 across at 2:1";
    const auto tabloid = plan(work.model(), R"({"size":"Tabloid"})");
    EXPECT_NEAR(number(*tabloid.member("paper"), "width"), 17 * INCH, CLOSE);
    EXPECT_NEAR(number(*tabloid.member("paper"), "height"), 11 * INCH, CLOSE);
    work.good(make("set_units", R"({"units":"in_decimals"})"));
    const auto letter = plan(work.model(), "{}");
    EXPECT_EQ(text(letter, "size"), "Letter");
    EXPECT_EQ(text(letter, "projection"), "third");
    EXPECT_NEAR(number(*letter.member("paper"), "width"), 11 * INCH, CLOSE);
    EXPECT_EQ(text(letter, "scaleText"), "1:1") << "inch documents go no larger than 1:1";
}

// R-DRW-001 TC-2 (as built on Tabloid: on Letter the views fit at 1:8, not 1:4): a plate in the Woodworking plan template.
TEST(drawing, a_flat_plate_gets_top_bottom_and_isometric_views) {
    commands::Work work;
    work.good(make("set_type", R"({"type":"woodworking","basedOn":"woodworking","toolSets":[]})"));
    work.good(make("set_units", R"({"units":"in_fractions"})"));
    work.good(commands::part("Plate"));
    work.good(commands::extrude("part-1", 20 * INCH, 14 * INCH, 0.75 * INCH));
    // a recess below, in the middle of the bottom face
    work.good(make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":80,"depth":6,"face":)"
                               R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/start"},)"
                               R"("positions":[{"x":254,"y":-177.8}]})"));
    const auto letter = plan(work.model(), R"({"size":"Letter"})");
    EXPECT_EQ(text(letter, "layout"), "woodworking");
    EXPECT_TRUE(*letter.member("flat")->as<bool>()) << json::write(letter);
    EXPECT_EQ(text(letter, "scaleText"), "1:8") << "at 1:4 the top and isometric views take more than 11 in across";
    const auto planned = plan(work.model(), R"({"size":"Tabloid"})");
    ASSERT_TRUE(*planned.member("fits")->as<bool>()) << json::write(planned);
    EXPECT_TRUE(*planned.member("flat")->as<bool>());
    EXPECT_EQ(text(planned, "scaleText"), "1:4");
    std::vector<std::string> kinds;
    for (const auto &one : array(planned, "views"))
        kinds.push_back(text(one, "kind"));
    std::sort(kinds.begin(), kinds.end());
    EXPECT_EQ(kinds, (std::vector<std::string>{"bottom", "iso", "top"}));
    EXPECT_NEAR(number(view(planned, "top"), "width"), 5 * INCH, CLOSE);
    EXPECT_NEAR(number(view(planned, "top"), "height"), 3.5 * INCH, CLOSE);
    work.good(add_sheet(planned));
    const auto made = sheet(work.model(), "sheet-1");
    EXPECT_EQ(cell(made, "scale"), "1:4");
    const auto &scales = array(made, "scales"); // what a view may take in an inch document
    ASSERT_EQ(scales.size(), 7U);
    EXPECT_EQ(text(scales.front(), "text"), "1:1");
    EXPECT_EQ(text(scales.back(), "text"), "1:64");

    commands::Work block; // a block is no plate
    block.good(make("set_type", R"({"type":"woodworking","basedOn":"woodworking","toolSets":[]})"));
    block.good(commands::part("Block"));
    block.good(commands::extrude("part-1", 60, 40, 20));
    EXPECT_FALSE(*plan(block.model(), "{}").member("flat")->as<bool>());
}

// R-DRW-001 TC-3: a part that fits no sheet.
TEST(drawing, a_part_too_big_for_the_sheet_names_the_larger_one) {
    commands::Work work;
    work.good(commands::part("Bar"));
    work.good(commands::extrude("part-1", 60000, 10, 10));
    const auto a4 = plan(work.model(), R"({"size":"A4"})");
    EXPECT_FALSE(*a4.member("fits")->as<bool>());
    EXPECT_TRUE(array(a4, "views").empty());
    EXPECT_EQ(text(a4, "next"), "A3");
    EXPECT_NE(text(a4, "message").find("Try A3"), std::string::npos) << text(a4, "message");
    const auto a3 = plan(work.model(), R"({"size":"A3"})");
    EXPECT_FALSE(*a3.member("fits")->as<bool>());
    EXPECT_EQ(text(a3, "next"), "");
    EXPECT_NE(text(a3, "message").find("does not fit any sheet"), std::string::npos) << text(a3, "message");
}

// R-DRW-001 C8: nothing to draw without a solid body.
TEST(drawing, nothing_to_draw_without_a_body) {
    commands::Work work;
    const auto empty = plan(work.model(), "{}");
    EXPECT_TRUE(*empty.member("empty")->as<bool>());
    EXPECT_EQ(text(empty, "message").substr(0, 20), "Nothing to draw yet ");
    EXPECT_EQ(text(*empty.member("defaults"), "size"), "A4");
    EXPECT_EQ(text(*empty.member("defaults"), "projection"), "first");
}

// A 40 x 30 x 20 block with a hole of 10 across and 12 deep in the middle of its top, flat at the bottom.
kernel::Shape block_with_hole() {
    const auto block = kernel::box(40, 30, 20);
    kernel::Profile circle;
    circle.outer = {kernel::Circle{.centre = {20, 15}, .radius = 5}};
    circle.plane = kernel::Plane{.origin = {0, 0, 8}, .x_axis = {1, 0, 0}, .normal = {0, 0, 1}};
    return *kernel::combine(kernel::Boolean::cut, *block, *kernel::extrude(circle, {0, 0, 1}, 13));
}

std::size_t count(const core::drawing::ViewLines &lines, kernel::Shadow::Form form, bool hidden) {
    std::size_t n = 0;
    for (const auto &mark : lines.marks)
        n += mark.shape.form == form && mark.hidden == hidden;
    return n;
}

double length_of(const kernel::Shadow &line) { return std::hypot(line.numbers[2] - line.numbers[0], line.numbers[3] - line.numbers[1]); }

// R-DRW-002 TC-1: a block with a blind hole from above and the front. The lines are made of the solid itself, as no hole of the
// commands has a flat bottom.
TEST(drawing, a_blind_hole_from_above_and_the_front) {
    using Form = kernel::Shadow::Form;
    const auto shape = block_with_hole();
    const auto top = core::drawing::lines_of({shape}, {.bodies = {}, .kind = "top", .hidden = true, .smooth = false});
    ASSERT_TRUE(top);
    EXPECT_EQ(count(**top, Form::line, false), 4u);
    EXPECT_EQ(count(**top, Form::line, true), 0u);
    ASSERT_EQ(count(**top, Form::circle, false), 1u);
    for (const auto &mark : (*top)->marks)
        if (mark.shape.form == Form::circle)
            EXPECT_NEAR(mark.shape.numbers[2], 5, CLOSE);
    ASSERT_EQ((*top)->axes.size(), 1u);
    EXPECT_TRUE((*top)->axes.front().end_on) << "a centre mark";

    const auto front = core::drawing::lines_of({shape}, {.bodies = {}, .kind = "front", .hidden = true, .smooth = false});
    ASSERT_TRUE(front);
    EXPECT_EQ(count(**front, Form::line, false), 4u);
    ASSERT_EQ(count(**front, Form::line, true), 3u);
    std::vector<double> hidden;
    for (const auto &mark : (*front)->marks)
        if (mark.hidden)
            hidden.push_back(length_of(mark.shape));
    std::sort(hidden.begin(), hidden.end());
    EXPECT_NEAR(hidden[0], 10, CLOSE);
    EXPECT_NEAR(hidden[1], 12, CLOSE);
    EXPECT_NEAR(hidden[2], 12, CLOSE);
    ASSERT_EQ((*front)->axes.size(), 1u);
    EXPECT_FALSE((*front)->axes.front().end_on) << "a centre line";

    commands::Work work; // how lines are drawn on paper
    work.good(commands::part("Block"));
    work.good(commands::extrude("part-1", 40, 30, 20));
    work.good(add_sheet(plan(work.model(), "{}")));
    const auto styles = *sheet(work.model(), "sheet-1").member("styles");
    EXPECT_EQ(number(*styles.member("visible"), "width"), 0.5);
    EXPECT_EQ(number(*styles.member("hidden"), "width"), 0.25);
    EXPECT_EQ(number(*styles.member("hidden"), "dash"), 3);
    EXPECT_EQ(number(*styles.member("hidden"), "gap"), 1.5);
}

// R-DRW-002 TC-2: no lines between tangent faces until they are turned on; no hidden lines in an isometric view.
TEST(drawing, tangent_edges_and_isometric_views) {
    commands::Work work;
    work.good(commands::part("Block"));
    work.good(commands::extrude("part-1", 40, 30, 20));
    work.good(make("add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[{"feature":"extrude-1","path":)"
                                 R"("extrude-1/line-1/side+extrude-1/line-2/side"}]}],"sizeA":5})"));
    work.good(make("add_sheet", R"({"parts":["part-1"],"size":"A4","projection":"first","layout":"plain","scale":1,)"
                                R"("views":[{"kind":"front","x":100,"y":100},{"kind":"iso","x":200,"y":100}]})"));
    // the front face ends where the fillet starts, 35 from the left of the block, whose middle is at 20
    const auto at_start = [](const json::Value &front) {
        std::size_t n = 0;
        for (const auto &line : visible_lines(front))
            n += std::abs(line[0] - (100 + 15)) < CLOSE && std::abs(line[2] - (100 + 15)) < CLOSE;
        return n;
    };
    const auto before = sheet(work.model(), "sheet-1");
    EXPECT_EQ(at_start(view(before, "front")), 0u) << json::write(view(before, "front"));
    EXPECT_EQ(count(view(before, "iso"), "hidden"), 0u);
    EXPECT_FALSE(*view(before, "iso").member("hidden")->as<bool>());
    work.good(make("set_view", R"({"sheet":"sheet-1","view":"front","smooth":true})"));
    EXPECT_EQ(at_start(view(sheet(work.model(), "sheet-1"), "front")), 1u);
}

// R-DRW-002 TC-3: a reference body is on no sheet, and only the views of a changed body are computed again.
TEST(drawing, references_are_left_out_and_views_are_kept_by_their_bodies) {
    commands::Work work;
    work.good(imports::command("b.step", step_text::written({step_text::alone(step_text::made(kernel::box(10, 10, 10)))}), "reference"));
    work.good(make("move_reference", imports::shifted("import-1", 100, 0, 0)));
    work.good(commands::part("A"));
    work.good(commands::extrude("part-2", 40, 30, 20));
    work.good(make("add_sheet", R"({"parts":["part-2"],"size":"A4","projection":"first","layout":"plain","scale":1,)"
                                R"("views":[{"kind":"front","x":100,"y":100},{"kind":"top","x":100,"y":50}]})"));
    work.good(make("add_sheet", R"({"parts":["part-1","part-2"],"size":"A4","projection":"first","layout":"plain","scale":1,)"
                                R"("views":[{"kind":"front","x":100,"y":100},{"kind":"top","x":100,"y":50},{"kind":"right","x":50,"y":100}]})"));
    const auto read_both = [&] {
        sheet(work.model(), "sheet-1");
        return sheet(work.model(), "sheet-2");
    };
    const auto second = read_both();
    EXPECT_NEAR(number(*view(second, "front").member("box"), "width"), 40, CLOSE) << "B is not drawn";
    const auto computed = core::drawing::computed_views();
    read_both();
    EXPECT_EQ(core::drawing::computed_views(), computed) << "nothing changed";
    work.good(make("move_reference", imports::shifted("import-1", 120, 0, 0)));
    read_both();
    EXPECT_EQ(core::drawing::computed_views(), computed) << "B is on no sheet";
    work.good(commands::distance("extrude-1", 25));
    read_both();
    EXPECT_EQ(core::drawing::computed_views(), computed + 3) << "front and top, for both sheets, and right";
    work.good(make("set_view", R"({"sheet":"sheet-2","view":"front","refs":true})"));
    EXPECT_GT(number(*view(sheet(work.model(), "sheet-2"), "front").member("box"), "width"), 40) << "B is shown when asked for";
}

// R-DRW-002 C6: a projected view stays in line with its parent unless it is freed; the views in line go with a moved one.
TEST(drawing, projected_views_stay_in_line) {
    commands::Work work;
    work.good(commands::part("Block"));
    work.good(commands::extrude("part-1", 40, 30, 20));
    work.good(make("add_sheet", R"({"parts":["part-1"],"size":"A4","projection":"third","layout":"plain","scale":1,)"
                                R"("views":[{"kind":"front","x":100,"y":60},{"kind":"top","x":100,"y":130},{"kind":"right","x":170,"y":60}]})"));
    const auto at = [&](const std::string &kind) {
        const auto &views = work.model().sheets.front()->views;
        const auto found = std::find_if(views.begin(), views.end(), [&](const auto &one) { return one.kind == kind; });
        return found == views.end() ? views.front() : *found;
    };
    const auto read = sheet(work.model(), "sheet-1");
    EXPECT_EQ(text(*view(read, "top").member("parent"), "kind"), "front") << "what a drag keeps it in line with";
    EXPECT_FALSE(*view(read, "right").member("parent")->member("sharesX")->as<bool>());
    EXPECT_EQ(view(read, "front").member("parent"), nullptr);
    work.good(make("move_view", R"({"sheet":"sheet-1","view":"top","x":130,"y":140})"));
    EXPECT_EQ(at("top").x, 100);
    EXPECT_EQ(at("top").y, 140);
    work.good(make("move_view", R"({"sheet":"sheet-1","view":"top","x":130,"y":140,"free":true})"));
    EXPECT_EQ(at("top").x, 130);
    work.good(make("move_view", R"({"sheet":"sheet-1","view":"front","x":110,"y":70})"));
    EXPECT_EQ(at("top").x, 130) << "a freed view stays";
    EXPECT_EQ(at("right").y, 70) << "the right view goes with the front view";
    EXPECT_EQ(at("right").x, 170);
    EXPECT_NE(work.run(make("move_view", R"({"sheet":"sheet-1","view":"bottom","x":1,"y":1})")), "ok");
    EXPECT_NE(work.run(make("add_sheet", R"({"parts":["part-9"],"size":"A4","projection":"third","layout":"plain","scale":1,)"
                                          R"("views":[{"kind":"front","x":100,"y":60}]})")),
              "ok");
}

// R-DRW-003 TC-1: the title block, a cell typed over, and the cell cleared again.
TEST(drawing, the_title_block_follows_the_part_and_keeps_what_was_typed) {
    commands::Work work;
    work.good(make("set_units", R"({"units":"in_fractions"})"));
    work.good(commands::part("Table top"));
    work.good(commands::extrude("part-1", 48 * INCH, 30 * INCH, 0.75 * INCH));
    work.good(make("set_stock", R"({"part":"part-1","stock":{"id":"mdf","name":"3/4 in MDF","values":{"thickness":19.05}}})"));
    work.good(commands::part("Leg"));
    work.good(commands::extrude("part-2", 2 * INCH, 2 * INCH, 28 * INCH));
    work.good(make("add_sheet", R"({"parts":["part-1"],"size":"Tabloid","projection":"third","layout":"plain","scale":0.25,)"
                                R"("views":[{"kind":"top","x":200,"y":150}],"date":"2026-12-22","drawnBy":"Sam"})"));
    work.good(make("add_sheet", R"({"parts":["part-2"],"size":"Letter","projection":"third","layout":"plain","scale":0.25,)"
                                R"("views":[{"kind":"front","x":100,"y":100}]})"));
    auto read = sheet(work.model(), "sheet-1");
    EXPECT_EQ(cell(read, "part"), "Table top");
    EXPECT_EQ(cell(read, "material"), "3/4 in MDF");
    EXPECT_EQ(cell(read, "scale"), "1:4");
    EXPECT_EQ(cell(read, "units"), "in");
    EXPECT_EQ(cell(read, "drawnBy"), "Sam");
    EXPECT_EQ(cell(read, "date"), "2026-12-22");
    EXPECT_EQ(cell(read, "sheet"), "Sheet 1 of 2");
    EXPECT_FALSE(cell(read, "tolerance").empty());
    EXPECT_EQ(cell(sheet(work.model(), "sheet-2"), "material"), "") << "a part without stock";

    work.good(make("set_title_cell", R"({"sheet":"sheet-1","cell":"material","text":"MDF, sealed","date":"2026-12-23"})"));
    work.good(make("rename_part", R"({"part":"part-1","name":"Router top"})"));
    read = sheet(work.model(), "sheet-1");
    EXPECT_EQ(cell(read, "part"), "Router top");
    EXPECT_EQ(cell(read, "material"), "MDF, sealed");
    EXPECT_EQ(cell(read, "date"), "2026-12-23");
    work.good(make("set_title_cell", R"({"sheet":"sheet-1","cell":"material","text":""})"));
    EXPECT_EQ(cell(sheet(work.model(), "sheet-1"), "material"), "3/4 in MDF");
    work.good(make("delete_sheet", R"({"sheet":"sheet-2"})"));
    EXPECT_EQ(cell(sheet(work.model(), "sheet-1"), "sheet"), "Sheet 1 of 1");
}

// R-DRW-003 TC-2: a saved and reopened sheet of a part with 50 features follows a change of its width within 1 s.
TEST(drawing, a_sheet_follows_a_part_of_fifty_features_quickly) {
    commands::Work work;
    work.good(commands::part("Shelf"));
    work.good(commands::extrude("part-1", 100, 40, 2));
    for (int i = 1; i < 50; ++i)
        work.good(make("add_extrude", R"({"part":"part-1","width":)" + std::to_string(100 - i) + R"(,"depth":40,"distance":2,"offset":)" +
                                          std::to_string(2 * i) + R"(,"operation":"join"})"));
    work.good(add_sheet(plan(work.model(), R"({"size":"A3"})")));
    const auto saved = core::to_json(work.model());
    const auto written = json::write(saved);
    EXPECT_EQ(written.find("\"lines\""), std::string::npos);
    EXPECT_EQ(written.find("\"numbers\""), std::string::npos);
    auto reopened = core::from_json(*json::parse(written));
    ASSERT_TRUE(std::holds_alternative<core::Model>(reopened));
    commands::Work again;
    again.document = core::Document(std::get<core::Model>(std::move(reopened)));
    const double scale = number(sheet(again.model(), "sheet-1"), "scale");

    again.good(make("edit_extrude", R"({"feature":"extrude-1","width":120})"));
    // the rebuild commits first, as in the window; then the sheet is drawn again
    ASSERT_TRUE(eval::evaluate(eval::plan_of(again.model()), {.cache = eval::shared_cache()}));
    const auto start = std::chrono::steady_clock::now();
    const auto read = sheet(again.model(), "sheet-1");
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    EXPECT_NEAR(number(*view(read, "front").member("box"), "width") / scale, 120, CLOSE);
    EXPECT_LT(seconds, 1.0);
    RecordProperty("update_seconds", std::to_string(seconds));
}

// R-DRW-003 C6: a view of a part that fails or was deleted gets no new lines and says why.
TEST(drawing, a_failing_or_deleted_part_marks_its_views) {
    commands::Work work;
    work.good(commands::part("Block"));
    work.good(commands::extrude("part-1", 40, 30, 20));
    work.good(add_sheet(plan(work.model(), "{}")));
    work.good(make("add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[{"feature":"extrude-1","path":)"
                                 R"("extrude-1/line-1/side+extrude-1/line-2/side"}]}],"sizeA":50})"));
    const auto failing = view(sheet(work.model(), "sheet-1"), "front");
    EXPECT_EQ(text(failing, "state"), "failed");
    EXPECT_NE(text(failing, "message").find("could not be rebuilt"), std::string::npos);
    EXPECT_TRUE(array(failing, "lines").empty());
    work.good(make("delete_part", R"({"part":"part-1"})"));
    const auto deleted = view(sheet(work.model(), "sheet-1"), "front");
    EXPECT_EQ(text(deleted, "state"), "deleted");
    EXPECT_EQ(text(deleted, "message"), "The part was deleted");
}

} // namespace
