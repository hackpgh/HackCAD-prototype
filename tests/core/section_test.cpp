// Sections and details on sheets (R-DRW-006), and depths that no view shows (R-DRW-007).
#include "core/document.h"
#include "core/drawing/sheet.h"
#include "core/json.h"
#include "core/library/part.h"
#include "core/model.h"

#include <algorithm>
#include <cmath>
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
#include "sheet_work.h"

namespace {

using commands::make;
using namespace drawings;

std::string point(double x, double y) { return R"({"x":)" + std::to_string(x) + R"(,"y":)" + std::to_string(y) + "}"; }

std::string add_section(const std::string &of, const std::string &from, const std::string &to, const std::string &at, const std::string &more = "") {
    return make("add_section", R"({"sheet":"sheet-1","view":")" + of + R"(","from":)" + from + R"(,"to":)" + to + R"(,"at":)" + at + more + "}");
}
std::string add_detail(const std::string &of, const std::string &centre, double radius, const std::string &at, const std::string &more = "") {
    return make("add_detail", R"({"sheet":"sheet-1","view":")" + of + R"(","centre":)" + centre + R"(,"radius":)" + std::to_string(radius) +
                                  R"(,"at":)" + at + more + "}");
}

std::vector<double> numbers(const json::Value &list) {
    std::vector<double> all;
    for (const auto &n : *list.as<json::Array>())
        all.push_back(*n.as<double>());
    return all;
}

/** Whether a view draws a solid line between two places from its middle on paper, in one piece or in several. */
bool draws(const json::Value &view, double x1, double y1, double x2, double y2) {
    const double x = number(view, "x"), y = number(view, "y");
    const auto lines = visible_lines(view);
    for (int i = 0; i <= 20; ++i) {
        const double px = x + x1 + (x2 - x1) * (0.01 + i * 0.049), py = y + y1 + (y2 - y1) * (0.01 + i * 0.049);
        if (std::none_of(lines.begin(), lines.end(), [&](const std::vector<double> &n) {
                const double dx = n[2] - n[0], dy = n[3] - n[1], size = std::hypot(dx, dy);
                const double along = ((px - n[0]) * dx + (py - n[1]) * dy) / size, off = ((px - n[0]) * dy - (py - n[1]) * dx) / size;
                return along > -CLOSE && along < size + CLOSE && std::abs(off) < 0.01;
            }))
            return false;
    }
    return true;
}

/** The hatching of a body in a view: checks its angle and its pitch, and gives the area it covers on paper. */
double hatched(const json::Value &cut, double angle) {
    EXPECT_NEAR(number(cut, "angle"), angle, CLOSE);
    const double turn = angle * std::numbers::pi / 180;
    std::vector<double> places;
    double length = 0;
    for (const auto &stroke : array(cut, "strokes")) {
        const auto n = numbers(stroke);
        const double size = std::hypot(n[2] - n[0], n[3] - n[1]);
        length += size;
        EXPECT_NEAR(std::abs((n[2] - n[0]) * std::cos(turn) + (n[3] - n[1]) * std::sin(turn)), size, CLOSE);
        places.push_back(n[1] * std::cos(turn) - n[0] * std::sin(turn));
    }
    std::sort(places.begin(), places.end());
    for (std::size_t i = 1; i < places.size(); ++i) {
        const double pitches = (places[i] - places[i - 1]) / 3;
        EXPECT_NEAR(pitches, std::round(pitches), CLOSE);
    }
    return length * 3;
}

/** The table top of scenario S3 at 1:4 on a sheet with a top view, and a section through the middle of its opening. */
drawings::Sheet table() { return {router_table(), 0.25, view_at("top", 105, 190), "Tabloid"}; }
std::string through_opening(const drawings::Sheet &work) {
    const auto opening = work.pick("top", [](const std::string &form, const std::vector<double> &n) {
        return form == "circle" && std::hypot(n[0], n[1]) < CLOSE && std::abs(n[2] - 0.75 * INCH / 4) < CLOSE;
    });
    return add_section("top", point(105, 190), point(170, 190), point(100, 100), R"(,"fromOn":)" + opening);
}

// R-DRW-006 TC-1: the thickness, both slots and the recess at their real depth, and every cut region hatched.
TEST(section, the_table_top_is_cut_through_its_opening) {
    auto work = table();
    work.good(add_section("top", point(30, 190), point(180, 190), point(100, 100)));
    const auto read = sheet(work.model(), "sheet-1");
    const auto &cut = view(read, "section-A");
    EXPECT_EQ(text(cut, "title"), "A-A");
    EXPECT_NEAR(number(cut, "x"), 105, CLOSE) << "in line with the view it was taken from";
    EXPECT_NEAR(number(cut, "y"), 100, CLOSE);
    EXPECT_NEAR(number(cut, "scale"), 0.25, CLOSE);
    const auto inch = [](double inches) { return inches * INCH / 4; };
    const double top = inch(0.375), low = -top; // the plate is 3/4 in thick
    for (const double side : {-1.0, 1.0}) {
        EXPECT_TRUE(draws(cut, side * inch(10), low, side * inch(10), top));
        EXPECT_TRUE(draws(cut, side * inch(7.5), 0, side * inch(6.75), 0)) << "a slot, 3/8 in deep";
        EXPECT_TRUE(draws(cut, side * inch(7.5), 0, side * inch(7.5), top));
        EXPECT_TRUE(draws(cut, side * inch(3.5), low, side * inch(3.5), 0)) << "the recess, 3/8 in deep";
        EXPECT_TRUE(draws(cut, side * inch(3.5), 0, side * inch(0.75), 0));
        EXPECT_TRUE(draws(cut, side * inch(0.75), 0, side * inch(0.75), top)) << "the opening, 1 1/2 in wide";
    }
    ASSERT_EQ(array(cut, "cuts").size(), 1U);
    const double area = inch(20) * inch(0.75) - 2 * inch(0.75) * inch(0.375) - inch(7) * inch(0.375) - inch(1.5) * inch(0.375);
    EXPECT_NEAR(hatched(array(cut, "cuts")[0], 45), area, area * 0.05);
    // C3: the cutting line on the view has its letter at both ends, and arrows that point the way the section looks.
    const auto &line = array(view(read, "top"), "cuttings").at(0);
    EXPECT_EQ(text(line, "letter"), "A");
    EXPECT_EQ(array(line, "letters").size(), 2U);
    ASSERT_EQ(array(line, "arrows").size(), 2U);
    for (const auto &arrow : array(line, "arrows"))
        EXPECT_GT(numbers(arrow)[3], numbers(arrow)[1]) << "third angle: a section below looks up";
}

// R-DRW-006 TC-2: I, O and Q are no letters of sections, and details share their series.
TEST(section, letters_and_details) {
    drawings::Sheet work(plate_with_hole(), 0.25, view_at("top", 105, 190), "Tabloid");
    for (int i = 0; i < 9; ++i)
        work.good(add_section("top", point(90, 190), point(120, 190), point(105, 170 - 15 * i)));
    work.good(add_detail("top", point(105, 190), 10, point(250, 190)));
    const auto read = sheet(work.model(), "sheet-1");
    std::string letters;
    for (const auto &one : array(read, "views"))
        if (one.member("title"))
            letters += text(one, "title") + " ";
    EXPECT_EQ(letters, "A-A B-B C-C D-D E-E F-F G-G H-H J-J Detail K, 1:2 ");
    const auto &detail = view(read, "detail-K");
    EXPECT_NEAR(number(*detail.member("box"), "width"), 40, CLOSE) << "a circle of 20 mm at twice the scale";
    // the hole of 8 is drawn at 1:2
    const auto &lines = array(detail, "lines");
    EXPECT_TRUE(std::any_of(lines.begin(), lines.end(), [](const json::Value &line) {
        return text(line, "form") == "circle" && std::abs(numbers(*line.member("numbers"))[2] - 2) < CLOSE;
    })) << json::write(detail);
    EXPECT_EQ(text(array(view(read, "top"), "cuttings").at(9), "form"), "circle");
    // a scale that people set (C4)
    work.good(make("set_view", R"({"sheet":"sheet-1","view":"detail-K","scale":1})"));
    EXPECT_EQ(text(view(sheet(work.model(), "sheet-1"), "detail-K"), "title"), "Detail K, 1:1");
}

// R-DRW-006 TC-3: a section on the middle of the opening goes with it; a line beside the part is refused.
TEST(section, a_section_stays_on_the_middle_of_a_hole) {
    auto work = table();
    work.good(through_opening(work));
    const auto opening_is_whole = [&] {
        const auto read = sheet(work.model(), "sheet-1");
        const auto &cut = view(read, "section-A");
        const double half = 0.75 * INCH / 4, low = -0.375 * INCH / 4;
        return draws(cut, -half, 0, -half, -low) && draws(cut, half, 0, half, -low);
    };
    EXPECT_TRUE(opening_is_whole());
    work.good(make("drag_sketch", R"({"feature":"sketch-3","entity":"circle-1","at":"center","to":[0,25.4]})"));
    EXPECT_TRUE(opening_is_whole());
    const auto line = array(view(sheet(work.model(), "sheet-1"), "top"), "cuttings").at(0);
    EXPECT_NEAR(numbers(*line.member("numbers"))[1], 190 + INCH / 4, CLOSE);

    const double beside = 190 + (7 + 2) * INCH / 4; // 2 in outside the part
    EXPECT_EQ(work.run(add_section("top", point(50, beside), point(150, beside), point(100, 100))), "The line does not cross the part");
    EXPECT_EQ(array(sheet(work.model(), "sheet-1"), "views").size(), 2U);
}

// R-DRW-006 TC-4 and C7: neighbours are hatched in opposite ways, and a bolt is not cut along its axis.
TEST(section, a_bolt_stays_whole_between_two_plates) {
    commands::Work work;
    const auto hole = [](const std::string &part, const std::string &body) {
        return make("add_hole", R"({"part":")" + part + R"(","kind":"simple","size":"custom","diameter":6,"through":true,"face":{"feature":")" + body +
                                    R"(","path":")" + body + R"(/region(line-1,line-2,line-3,line-4)/end"},"positions":[{"x":20,"y":15}]})");
    };
    work.good(commands::part("Lower"));
    work.good(commands::extrude("part-1", 40, 30, 10));
    work.good(hole("part-1", "extrude-1"));
    work.good(commands::part("Upper"));
    work.good(make("add_sketch", R"({"part":"part-2","attachment":{"plane":"top","offset":10},"entities":[)"
                                 R"({"id":"line-1","kind":"line","start":[0,0],"end":[40,0]},{"id":"line-2","kind":"line","start":[40,0],"end":[40,30]},)"
                                 R"({"id":"line-3","kind":"line","start":[40,30],"end":[0,30]},{"id":"line-4","kind":"line","start":[0,30],"end":[0,0]}],"constraints":[]})"));
    const auto sketch = work.model().parts.back()->features.back()->id;
    work.good(make("add_extrude", R"({"part":"part-2","sketch":")" + sketch + R"(","regions":["line-1+line-2+line-3+line-4"],"distance":10})"));
    const auto upper = work.model().parts.back()->features.back()->id;
    work.good(hole("part-2", upper));
    const auto *bolt = library::find_part(library::builtin_library(), "socket-head-cap-screw-metric");
    ASSERT_NE(bolt, nullptr);
    work.good(make("insert_part", R"({"file":)" + json::write(json::Value{bolt->text}) + R"(,"size":"M6 × 25","as":"part","at":[1,0,0,0,1,0,0,0,1,20,15,20]})"));
    const auto bolt_part = work.model().parts.back()->id;
    work.good(make("add_sheet", R"({"parts":["part-1","part-2",")" + bolt_part + R"("],"size":"A4","projection":"third","layout":"plain","scale":1,"views":[)" +
                                    view_at("top", 100, 140) + "]}"));
    work.good(add_section("top", point(70, 140), point(130, 140), point(100, 60)));
    const auto read = sheet(work.model(), "sheet-1");
    const auto &cuts = array(view(read, "section-A"), "cuts");
    ASSERT_EQ(cuts.size(), 2U) << json::write(json::Value{cuts});
    // the bolt is drawn whole: 31 high from its head to its end, 5 below the plates
    const auto lines = visible_lines(view(read, "section-A"));
    EXPECT_TRUE(std::any_of(lines.begin(), lines.end(), [](const std::vector<double> &n) { return std::abs(std::min(n[1], n[3]) - 44.5) < CLOSE; }));
    const double area = (40 - 6) * 10;
    EXPECT_NEAR(hatched(cuts[0], 45), area, area * 0.1);
    EXPECT_NEAR(hatched(cuts[1], 135), area, area * 0.1);
    EXPECT_NE(text(cuts[0], "body"), text(cuts[1], "body"));
    // across its axis it is cut like any other body
    work.good(make("add_sheet", R"({"parts":[")" + bolt_part + R"("],"size":"A4","projection":"third","layout":"plain","scale":1,"views":[)" +
                                    view_at("front", 100, 140) + "]}"));
    work.good(make("add_section", R"({"sheet":"sheet-2","view":"front","from":{"x":80,"y":140},"to":{"x":120,"y":140},"at":{"x":100,"y":60}})"));
    EXPECT_EQ(array(view(sheet(work.model(), "sheet-2"), "section-A"), "cuts").size(), 1U);
}

// R-DRW-006 TC-5 and C8: a line means the same from either end; the side of the click says which way the section looks, by the angle of the sheet.
TEST(section, the_side_of_the_click_is_the_way_it_looks) {
    drawings::Sheet work(plate_with_hole());
    work.good(add_section("top", point(65, 130), point(95, 130), point(80, 100)));
    work.good(add_section("top", point(95, 130), point(65, 130), point(80, 100)));
    work.good(add_section("top", point(65, 130), point(95, 130), point(80, 170)));
    const auto &views = work.model().sheets.front()->views;
    ASSERT_EQ(views.size(), 6U);
    EXPECT_EQ(*views[3].taken, *views[4].taken);
    EXPECT_NE(views[3].taken->back, views[5].taken->back);
    // in first angle the same place shows the part from the other side
    work.good(make("add_sheet", R"({"parts":["part-1"],"size":"A4","projection":"first","layout":"plain","scale":0.5,"views":[)" + view_at("top", 80, 130) + "]}"));
    work.good(make("add_section", R"({"sheet":"sheet-2","view":"top","from":{"x":65,"y":130},"to":{"x":95,"y":130},"at":{"x":80,"y":100}})"));
    EXPECT_NE(work.model().sheets.back()->views.back().taken->back, views[3].taken->back);
    // an upright line across a view from the side: the section stands beside it, at the same height
    work.good(add_section("front", point(80, 50), point(80, 70), point(140, 40)));
    EXPECT_NEAR(number(view(sheet(work.model(), "sheet-1"), "section-D"), "y"), 60, CLOSE);
    // across a view from above it stands upright, with the top of the part at the top
    work.good(add_section("top", point(80, 110), point(80, 150), point(140, 120)));
    EXPECT_TRUE(draws(view(sheet(work.model(), "sheet-1"), "section-E"), -10, 2.5, 10, 2.5));
}

// R-DRW-006 TC-5 and C9: a section and a detail need a flat view; nothing is made of a line without length or of an empty circle.
TEST(section, what_is_refused) {
    drawings::Sheet work(plate_with_hole());
    EXPECT_NE(work.run(add_section("iso", point(200, 140), point(240, 140), point(220, 60))), "ok");
    EXPECT_NE(work.run(add_section("top", point(80, 130), point(80, 130), point(80, 60))), "ok");
    EXPECT_NE(work.run(add_section("left", point(80, 130), point(90, 130), point(80, 60))), "ok");
    EXPECT_NE(work.run(add_detail("top", point(150, 130), 5, point(220, 60))), "ok") << "nothing inside";
    work.good(add_detail("top", point(80, 130), 5, point(220, 60)));
    EXPECT_NE(work.run(add_section("detail-A", point(210, 60), point(230, 60), point(220, 30))), "ok");
    EXPECT_EQ(work.model().sheets.front()->views.size(), 4U);
}

// R-DRW-006 TC-5 and C10: what is taken from a view goes with it, by moving and by removing; dimensions of a section are real sizes (R-DRW-004).
TEST(section, sections_go_with_their_view) {
    drawings::Sheet work(plate_with_hole());
    work.good(add_section("top", point(65, 130), point(95, 130), point(80, 100)));
    EXPECT_EQ(work.add("section-A", work.line("section-A", -15, -2.5, -15, 2.5), 60, 100), "ok");
    EXPECT_EQ(work.label(), "10");
    work.good(make("move_view", R"({"sheet":"sheet-1","view":"top","x":90,"y":135,"free":true})"));
    EXPECT_NEAR(number(view(sheet(work.model(), "sheet-1"), "section-A"), "x"), 90, CLOSE);
    EXPECT_NEAR(number(view(sheet(work.model(), "sheet-1"), "section-A"), "y"), 100, CLOSE);
    work.good(make("remove_view", R"({"sheet":"sheet-1","view":"top"})"));
    EXPECT_EQ(work.model().sheets.front()->views.size(), 2U);
    EXPECT_TRUE(work.dimensions().empty());
    // the document keeps it all
    const auto kept = json::write(core::drawing::to_json(*work.model().sheets.front()));
    EXPECT_EQ(json::write(core::drawing::to_json(core::drawing::sheet_of(*json::parse(kept)))), kept);
}

// R-DRW-007 TC-1: only a pocket that is cut nowhere is a hidden depth.
TEST(hidden_depth, a_blind_pocket_without_a_section) {
    const auto pocket = [](const std::string &depth) {
        return make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":8,)" + depth +
                                    R"(,"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"positions":[{"x":20,"y":20}]})");
    };
    const auto made = [&](const std::string &more) {
        std::vector<std::string> plate{commands::part("Plate"), commands::extrude("part-1", 60, 40, 10)};
        if (!more.empty())
            plate.push_back(more);
        return drawings::Sheet(plate);
    };
    EXPECT_EQ(sheet(made("").model(), "sheet-1").member("hiddenDepth"), nullptr);
    EXPECT_EQ(sheet(made(pocket(R"("through":true)")).model(), "sheet-1").member("hiddenDepth"), nullptr);
    auto blind = made(pocket(R"("depth":4)"));
    const auto read = sheet(blind.model(), "sheet-1");
    const auto *line = read.member("hiddenDepth");
    ASSERT_NE(line, nullptr);
    EXPECT_EQ(text(*line, "view"), "top");
    EXPECT_NEAR(number(*line->member("from"), "x"), 80 - 5, CLOSE) << "through the middle of the pocket";
    EXPECT_NEAR(number(*line->member("from"), "y"), 130, CLOSE);
    blind.good(add_section("top", json::write(*line->member("from")), json::write(*line->member("to")), point(80, 100),
                           line->member("fromOn") ? R"(,"fromOn":)" + json::write(*line->member("fromOn")) : ""));
    EXPECT_EQ(sheet(blind.model(), "sheet-1").member("hiddenDepth"), nullptr);
    // a section beside it does not show it
    auto beside = made(pocket(R"("depth":4)"));
    beside.good(add_section("top", point(65, 121), point(95, 121), point(80, 100)));
    EXPECT_NE(sheet(beside.model(), "sheet-1").member("hiddenDepth"), nullptr);
    beside.good(make("hide_depth_hint", R"({"sheet":"sheet-1"})"));
    beside.good(commands::distance("extrude-1", 12));
    EXPECT_EQ(sheet(beside.model(), "sheet-1").member("hiddenDepth"), nullptr) << "dismissed for good";
}

// R-DRW-007 C3, R-DRW-006 C3, C5: a saved and reopened project keeps the section with its letter and hatching, and that the hint was dismissed.
TEST(section, a_reopened_project_keeps_its_sections) {
    drawings::Sheet work(router_table(), 0.25, view_at("top", 120, 180) + "," + view_at("front", 120, 60), "Tabloid");
    work.good(add_section("front", point(60, 60), point(180, 60), point(120, 120)));
    work.good(make("hide_depth_hint", R"({"sheet":"sheet-1"})"));
    auto reopened = core::from_json(*json::parse(json::write(core::to_json(work.model()))));
    ASSERT_TRUE(std::holds_alternative<core::Model>(reopened));
    commands::Work again;
    again.document = core::Document(std::get<core::Model>(std::move(reopened)));
    const auto before = sheet(work.model(), "sheet-1"), after = sheet(again.model(), "sheet-1");
    ASSERT_NE(view(before, "section-A").member("cuts"), nullptr);
    EXPECT_EQ(json::write(*after.member("views")), json::write(*before.member("views"))); // the units are kept apart from the model
    EXPECT_EQ(after.member("hiddenDepth"), nullptr);
}

// The recess and the slots of the table top: a slot that is open at the side shows its depth there, the recess does not.
TEST(hidden_depth, the_largest_is_suggested) {
    const drawings::Sheet work(router_table(), 0.25, view_at("top", 120, 180) + "," + view_at("front", 120, 60), "Tabloid");
    const auto read = sheet(work.model(), "sheet-1");
    const auto *line = read.member("hiddenDepth");
    ASSERT_NE(line, nullptr);
    EXPECT_NEAR(number(*line->member("from"), "y"), 180, CLOSE) << "through the recess below";
}

} // namespace
