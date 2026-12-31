// Cables between two connectors (R-ELEC-037): their curve, where they are bent too much or go through a body, how they travel, and the
// cable chain. A cable leaves an LED upwards.
#include "core/electronics/cable_curve.h"
#include "core/electronics/design_check.h"
#include "core/electronics/wire_list.h"
#include "core/library/parts_list.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "circuit_work.h"

namespace {

using circuit_work::Array;
using circuit_work::list_of;
using circuit_work::number_of;
using circuit_work::text_of;
using json::Object;
using json::Value;

struct Cables : circuit_work::Circuit {
    /** A cable from D1 to D2, 3 mm thick. */
    void cable(const std::string &more = {}, const std::string &from = "D1.1", const std::string &to = "D2.1") {
        act("add_cable", ends(from, to, R"(,"name":"Display cable","thickness":3)" + more));
    }
    void change(const std::string &more, const std::string &id = "cable-1") { act("edit_cable", R"({"cable":")" + id + "\"," + more + "}"); }

    /** The rows of the design check about cables. */
    Array findings() const {
        const auto answer = core::electronics::read_design_check(model(), Value{Object{}}, [] { return false; });
        EXPECT_EQ(schema::check(answer, *schema::definition("view:design_check")).value_or(""), "") << json::write(answer);
        Array rows;
        for (const auto &row : list_of(answer, "rows"))
            if (text_of(row, "kind") == "cable")
                rows.push_back(row);
        return rows;
    }
    /** Their states, with spaces between them. */
    std::string states() const {
        std::string all;
        for (const auto &row : findings())
            all += (all.empty() ? "" : " ") + text_of(row, "state");
        return all;
    }
    Value chain() const { return list_of(read("wiring_list"), "chains").at(0); }

    /** A carriage on a rail, a joint between them, and an LED on each, 100 mm apart. */
    void slide(const std::string &travel = R"("lowest":0,"highest":500)", const std::string &joint = "slider") {
        const auto rail = place(box("Rail", 1000, 20, 20)), carriage = place(box("Carriage", 1000, 20, 20));
        join(joint, edge(rail, "end", "line-1"), edge(carriage, "end", "line-1"), travel.empty() ? "" : R"(,"limits":{"travel":{)" + travel + "}}");
        const auto parts = model().parts;
        insert("led-red", 0, 0, -30, R"(,"into":")" + parts[0]->id + "\"");
        insert("led-red", 100, 0, -30, R"(,"into":")" + parts[1]->id + "\"");
    }
};

std::string points(const Cables &work, const std::vector<std::pair<double, double>> &from_first) {
    // The points are given from the pin D1.1, and the view says where that is.
    const auto pins = list_of(work.read("wiring_list"), "pins");
    const Value *at = nullptr;
    for (const auto &pin : pins)
        if (text_of(pin, "pin") == "D1.1")
            at = pin.member("at");
    const auto &origin = *at->as<Array>();
    std::string all;
    for (const auto &[x, up] : from_first)
        all += (all.empty() ? "[" : ",[") + std::to_string(*origin[0].as<double>() + x) + "," + std::to_string(*origin[1].as<double>()) + "," +
               std::to_string(*origin[2].as<double>() + up) + "]";
    return R"("points":[)" + all + "]";
}

} // namespace

// R-ELEC-037 TC-1, the bend at rest
TEST(circuit_cables, a_bend_that_is_too_tight_is_found_with_both_radii) {
    Cables work;
    work.insert("led-red");
    work.insert("led-red", 16);
    work.cable(R"(,"bend":12)");
    auto found = work.findings();
    ASSERT_EQ(work.states(), "tight");
    EXPECT_EQ(text_of(found[0], "level"), "error");
    EXPECT_EQ(text_of(found[0], "name"), "Display cable");
    EXPECT_NEAR(number_of(found[0], "radius"), 8, 1e-6);
    EXPECT_EQ(number_of(found[0], "bend"), 12);
    EXPECT_EQ(found[0].member("joint"), nullptr) << "it is so at rest";
}

TEST(circuit_cables, a_point_that_is_moved_opens_the_bend) {
    Cables work;
    work.insert("led-red");
    work.insert("led-red", 30);
    work.cable(R"(,"bend":12)");
    work.change(points(work, {{0, 25}, {30, 25}}));
    ASSERT_EQ(work.states(), "tight");
    EXPECT_NEAR(number_of(work.findings()[0], "radius"), 8, 1e-3);
    work.change(points(work, {{0, 32}, {30, 32}}));
    EXPECT_EQ(work.states(), "fine");
    EXPECT_NEAR(number_of(list_of(work.read("wiring_list"), "cables").at(0), "radius"), 15, 1e-3);
}

// R-ELEC-037 C2
TEST(circuit_cables, the_curve_leaves_each_connector_straight_and_has_no_corner) {
    using core::electronics::cable_curve;
    const auto curve = cable_curve({.at = {0, 0, 0}, .out = {0, 0, 1}}, {{40, 10, 60}}, {.at = {100, 0, 0}, .out = {0, 0, 1}}, 12);
    double length = 0, sharpest = 0;
    for (std::size_t i = 0; i + 1 < curve.points.size(); ++i) {
        const auto &a = curve.points[i], &b = curve.points[i + 1];
        const double step = std::hypot(b.x - a.x, b.y - a.y, b.z - a.z);
        length += step;
        if (i > 0 && step > 1e-6) {
            const auto &o = curve.points[i - 1];
            const double before = std::hypot(a.x - o.x, a.y - o.y, a.z - o.z);
            if (before > 1e-6)
                sharpest = std::max(sharpest, std::acos(std::clamp(((b.x - a.x) * (a.x - o.x) + (b.y - a.y) * (a.y - o.y) + (b.z - a.z) * (a.z - o.z)) / step / before, -1.0, 1.0)));
        }
    }
    EXPECT_NEAR(curve.points[1].x, 0, 1e-6);
    EXPECT_NEAR(curve.points[1].y, 0, 1e-6);
    EXPECT_GE(curve.points[1].z, core::electronics::STRAIGHT_LEAD - 1e-6);
    EXPECT_GE(curve.points[curve.points.size() - 2].z, core::electronics::STRAIGHT_LEAD - 1e-6);
    EXPECT_LT(sharpest, 0.14) << "a round is drawn in steps of 7.5 degrees";
    EXPECT_NEAR(curve.length, length, 0.5);
}

TEST(circuit_cables, a_cable_that_turns_back_on_itself_has_no_radius) {
    const auto curve = core::electronics::cable_curve({.at = {0, 0, 0}, .out = {0, 0, 1}}, {{0, 0, -40}}, {.at = {50, 0, 0}, .out = {0, 0, 1}}, 5);
    EXPECT_NEAR(curve.radius, 0, 1e-9);
}

// R-ELEC-037 TC-1, the wall
TEST(circuit_cables, a_cable_through_a_wall_names_the_wall) {
    Cables work;
    const auto wall = work.box("Wall", 10, 200, 200);
    work.insert("led-red", -60, 50, 100);
    work.insert("led-red", 60, 50, 100);
    work.cable(R"(,"bend":12)");
    const auto found = work.findings();
    ASSERT_EQ(work.states(), "through") << json::write(Value{found});
    EXPECT_EQ(text_of(found[0], "level"), "error");
    const auto body = text_of(found[0], "other");
    EXPECT_FALSE(body.empty());
    EXPECT_EQ(work.model().parts.at(0)->id, wall);
    EXPECT_NE(json::write(Value{found}).find(work.model().parts.at(0)->features.back()->id), std::string::npos) << json::write(Value{found});
    work.change(points(work, {{0, 200}, {120, 200}}));
    EXPECT_EQ(work.states(), "fine") << "over the wall";
}

// R-ELEC-037 TC-1, the end of the travel
TEST(circuit_cables, a_bend_at_the_end_of_the_travel_names_the_position) {
    Cables work;
    work.slide(R"("lowest":-82,"highest":100)");
    work.cable(R"(,"bend":12,"way":"free")");
    const auto found = work.findings();
    ASSERT_GE(found.size(), 1u);
    ASSERT_EQ(text_of(found[0], "state"), "tight") << json::write(Value{found});
    EXPECT_NEAR(number_of(found[0], "radius"), 9, 1e-3);
    EXPECT_EQ(number_of(found[0], "position"), -82);
    EXPECT_FALSE(text_of(found[0], "joint").empty());
    EXPECT_FALSE(*found[0].member("turns")->as<bool>());
}

// R-ELEC-037 C4
TEST(circuit_cables, a_joint_that_moves_one_end_asks_how_the_cable_travels) {
    Cables work;
    work.slide();
    EXPECT_TRUE(list_of(work.read("wiring_list"), "questions").empty());
    work.wire("D1.1", "D2.1");
    auto questions = list_of(work.read("wiring_list"), "questions");
    ASSERT_EQ(questions.size(), 1u);
    EXPECT_EQ(text_of(questions[0], "cable"), "");
    EXPECT_EQ(text_of(questions[0], "moves"), "LED, red, 5 mm 2") << json::write(questions[0]);
    EXPECT_EQ(work.states(), "asks");
    work.cable();
    questions = list_of(work.read("wiring_list"), "questions");
    ASSERT_EQ(questions.size(), 1u);
    EXPECT_EQ(text_of(questions[0], "cable"), "cable-1");
    EXPECT_NE(work.states().find("asks"), std::string::npos);
    work.change(R"("way":"free")");
    EXPECT_TRUE(list_of(work.read("wiring_list"), "questions").empty());
    EXPECT_NE(work.states().find("no_bend"), std::string::npos) << "a cable that nobody knows the bend of is said: " << work.states();
}

// R-ELEC-037 TC-2
TEST(circuit_cables, the_size_of_a_chain) {
    using core::electronics::chain_for;
    using core::electronics::chain_radius;
    const auto size = [](double travel, double bend) {
        const auto chain = chain_for(travel, chain_radius(bend).value());
        return std::to_string(int(chain.radius)) + " " + std::to_string(chain.links) + " " + std::to_string(int(chain.length));
    };
    EXPECT_EQ(size(500, 15), "18 33 330");
    EXPECT_EQ(size(500, 20), "28 36 360");
    EXPECT_EQ(size(700, 15), "18 43 430");
    EXPECT_EQ(size(500, 18), "18 33 330") << "a cable that bends just as far as the chain fits it";
    EXPECT_FALSE(chain_radius(45));
}

TEST(circuit_cables, a_chain_gives_its_length_to_the_wires_in_it) {
    Cables work;
    work.slide();
    work.wire("D1.1", "D2.1");
    const double loose = number_of(work.rows().at(0), "length");
    work.cable(R"(,"bend":15,"way":"chain")");
    const auto chain = work.chain();
    EXPECT_EQ(number_of(chain, "radius"), 18);
    EXPECT_EQ(number_of(chain, "links"), 33);
    EXPECT_EQ(number_of(chain, "length"), 330);
    EXPECT_EQ(text_of(chain, "problem"), "");
    const auto row = work.rows().at(0);
    EXPECT_EQ(text_of(row, "how"), "chain");
    EXPECT_NEAR(number_of(row, "length"), 330 + 350 + 2 * core::electronics::WIRE_END, 1e-6) << "the way at the middle of the travel; loose it was " << loose;
    EXPECT_EQ(work.states(), "chain");
    const auto found = work.findings().at(0);
    EXPECT_EQ(text_of(found, "level"), "ok");
    for (const auto &[field, value] : std::vector<std::pair<const char *, double>>{{"travel", 500}, {"radius", 18}, {"length", 330}, {"links", 33}})
        EXPECT_EQ(number_of(found, field), value) << field;

    // It is bought: the chain, and the cable with a tenth to spare.
    const auto list = core::library_commands::parts_list(work.model());
    EXPECT_EQ(schema::check(list, *schema::definition("view:parts_list")).value_or(""), "") << json::write(list);
    EXPECT_EQ(number_of(list_of(list, "chains").at(0), "links"), 33);
    EXPECT_EQ(number_of(list_of(list, "cables").at(0), "length"), 800);
    const auto file = core::library_commands::parts_list_csv(work.model());
    EXPECT_NE(file.find("33 links"), std::string::npos) << file;
    EXPECT_NE(core::electronics::wiring_csv(work.model()).find("in Display cable, through a cable chain"), std::string::npos);

    // A stiffer second cable widens the one chain of the slide.
    work.act("add_cable", work.ends("D1.2", "D2.2", R"(,"thickness":4,"bend":20,"way":"chain")"));
    EXPECT_EQ(list_of(work.read("wiring_list"), "chains").size(), 1u);
    EXPECT_EQ(number_of(work.chain(), "radius"), 28);
}

TEST(circuit_cables, a_longer_travel_makes_a_longer_chain) {
    Cables work;
    work.slide();
    work.cable(R"(,"bend":15,"way":"chain")");
    ASSERT_EQ(number_of(work.chain(), "links"), 33);
    work.act("edit_mate", R"({"mate":")" + work.model().mates.at(0)->id + R"(","limits":{"travel":{"lowest":-100,"highest":600}}})");
    EXPECT_EQ(number_of(work.chain(), "links"), 43);
}

TEST(circuit_cables, a_chain_that_no_radius_suffices_for_is_refused_by_name) {
    Cables work;
    work.slide();
    const auto refused = work.refused("add_cable", work.ends("D1.1", "D2.1", R"(,"name":"Motor cable","thickness":9,"bend":45,"way":"chain")"));
    EXPECT_NE(refused.find("Motor cable"), std::string::npos) << refused;
    EXPECT_NE(refused.find("45"), std::string::npos) << refused;
    EXPECT_FALSE(work.refused("add_cable", work.ends("D1.1", "D2.1", R"(,"thickness":3,"way":"chain")")).empty()) << "nothing to choose a chain by";
    work.cable(R"(,"bend":15,"way":"chain")");
    EXPECT_FALSE(work.refused("edit_cable", R"({"cable":"cable-1","bend":45})").empty());
    EXPECT_FALSE(work.refused("edit_cable", R"({"cable":"cable-1","bend":null})").empty());
}

/** What cannot be worked out is said. */
TEST(circuit_cables, a_slide_without_a_limit_has_no_chain) {
    Cables work;
    work.slide("");
    work.cable(R"(,"bend":15,"way":"chain")");
    EXPECT_NE(text_of(work.chain(), "problem").find("without limits"), std::string::npos);
    EXPECT_NE(work.states().find("no_chain"), std::string::npos);
    EXPECT_NE(work.states().find("open_ended"), std::string::npos) << work.states();
}

TEST(circuit_cables, a_cable_stays_with_the_project_until_a_part_goes) {
    Cables work;
    work.insert("led-red");
    work.insert("led-red", 60);
    work.cable(R"(,"bend":12)");
    EXPECT_FALSE(work.refused("add_cable", work.ends("D1.1", "D9.1", R"(,"thickness":3)")).empty());
    EXPECT_FALSE(work.refused("add_cable", work.ends("D1.1", "D1.2", R"(,"thickness":0)")).empty());
    ASSERT_EQ(work.netlist().cables.size(), 1u);
    work.change(R"("name":"Lamp cable","bend":null)");
    EXPECT_EQ(work.netlist().cables[0].name, "Lamp cable");
    EXPECT_EQ(work.netlist().cables[0].thickness, 3);
    EXPECT_FALSE(work.netlist().cables[0].bend);
    work.act("delete_cable", R"({"cable":"cable-1"})");
    EXPECT_TRUE(work.netlist().cables.empty());
    work.cable();
    const auto body = work.netlist().parts.back().body;
    work.act("delete_feature", R"({"feature":")" + body + "\"}");
    EXPECT_TRUE(work.netlist().cables.empty() || work.states().find("unplaced") != std::string::npos);
}
