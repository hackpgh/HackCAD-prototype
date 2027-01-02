// Openings in a shell for the controls of a board (R-ELEC-028) and for its ports (R-ELEC-027 C2).
#include <cmath>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "core/electronics/cutouts.h"
#include "core/electronics/modules.h"
#include "hackcad/hc_library.h"
#include "../board_work.h"
#include "../drawing_parts.h"
#include "insert_work.h"

namespace {

using namespace insert_work;
using board_work::list, board_work::number, board_work::text;

constexpr double NEAR = 1e-3;
const std::string CUT = "board_cutouts-1";

// A board 80 x 60 x 1.6 around 0 with its lower face on z = 0, and a flat shell above its right rear quarter.
struct Covered : board_work::Drawn {
    std::string board = "board-1", body, from = "controls", shell_part;

    explicit Covered(double low = 7.4, double thick = 2) {
        slab(0, 0, 60, 50, low, thick);
    }
    // A slab from (x, y) and a height on, as the only extrusion of its part.
    void slab(double x, double y, double wide, double deep, double low, double thick) {
        std::string lines;
        const std::vector<std::pair<double, double>> corners{{x, y}, {x + wide, y}, {x + wide, y + deep}, {x, y + deep}};
        for (std::size_t i = 0; i < 4; ++i)
            lines += std::string(i ? "," : "") + R"({"id":"line-)" + std::to_string(i + 1) + R"(","kind":"line","start":)" + drawings::at(corners[i].first, corners[i].second) +
                     R"(,"end":)" + drawings::at(corners[(i + 1) % 4].first, corners[(i + 1) % 4].second) + "}";
        good(commands::part("Shell"));
        shell_part = model().parts.back()->id;
        good(commands::make("add_sketch", R"({"part":")" + shell_part + R"(","attachment":{"plane":"top","offset":)" + std::to_string(low) + R"(},"entities":[)" + lines + R"(],"constraints":[]})"));
        good(commands::make("add_extrude", R"({"part":")" + shell_part + R"(","sketch":")" + model().parts.back()->features.back()->id + R"(","regions":["line-1+line-2+line-3+line-4"],"distance":)" + std::to_string(thick) + "}"));
        body = model().parts.back()->features.back()->id;
    }
    // A button whose body is 5 mm high.
    void button(double x, double y, const std::string &value, const std::string &more = R"("height":5)") {
        part("tactile-button", x, y, more + R"(,"value":")" + value + "\"");
    }
    std::string args(const std::string &more) const {
        return R"({"part":")" + shell_part + R"(","body":")" + body + R"(","board":")" + board + R"(","from":")" + from + "\"" + (more.empty() ? "" : "," + more) + "}";
    }
    std::string cut(const std::string &more = "") { return run(commands::make("add_board_cutouts", args(more))); }
    std::string change(const std::string &more) { return run(commands::make("edit_board_cutouts", R"({"feature":")" + CUT + "\"," + more + "}")); }
    // What the dialog is told, which must fit the schema.
    Value ask(const std::string &of) const {
        const auto asked = *json::parse(R"({"args":)" + of + "}");
        for (const auto &[known, read] : core::apart_views())
            if (known == "board_cutouts_preview") {
                auto answer = read(model(), asked, [] { return false; });
                EXPECT_EQ(schema::check(answer, *schema::definition("view:board_cutouts_preview")).value_or(""), "") << json::write(answer);
                return answer;
            }
        throw std::runtime_error("no preview");
    }
    Value preview(const std::string &more = "") const { return ask(args(more)); }
    const eval::StepReport report() const {
        const auto all = *eval::evaluate(eval::plan_of(model()), {.cache = cache});
        for (const auto &step : all.body(body)->steps)
            if (step.id == CUT)
                return step;
        throw std::runtime_error("no step");
    }
    // How wide the opening at a point is along x at a height; 0 when it is closed there.
    double wide(double x, double y, double z, kernel::Vec3 way = {1, 0, 0}) const {
        const auto met = kernel::crossings(shape(body), {x, y, z}, way);
        EXPECT_TRUE(met);
        double low = -1000, high = 1000;
        for (const double at : *met)
            (at < 0 ? low : high) = at < 0 ? std::max(low, at) : std::min(high, at);
        return high - low;
    }
    bool closed(double x, double y) const { return first_material(body, x, y, 200).has_value(); }
};

std::string cap(const std::string &controls, const std::string &more) { return R"({"controls":[)" + controls + "]," + more + "}"; }
std::string round_cap(const std::string &control, double size, const std::string &more = "") {
    return cap("\"" + control + "\"", R"("shape":"round","size":)" + std::to_string(size) + (more.empty() ? "" : "," + more));
}
std::string caps(const std::string &all) { return R"("caps":[)" + all + "]"; }

Value named(const Value &answer, const std::string &id, const char *in = "controls") {
    for (const auto &row : list(answer, in))
        if (text(row, "id") == id)
            return row;
    throw std::runtime_error("no row " + id);
}

// A board from measurements, 100 x 70 x 1.6 with its lower face on z = 0, and a wall 2 mm thick in front of its right edge.
struct Walled : Covered {
    explicit Walled(const std::string &ports, double gap = 1) {
        good(commands::make("add_reference_board", R"({"length":100,"width":70,"above":15,)" + place(0, 0, 0) + R"(,"ports":[)" + ports + "]}"));
        board = "reference_board-1";
        from = "ports";
        slab(50 + gap, 0, 2, 50, -10, 30);
    }
};

std::string port(const std::string &name, double distance, double width, double height, double above = 1) {
    return R"({"name":")" + name + R"(","edge":"right","distance":)" + std::to_string(distance) + R"(,"width":)" + std::to_string(width) + R"(,"height":)" + std::to_string(height) +
           R"(,"above":)" + std::to_string(above) + "}";
}

} // namespace

// R-ELEC-028 TC-1
TEST(cutouts, controls_get_openings_as_large_as_their_caps_and_the_room) {
    Covered work;
    work.button(10, 30 - 10, "A");
    work.button(30, 20, "Fire");
    work.button(48 - 10, 5, "Menu");
    ASSERT_EQ(work.cut(caps(round_cap("S1", 9) + "," + cap("\"S2\"", R"("shape":"cross","size":22,"arm":8)"))), "ok");
    EXPECT_EQ(work.step_name(), "Cutout 1");
    EXPECT_EQ(work.report().state, eval::State::check) << "S3 has no cap size";
    const auto inside = [&](double x, double y, kernel::Vec3 way = {1, 0, 0}) { return work.wide(x, y, 7.5, way); };
    EXPECT_NEAR(inside(10, 20), 9.4, NEAR);
    EXPECT_NEAR(inside(30, 20), 22.4, NEAR);
    EXPECT_NEAR(inside(30, 20, {0, 1, 0}), 22.4, NEAR);
    EXPECT_NEAR(inside(30 + 9, 20, {0, 1, 0}), 8.4, NEAR);
    EXPECT_NEAR(work.wide(10, 20, 9.4 - 0.3), 9.4 + 0.6, NEAR); // halfway up the chamfer
    EXPECT_NEAR(work.wide(10, 20, 9.4 - 0.001), 9.4 + 1.2, 0.01);
    EXPECT_NEAR(work.wide(30, 20, 9.4 - 0.001), 22.4 + 1.2, 0.01);
    EXPECT_TRUE(work.closed(38, 5));
    const auto menu = named(work.ask(R"({"feature":")" + CUT + "\"}"), "S3");
    EXPECT_EQ(text(menu, "state"), "size");

    // It follows the control.
    work.put("place_on_board", R"("part":"S1","x":13,"y":20)");
    EXPECT_NEAR(inside(13, 20), 9.4, NEAR);
    EXPECT_TRUE(work.closed(13 - 4.7 - 0.6 - 0.5, 20));

    ASSERT_EQ(work.change(R"("clearance":"0.6 mm","chamfer":0)"), "ok");
    EXPECT_NEAR(inside(13, 20), 9.6, NEAR);
    EXPECT_NEAR(work.wide(13, 20, 9.399), 9.6, NEAR);
    ASSERT_TRUE(work.document.undo());
    EXPECT_NEAR(inside(13, 20), 9.4, NEAR);
}

// R-ELEC-028 TC-2
TEST(cutouts, the_section_tells_how_far_a_cap_stands_out) {
    for (const auto &[low, thick, above] : {std::array{7.4, 2.0, 1.2}, {7.4, 3.5, -0.3}, {7.4, 3.2, 0.0}}) {
        Covered work(low, thick);
        work.button(20, 20, "A");
        const auto settings = caps(round_cap("S1", 8, R"("height":4)"));
        const auto row = named(work.preview(settings), "S1");
        EXPECT_NEAR(number(row, "above"), above, NEAR);
        EXPECT_NEAR(number(row, "control"), 5, NEAR);
        EXPECT_NEAR(number(row, "inside"), low - 1.6, NEAR);
        EXPECT_NEAR(number(row, "outside"), low + thick - 1.6, NEAR);
        ASSERT_EQ(work.cut(settings), "ok");
        const auto report = work.report();
        if (above > 0.1)
            EXPECT_EQ(report.state, eval::State::built) << report.check;
        else
            EXPECT_NE(report.check.find(above < -0.1 ? "0.3 mm below the case" : "level with the case"), std::string::npos) << report.check;
    }
}

TEST(cutouts, a_thin_wall_between_two_openings_is_told) {
    Covered work;
    work.button(10, 20, "A");
    work.button(19.9, 20, "B"); // 9.9 apart; openings of 9.4 leave 0.5
    const auto settings = caps(round_cap("S1", 9) + "," + round_cap("S2", 9));
    const auto answer = work.preview(settings);
    for (const auto &id : {"S1", "S2"})
        EXPECT_NEAR(number(named(answer, id), "wall"), 0.5, NEAR);
    EXPECT_EQ(text(named(answer, "S1"), "nearest"), "B");
    ASSERT_EQ(work.cut(settings + R"(,"chamfer":0)"), "ok");
    EXPECT_NE(work.report().check.find("Only 0.5 mm of wall"), std::string::npos);
    work.put("place_on_board", R"("part":"S2","x":20.3,"y":20)");
    EXPECT_EQ(work.report().check, "");
}

TEST(cutouts, a_stick_that_meets_the_shell_is_told_with_the_angle) {
    Covered work(20, 2);
    work.part("analog-stick", 20, 20);
    // The neck of 4 mm turns about a point 5 mm over the board and meets the upper edge of the opening, 20.4 mm over the board there.
    const double up = 20.4 - 5, angle = 20 * insert_work::PI / 180;
    const double half = up * std::tan(angle) + 2 / std::cos(angle);
    const auto stick = [&](double size, double height = 10) {
        return caps(cap("\"" + text(list(work.preview(), "controls").front(), "id") + "\"",
                        R"("shape":"stick","size":)" + std::to_string(size) + R"(,"height":)" + std::to_string(height) + R"(,"neck":4,"thick":3,"pivot":5,"tilt":25)"));
    };
    const auto touches = [&](const std::string &settings) { return number(list(work.preview(settings), "controls").front(), "touches"); };
    EXPECT_NEAR(touches(stick(2 * half - 0.4) + R"(,"chamfer":0)"), 20, 0.01);
    EXPECT_NEAR(touches(stick(2 * half + 4, 14) + R"(,"chamfer":0)"), 25, 1e-6);
    ASSERT_EQ(work.cut(stick(2 * half - 0.4) + R"(,"chamfer":0)"), "ok");
    EXPECT_NE(work.report().check.find("touches the case at 20 degrees"), std::string::npos) << work.report().check;
}

TEST(cutouts, four_switches_share_one_cross) {
    Covered work;
    work.button(30, 40, "Up");
    work.button(30, 20, "Down");
    work.button(20, 30, "Left");
    work.button(40, 30, "Right");
    EXPECT_EQ(list(work.preview(), "dpad").size(), 4);
    EXPECT_EQ(list(work.preview(), "controls").size(), 4);
    const auto settings = caps(cap(R"("S1","S2","S3","S4")", R"("shape":"cross","size":26,"arm":9)"));
    const auto rows = list(work.preview(settings), "controls");
    ASSERT_EQ(rows.size(), 1);
    EXPECT_EQ(text(rows.front(), "name"), "D-pad");
    ASSERT_EQ(work.cut(settings), "ok");
    EXPECT_NEAR(work.wide(30, 30, 7.5), 26.4, NEAR);
    EXPECT_NEAR(work.wide(30, 40, 7.5), 9.4, NEAR);
}

TEST(cutouts, says_why_nothing_can_be_cut) {
    Covered work;
    EXPECT_NE(work.cut().find("no buttons"), std::string::npos);
    work.button(-20, -20, "A"); // the shell is not over it
    EXPECT_NE(text(work.preview(caps(round_cap("S1", 9))), "problem").find("over none"), std::string::npos);
    EXPECT_NE(text(work.preview(), "problem").find("size of a cap"), std::string::npos);
    work.button(20, 20, "B");
    EXPECT_NE(text(work.preview(caps(round_cap("S2", 9)) + R"(,"chamfer":2)"), "problem").find("as deep as the case is thick"), std::string::npos);
    EXPECT_NE(work.cut(caps(cap("\"S2\"", R"("shape":"cross","size":9,"arm":9)"))).find("arms of a cross"), std::string::npos);
    EXPECT_NE(work.cut(caps(round_cap("S2", 9) + "," + round_cap("S2", 8))).find("one cap only"), std::string::npos);
    work.from = "ports";
    EXPECT_NE(work.cut().find("Nothing is known of ports"), std::string::npos);
    work.from = "controls";
    // At the edge of the shell, and ticked off.
    work.button(20, 2, "C");
    EXPECT_TRUE(*named(work.preview(caps(round_cap("S3", 9))), "S3").member("beside")->as<bool>());
    const auto off = named(work.preview(caps(round_cap("S2", 9) + "," + round_cap("S3", 9)) + R"(,"off":["S3"])"), "S3");
    EXPECT_EQ(text(off, "state"), "off");
}

TEST(cutouts, controls_on_the_lower_side_open_downward) {
    Covered work(-9, 2);
    work.button(20, 20, "Shoulder", R"("height":5,"side":"bottom")");
    const auto settings = caps(round_cap("S1", 9, R"("height":5)"));
    const auto row = named(work.preview(settings), "S1");
    EXPECT_NEAR(number(row, "inside"), 7, NEAR);
    EXPECT_NEAR(number(row, "above"), 1, NEAR);
    ASSERT_EQ(work.cut(settings), "ok");
    EXPECT_NEAR(work.wide(20, 20, -7.1), 9.4, NEAR);
    EXPECT_NEAR(work.wide(20, 20, -8.999), 10.6, 0.01);
}

// R-ELEC-027 C2
TEST(cutouts, ports_get_openings_in_a_shell_that_a_member_drew) {
    // Distances on the right edge are from its front end: y = distance - 35.
    Walled work(port("USB-C", 50, 9, 3.2) + "," + port("microSD", 70, 12, 1.8));
    const std::string usb = "reference_board-1/USB-C", card = "reference_board-1/microSD";
    EXPECT_EQ(number(named(work.preview(), usb, "ports"), "gap"), number(named(work.preview(), card, "ports"), "gap"));
    EXPECT_NEAR(number(named(work.preview(), usb, "ports"), "gap"), 1, NEAR);
    ASSERT_EQ(work.cut(R"("notches":[")" + card + "\"]"), "ok");
    EXPECT_EQ(work.report().state, eval::State::built);
    const double usb_z = 1.6 + 1 + 1.6, card_z = 1.6 + 1 + 0.9;
    EXPECT_NEAR(work.wide(52, 15, usb_z, {0, 1, 0}), 11, NEAR);
    EXPECT_NEAR(work.wide(52, 15, usb_z, {0, 0, 1}), 5.2, NEAR);
    EXPECT_NEAR(work.wide(52, 35, card_z, {0, 1, 0}), 14, NEAR);
    EXPECT_NEAR(work.wide(52, 35, card_z, {0, 0, 1}), 1.9 + 6, NEAR);
    ASSERT_EQ(work.change(R"("off":[")" + usb + "\"]"), "ok");
    EXPECT_LT(work.wide(52, 15, usb_z, {0, 1, 0}), 0.001 + 2000);
    EXPECT_EQ(text(named(work.ask(R"({"feature":")" + CUT + "\"}"), usb, "ports"), "state"), "opening");
}

TEST(cutouts, ports_far_from_the_shell_are_listed_with_their_distance) {
    Walled work(port("USB-C", 50, 9, 3.2), 4);
    const auto row = list(work.preview(), "ports").front();
    EXPECT_EQ(text(row, "state"), "far");
    EXPECT_NEAR(number(row, "gap"), 4, NEAR);
    EXPECT_NE(text(work.preview(), "problem").find("within 3 mm"), std::string::npos);
}

// A display with the readings of V1 on z = 0, and a flat shell above it.
struct Screened : Covered {
    explicit Screened(const std::string &where = place(0, 0, 0)) {
        const auto file = json::write(Value{json::Object{{"width", {121.0}}, {"height", {76.0}}, {"thickness", {8.0}}, {"pictureWidth", {108.0}}, {"pictureHeight", {65.0}},
                                                                     {"left", {8.6}}, {"top", {4.1}}, {"name", {std::string("My display")}}, {"date", {std::string("2027-01-01")}}}});
        const char *answer = nullptr;
        EXPECT_EQ(hc_measured_display(file.c_str(), &answer), HC_OK);
        EXPECT_EQ(insert(text(*json::parse(answer), "file"), where), "ok");
        board = model().parts.back()->features.back()->id;
        from = "displays";
        slab(-80, -80, 160, 160, 9, 2);
    }
};

// R-ELEC-038 TC-1: C2
TEST(cutouts, the_window_of_a_display_is_around_its_picture) {
    Screened work;
    const auto row = list(work.preview(), "controls").front();
    EXPECT_EQ(text(row, "state"), "opening");
    EXPECT_EQ(text(row, "shape"), "window");
    EXPECT_EQ(number(row, "size"), 108);
    EXPECT_EQ(number(row, "arm"), 65);
    ASSERT_EQ(work.cut(R"("chamfer":0)"), "ok");
    EXPECT_EQ(work.report().state, eval::State::built);
    EXPECT_NEAR(work.wide(2.1, 1.4, 10), 108, NEAR);
    EXPECT_NEAR(work.wide(2.1, 1.4, 10, {0, 1, 0}), 65, NEAR);
    for (const double side : {-1.0, 1.0}) {
        EXPECT_TRUE(work.closed(2.1 + side * 54.01, 1.4));
        EXPECT_FALSE(work.closed(2.1 + side * 53.99, 1.4));
        EXPECT_TRUE(work.closed(2.1, 1.4 + side * 32.51));
        EXPECT_FALSE(work.closed(2.1, 1.4 + side * 32.49));
    }
    ASSERT_EQ(work.change(R"("clearance":1)"), "ok");
    EXPECT_NEAR(work.wide(2.1, 1.4, 10), 109, NEAR);
}

TEST(cutouts, the_window_follows_a_display_that_is_turned) {
    Screened work(R"("at":[0,-1,0,1,0,0,0,0,1,5,7,0])"); // a quarter turn to the left
    ASSERT_EQ(work.cut(R"("chamfer":0)"), "ok");
    EXPECT_FALSE(work.closed(5 - 1.4, 7 + 2.1 + 53.9));
    EXPECT_TRUE(work.closed(5 - 1.4, 7 + 2.1 + 54.1));
    EXPECT_FALSE(work.closed(5 - 1.4 + 32.4, 7 + 2.1));
    EXPECT_TRUE(work.closed(5 - 1.4 + 32.6, 7 + 2.1));
}

TEST(cutouts, a_board_without_a_known_picture_says_what_to_do) {
    Covered work;
    work.button(10, 10, "A");
    work.from = "displays";
    EXPECT_NE(text(work.preview(), "problem").find("Measure the display"), std::string::npos);
    EXPECT_NE(work.cut(), "ok");
}
