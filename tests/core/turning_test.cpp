// A turned part from its half profile (R-WOOD-013) and its template at full size (R-WOOD-014).
#include "core/drawing/layout.h"
#include "core/eval/model_turning.h"
#include "core/kernel/face.h"
#include "core/kernel/motion.h"
#include "core/print/process.h"
#include "solids.h"
#include "turning_work.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

using namespace turning_work;
using params_fixtures::refusal;
using params_fixtures::run;
using Says = std::vector<std::string>;

namespace {

std::string turn(json::Object more = {}) {
    more.emplace("sketch", json::Value{std::string("sketch-1")});
    return command("add_turning", std::move(more));
}
std::string edit(json::Object more) {
    more.emplace("feature", json::Value{std::string("turning-1")});
    return command("edit_turning", std::move(more));
}

/** The blank stood up, with its top end at 0 and its axis at 0,0, in mm. */
kernel::Shape upright(const Lathe &lathe) {
    const auto stood = kernel::placed(lathe.shape(), kernel::turned({{0, 0, 0}, {0, 1, 0}}, 90))->shape;
    const auto box = kernel::bounding_box(stood);
    return *kernel::moved(stood, {-(box->low.x + box->high.x) / 2, -(box->low.y + box->high.y) / 2, -box->high.z});
}

double number(const json::Value &object, const char *name) { return *object.member(name)->as<double>(); }
const json::Array &list(const json::Value &object, const char *name) { return *object.member(name)->as<json::Array>(); }
std::string word(const json::Value &object, const char *name) { return *object.member(name)->as<std::string>(); }

/** The numbers of the marks of a style on a page, by its number from 0. */
std::vector<std::vector<double>> marks(const json::Value &drawing, std::size_t page, const std::string &style) {
    std::vector<std::vector<double>> all;
    for (const auto &mark : list(list(drawing, "pages")[page], "marks"))
        if (word(mark, "style") == style) {
            all.emplace_back();
            for (const auto &one : list(mark, "numbers"))
                all.back().push_back(*one.as<double>());
        }
    return all;
}

} // namespace

// R-WOOD-013 TC-1, F-WOOD-5 AC1 and AC2
TEST(turning, a_leg_is_square_above_its_station_and_round_below) {
    Lathe lathe;
    lathe.start();
    lathe.draw(LEG, STATIONS);
    EXPECT_EQ(lathe.faults({{"square", {5 * INCH}}}), Says{});
    run(lathe, turn({{"square", {std::string("5")}}}));
    const auto leg = upright(lathe);
    EXPECT_NEAR(solids::section_at(leg, -2 * INCH) / (INCH * INCH), 2.25 * 2.25, 0.001);
    // Close above a corner of the outline, or below it, the section is as good as there.
    const auto across = [&](double from_top, double beside) { return 2 * std::sqrt(solids::section_at(leg, -(from_top + beside) * INCH) / std::numbers::pi) / INCH; };
    for (const auto &[from_top, diameter] : std::vector<std::pair<double, double>>{{5.5, 2}, {6.5, 1.5}, {7.5, 1.875}, {17, 1.125}, {18.25, 1.375}})
        EXPECT_NEAR(across(from_top, -0.0005), diameter, 0.001) << from_top;
    const auto box = kernel::bounding_box(leg);
    EXPECT_NEAR((box->high.x - box->low.x) / INCH, 2.25, 0.0005);
    EXPECT_NEAR((box->high.y - box->low.y) / INCH, 2.25, 0.0005);
    EXPECT_NEAR((box->high.z - box->low.z) / INCH, 18.25, 0.0005);
}

// R-WOOD-013 TC-2: C4, C5 with an empty field, and C7
TEST(turning, a_round_part_keeps_the_size_of_its_blank_in_the_cut_list) {
    Lathe lathe;
    lathe.start();
    lathe.draw({{0, 0}, {1, 0}, {1, 18.25}, {0, 18.25}});
    run(lathe, turn());
    EXPECT_NEAR(solids::measured(lathe.shape()).volume / std::pow(INCH, 3), std::numbers::pi * 18.25, std::numbers::pi * 18.25 / 1000);
    const auto cuts = stock::read_cuts(lathe, json::Value{json::Object{}});
    ASSERT_EQ(list(cuts, "cuts").size(), 1U);
    const auto &one = list(cuts, "cuts")[0];
    EXPECT_EQ(word(*one.member("stock"), "id"), "turning-square");
    for (const auto &[side, inches] : std::map<std::string, double>{{"length", 18.25}, {"width", 2.25}, {"thickness", 2.25}})
        EXPECT_NEAR(number(*one.member("finished"), side.c_str()) / INCH, inches, 1e-6) << side;
    const auto bodies = core::print::bodies_for(*lathe.document().snapshot(), core::print::Output::cut_lists);
    EXPECT_EQ(bodies.size(), 1U);
}

// R-WOOD-013.C1: the centre line lies on the axis of the blank, from every side of it.
TEST(turning, the_centre_line_is_the_axis_of_the_blank) {
    Lathe lathe;
    const auto plan = eval::plan_of(*lathe.document().snapshot(), "stock_cut-1");
    for (const std::string facing : {"up", "down", "left", "right"}) {
        const auto found = eval::model_turning::blank_of(plan, "stock_cut-1", facing);
        const auto &blank = std::get<eval::model_turning::Blank>(found);
        EXPECT_NEAR(blank.plane.origin.x, 0, 1e-9);
        EXPECT_NEAR(blank.plane.origin.y, 1.125 * INCH, 1e-9);
        EXPECT_NEAR(blank.plane.origin.z, 1.125 * INCH, 1e-9);
        EXPECT_NEAR(blank.length, 18.25 * INCH, 1e-9);
        const auto &n = blank.plane.normal, &x = blank.plane.x_axis;
        EXPECT_NEAR(n.y * x.z - n.z * x.y, -1, 1e-9) << "Y runs to the top end: " << facing;
        EXPECT_EQ(eval::model_turning::facing_of(*eval::body_in(plan, "stock_cut-1"), n), facing);
    }
    const auto sketch = lathe.start();
    EXPECT_EQ(params_fixtures::feature(lathe.document(), sketch)->name, "Turning profile 1");
    EXPECT_EQ(lathe.document().snapshot()->parts.size(), 1U);
    EXPECT_EQ(refusal(lathe, command("start_turning", {{"face", Lathe::top()}})), ""); // another one, to try another shape
}

TEST(turning, the_centre_line_stays) {
    Lathe lathe;
    lathe.start();
    lathe.draw(LEG, STATIONS);
    EXPECT_NE(refusal(lathe, command("edit_sketch", {{"feature", {std::string("sketch-1")}}, {"tool", {std::string("trim")}}, {"points", {json::Array{{json::Array{{0.0}, {-250.0}}}}}}, {"reach", {1.0}}})), "");
    EXPECT_NE(refusal(lathe, command("set_construction", {{"feature", {std::string("sketch-1")}}, {"entities", {json::Array{{std::string("line-1")}}}}, {"construction", {true}}})), "");
    EXPECT_EQ(refusal(lathe, command("attach_sketch", {{"feature", {std::string("sketch-1")}}, {"attachment", {json::Object{{"plane", {std::string("top")}}}}}})), "A turning profile stays on the axis of its blank.");
    // It is as long as the blank is, and the part is turned again.
    run(lathe, turn({{"square", {std::string("5")}}}));
    run(lathe, command("edit_stock_cut", {{"feature", {std::string("stock_cut-1")}}, {"length", {std::string("20 in")}}}));
    const auto view = lathe.view("turning", {json::Object{{"feature", {std::string("sketch-1")}}}});
    EXPECT_NEAR(number(view, "length"), 20 * INCH, 1e-6);
    EXPECT_EQ(word(view, "step"), "turning-1");
    EXPECT_EQ(lathe.faults(), Says{});
}

TEST(turning, only_a_square_blank_from_a_stock_is_turned) {
    Lathe flat(2.25, "3 in");
    EXPECT_EQ(refusal(flat, command("start_turning", {{"face", Lathe::top()}})), "The blank must be square: its width and thickness must be the same.");
    joint_work::Shop shop;
    shop.board("Post", {0, 0, 0}, {2, 2, 20});
    const json::Value face{json::Object{{"feature", {std::string("extrude-1")}}, {"path", {std::string("extrude-1/region(line-1,line-2,line-3,line-4)/end")}}}};
    EXPECT_EQ(refusal(shop, command("start_turning", {{"face", face}})), "Cut the blank from a stock first: a turned part starts as a square part from a stock.");
    Lathe lathe;
    lathe.start();
    lathe.draw(LEG);
    run(lathe, turn());
    EXPECT_EQ(refusal(lathe, turn()), "This part is turned already, by Turning 1.");
}

// R-WOOD-013.C6
TEST(turning, says_what_is_wrong_with_the_outline) {
    const auto with = [](const Places &places) {
        Lathe lathe;
        lathe.start();
        lathe.draw(places);
        const auto says = lathe.faults();
        EXPECT_EQ(refusal(lathe, turn()), says.empty() ? "" : says.front());
        return says;
    };
    EXPECT_EQ(with({{0, 0}, {1.25, 0}, {1.25, 18}, {0, 18}}), Says{"The blank is 2 1/4 in"});
    EXPECT_EQ(with({{0, 0}, {1, 2}, {-0.5, 9}, {1, 12}, {0, 18}}).front(), "Stay on one side of the centre line");
    EXPECT_EQ(with({{0.5, 0}, {1, 0}, {1, 18}, {0, 18}}), Says{"Close the outline at the centre line"});
    EXPECT_EQ(with({{0, 0}, {-1, 0}, {-1, 18}, {0, 18}}), Says{}) << "either side will do";
    Lathe lathe;
    lathe.start();
    EXPECT_EQ(lathe.faults(), Says{"Close the outline at the centre line"});
    lathe.draw(LEG, STATIONS);
    EXPECT_EQ(lathe.faults({{"square", {4 * INCH}}}), Says{"The outline starts 5 in from the top. Draw it up to 4 in, or keep the blank square down to 5 in"});
    EXPECT_EQ(lathe.faults({{"square", {19 * INCH}}}), Says{"Keep square above must be less than the length of the blank, 18 1/4 in"});
}

// R-WOOD-013.C2 and C5: a diameter is twice the distance, and what is typed again turns the part again.
TEST(turning, another_diameter_and_less_that_is_square) {
    Lathe lathe;
    lathe.start();
    lathe.draw(LEG);
    run(lathe, Lathe::size(3, 1.25));
    const auto stations = lathe.view("turning", {json::Object{{"feature", {std::string("sketch-1")}}}});
    ASSERT_EQ(list(stations, "stations").size(), 1U);
    EXPECT_NEAR(number(list(stations, "stations")[0], "diameter") / INCH, 1.25, 1e-9);
    run(lathe, turn({{"square", {std::string("6")}}}));
    const auto square = solids::section_at(upright(lathe), -5.7 * INCH);
    EXPECT_NEAR(square / (INCH * INCH), 2.25 * 2.25, 0.001);
    run(lathe, edit({{"square", {std::string("5")}}}));
    EXPECT_LT(solids::section_at(upright(lathe), -5.7 * INCH), square * 0.7);
    run(lathe, edit({{"round", {true}}}));
    EXPECT_NEAR(kernel::bounding_box(upright(lathe))->low.z / INCH, -13.25, 0.001) << "what lies above the outline is turned away";
    EXPECT_EQ(refusal(lathe, edit({{"round", {true}}, {"square", {5.0}}})), "A part is `round` all over or stays square above `square`, not both.");
    ASSERT_TRUE(lathe.undo());
    EXPECT_LT(solids::section_at(upright(lathe), -5.7 * INCH), square * 0.7);
}

// R-WOOD-014 TC-1: where all lies on the pages; sheet_pdf_test.cpp measures the file.
TEST(turning_template, a_leg_of_18_in_takes_two_letter_pages) {
    Lathe lathe;
    lathe.start();
    lathe.draw(LEG, STATIONS);
    run(lathe, turn({{"square", {std::string("5")}}}));
    const auto drawing = lathe.pages();
    const auto &pages = list(drawing, "pages");
    ASSERT_EQ(pages.size(), 2U);
    EXPECT_NEAR(number(*drawing.member("paper"), "width"), 11 * INCH, 1e-9);
    EXPECT_NEAR(number(*drawing.member("paper"), "height"), 8.5 * INCH, 1e-9);
    EXPECT_NEAR(number(pages[0], "from"), 0, 1e-9);
    EXPECT_NEAR(number(pages[0], "to"), 10 * INCH, 1e-6);
    EXPECT_NEAR(number(pages[1], "from"), 9.5 * INCH, 1e-6);
    EXPECT_NEAR(number(pages[1], "to"), 18.25 * INCH, 1e-6);
    const auto stations = marks(drawing, 0, "station");
    ASSERT_EQ(stations.size(), 3U);
    EXPECT_NEAR((stations[2][0] - stations[0][0]) / INCH * 72, 144, 0.001);
    EXPECT_NEAR(number(*drawing.member("check"), "side") / INCH * 72, 72, 1e-9);
    EXPECT_EQ(word(*drawing.member("check"), "text"), "1 in");
    // The same crosses on both pages, 9 1/2 in apart.
    const auto left = marks(drawing, 0, "cross"), right = marks(drawing, 1, "cross");
    ASSERT_EQ(left.size(), 8U);
    ASSERT_EQ(right.size(), 8U);
    for (std::size_t i = 0; i < 8; ++i) {
        EXPECT_NEAR(left[i][0] - right[i][0], 9.5 * INCH, 1e-6);
        EXPECT_NEAR(left[i][1], right[i][1], 1e-9);
    }
    // C1: the square part and both halves of the outline, and nothing off the margins.
    EXPECT_EQ(marks(drawing, 0, "square").size(), 4U);
    EXPECT_FALSE(marks(drawing, 1, "outline").empty());
    for (std::size_t page = 0; page < 2; ++page)
        for (const char *style : {"outline", "centre", "square", "station"})
            for (const auto &line : marks(drawing, page, style))
                for (const std::size_t x : {0U, 2U}) {
                    EXPECT_GE(line[x], INCH / 2 - 1e-6);
                    EXPECT_LE(line[x], 10.5 * INCH + 1e-6);
                }
    EXPECT_EQ(list(lathe.pages("Tabloid"), "pages").size(), 2U); // 16 in and 2 3/4 in
}

// R-WOOD-014 TC-2
TEST(turning_template, the_table_has_a_row_for_each_station) {
    Lathe lathe;
    lathe.start();
    lathe.draw(LEG, STATIONS);
    run(lathe, turn({{"square", {std::string("5")}}}));
    const auto drawing = lathe.pages();
    const auto &stations = list(drawing, "stations");
    ASSERT_EQ(stations.size(), 5U);
    EXPECT_EQ(word(*stations[1].member("fromTopText"), "text"), "6 1/2");
    EXPECT_EQ(word(*stations[1].member("diameterText"), "text"), "1 1/2");
    const auto &rows = list(list(drawing, "pages")[0], "rows");
    ASSERT_EQ(rows.size(), 1U);
    EXPECT_EQ(number(rows[0], "first"), 0);
    EXPECT_EQ(number(rows[0], "count"), 5);
}

TEST(turning_template, arcs_go_on_over_the_edge_of_a_page) {
    Lathe lathe;
    lathe.start();
    run(lathe, command("draw_shape", {{"feature", {std::string("sketch-1")}}, {"shape", {std::string("arc")}}, {"reach", {0.01}},
                                      {"points", {json::Array{{json::Array{{0.0}, {0.0}}}, {json::Array{{INCH}, {-9.125 * INCH}}}, {json::Array{{0.0}, {-18.25 * INCH}}}}}}}));
    run(lathe, turn());
    const auto drawing = lathe.pages();
    for (const std::size_t page : {0U, 1U}) {
        const auto arcs = marks(drawing, page, "outline");
        ASSERT_EQ(arcs.size(), 2U);
        const double low = page ? 0.5 : 0.5, high = page ? 9.25 : 10.5; // of what is drawn, in inches from the edge of the page
        for (const auto &arc : arcs) {
            ASSERT_EQ(arc.size(), 5U);
            const double one = arc[0] + arc[2] * std::cos(arc[3]), other = arc[0] + arc[2] * std::cos(arc[4]);
            const double least = std::min(one, other), most = std::max(one, other);
            EXPECT_NEAR(least / INCH, low, 1e-6);
            EXPECT_NEAR(most / INCH, high, 1e-6);
            EXPECT_LT(arc[4] - arc[3], 1) << "the short way round";
        }
        const double middle = marks(drawing, page, "centre")[0][1];
        const auto side = [&](const std::vector<double> &arc) { return arc[1] + arc[2] * std::sin((arc[3] + arc[4]) / 2) - middle; };
        EXPECT_NEAR(side(arcs[0]), -side(arcs[1]), 1e-6);
        EXPECT_GT(std::abs(side(arcs[0])), INCH / 2);
    }
    EXPECT_EQ(list(drawing, "stations").size(), 0U);
}

TEST(turning_template, many_stations_and_thick_parts) {
    Lathe lathe;
    lathe.start();
    Places places{{0, 0}};
    std::vector<std::size_t> sized;
    for (int i = 0; i <= 70; ++i) {
        sized.push_back(places.size());
        places.emplace_back(i % 2 ? 1 : 0.9, 0.2 + i * 0.25);
    }
    places.emplace_back(0, places.back().second);
    lathe.draw(places);
    run(lathe, turn());
    const auto drawing = lathe.pages();
    double rows = 0;
    for (const auto &page : list(drawing, "pages"))
        for (const auto &part : list(page, "rows")) {
            EXPECT_EQ(number(part, "first"), rows);
            rows += number(part, "count");
        }
    EXPECT_EQ(rows, 71);
    // No number of a station lies on another.
    for (const auto &page : list(drawing, "pages")) {
        const auto &tags = list(page, "tags");
        for (std::size_t i = 0; i < tags.size(); ++i)
            for (std::size_t k = 0; k < i; ++k) {
                const auto &a = list(tags[i], "at"), &b = list(tags[k], "at");
                EXPECT_GE(std::hypot(*a[0].as<double>() - *b[0].as<double>(), *a[1].as<double>() - *b[1].as<double>()), 6) << i << " " << k;
            }
    }
    Lathe thick(6, "6 in");
    thick.start();
    thick.draw({{0, 0}, {2.9, 0}, {2.9, 18}, {0, 18}});
    run(thick, turn());
    EXPECT_EQ(word(thick.pages(), "problem"), "This part is too wide for Letter paper. Choose Tabloid");
    EXPECT_FALSE(thick.pages("Tabloid").member("problem"));
}
