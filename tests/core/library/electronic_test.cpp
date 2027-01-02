// The electronic parts of the library: pins, footprint and body (R-ELEC-008 C4, R-ELEC-011 C3).
#include "library_work.h"

#include "core/library/electronic.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <set>
#include <string>
#include <variant>
#include <vector>

using namespace library_work;

namespace {

/** The refusal of the button's file with its `electronic` changed. */
std::string refused(const std::function<void(json::Object &)> &change) {
    return refusal_of(changed(builtin("tactile-button"), [&](json::Value &file) { change(std::get<json::Object>(at(file, "electronic").content)); }));
}

json::Value parsed(const char *text) { return json::parse(text).value(); }

} // namespace

// R-ELEC-008 TC-2 (C4, C11): every part on the shelves Boards, Components, Controls and Power, and every motor, has pads or places for its
// wires and a dated source, and no two of its pins share a number. A bare display has neither: its flat cable is not drawn.
TEST(library_electronic, every_electronic_part_has_a_footprint) {
    std::set<std::string> shelves;
    for (const auto &part : library::builtin_library().parts) {
        const bool shelf = part.shelf == "boards" || part.shelf == "controls" || part.shelf == "power" || part.shelf == "components";
        EXPECT_EQ(part.electronic.has_value(), shelf || part.id.find("motor") != std::string::npos) << part.id;
        if (!part.electronic)
            continue;
        SCOPED_TRACE(part.id);
        shelves.insert(part.shelf);
        EXPECT_TRUE(part.electronic->picture || part.electronic->pads.empty() != part.electronic->offboard.empty());
        EXPECT_NE(part.source.find("checked"), std::string::npos) << part.source;
        std::set<std::string> numbers;
        for (const auto &pin : part.electronic->pins)
            EXPECT_TRUE(numbers.insert(pin.number).second) << pin.number;
        if (part.electronic->offboard.empty())
            EXPECT_GE(part.electronic->outline.size(), 4U);
    }
    EXPECT_EQ(shelves, (std::set<std::string>{"boards", "components", "controls", "motion", "power"}));
}

// R-ELEC-035 C1: what the rule about the emergency stop reads is said in the library, for every part that gives, switches or uses motor power.
TEST(library_electronic, the_parts_say_what_they_do_with_motor_power) {
    const auto powers = [](const char *id) {
        std::multiset<std::string> all;
        const auto part = builtin(id);
        for (const auto &fact : part.electronic->facts)
            if (!fact.power.empty())
                all.insert(fact.power);
        return all;
    };
    using Words = std::multiset<std::string>;
    EXPECT_EQ(powers("estop-button"), (Words{"contact", "contact"}));
    EXPECT_EQ(powers("relay-module"), (Words{"closed", "coil", "coil", "common", "open"}));
    EXPECT_EQ(powers("motor-supply-dc"), Words{"source"});
    for (const auto &part : library::builtin_library().parts) {
        const bool breaks = part.electronic && part.electronic->has_rule(library::BREAKS_MOTOR_POWER);
        EXPECT_EQ(breaks, part.id == "estop-button") << part.id;
        if (part.id.ends_with("-driver"))
            EXPECT_EQ(powers(part.id.c_str()).count("switched"), 4U) << part.id;
    }
}

// R-ELEC-011 C3: the body stands on the board, as high as the footprint says.
TEST(library_electronic, bodies_stand_on_the_board) {
    for (const auto &part : library::builtin_library().parts) {
        if (!part.electronic || !part.electronic->offboard.empty())
            continue;
        SCOPED_TRACE(part.id);
        const auto body = measures(solid(part, ""));
        EXPECT_NEAR(body.low.z, 0, 0.001);
        if (part.electronic->height)
            EXPECT_NEAR(body.high.z, *part.electronic->height, 0.001);
        double right = -1000, top = -1000;
        for (const auto &corner : part.electronic->outline) {
            right = std::max(right, corner.x);
            top = std::max(top, corner.y);
        }
        for (const auto &line : part.electronic->marks)
            for (const auto &point : line)
                right = std::max(right, point.x);
        EXPECT_NEAR(body.high.x, right, 0.3);
        EXPECT_NEAR(body.high.y, top, 0.05);
    }
}

// The rows of the Arduino Nano are 15.24 mm apart with 15 holes each (its data sheet, page 11).
TEST(library_electronic, the_nano_has_two_rows_of_fifteen) {
    const auto &nano = *builtin("arduino-nano").electronic;
    ASSERT_EQ(nano.pads.size(), 30U);
    const auto pad = [&](const std::string &pin) { return *std::ranges::find(nano.pads, pin, &library::Pad::pin); };
    EXPECT_DOUBLE_EQ(pad("D12").at.x - pad("D13").at.x, 15.24);
    EXPECT_NEAR(pad("D13").at.y - pad("VIN").at.y, 35.56, 1e-9);
    EXPECT_DOUBLE_EQ(pad("D9").hole_width, 1.0);
}

// The wire of a part that is not mounted on a board begins on its body, for each of its pins (R-ELEC-031 C3).
TEST(library_electronic, wires_begin_on_the_body) {
    std::set<std::string> wired;
    for (const auto &part : library::builtin_library().parts) {
        if (!part.electronic || part.electronic->offboard.empty())
            continue;
        SCOPED_TRACE(part.id);
        wired.insert(part.id);
        EXPECT_EQ(part.electronic->offboard.size(), part.electronic->pins.size());
        const auto body = measures(solid(part, ""));
        for (const auto &[pin, at] : part.electronic->offboard)
            for (const auto axis : {&kernel::Vec3::x, &kernel::Vec3::y, &kernel::Vec3::z}) {
                EXPECT_GE(at.*axis, body.low.*axis - 0.001) << pin;
                EXPECT_LE(at.*axis, body.high.*axis + 0.001) << pin;
            }
    }
    EXPECT_EQ(wired, (std::set<std::string>{"buck-converter-5v", "dm542t-driver", "estop-button", "fluidnc-4-axes", "gear-motor-n20", "l298n-driver", "lipo-battery", "mill-motor", "motor-supply-dc", "relay-module",
                                            "stepper-motor-nema-14", "stepper-motor-nema-17", "stepper-motor-nema-23", "ws2812b-stick-8", "ws2812b-strip"}));
}

// R-ELEC-032 C1: what the pins of every controller can do, as its maker states it.
TEST(library_electronic, controllers_say_what_their_pins_can_do) {
    std::set<std::string> controllers;
    for (const auto &part : library::builtin_library().parts)
        if (part.electronic && part.electronic->is_controller()) {
            SCOPED_TRACE(part.id);
            controllers.insert(part.id);
            EXPECT_TRUE(part.electronic->ratings.logic_voltage.has_value());
            std::set<std::string> codes;
            for (const auto &fact : part.electronic->facts) {
                EXPECT_TRUE(fact.can.empty() || codes.insert(fact.code).second) << fact.code;
                EXPECT_TRUE(fact.can.empty() || fact.reserved.empty()) << fact.code;
                EXPECT_TRUE(fact.needs.empty());
            }
            for (const auto *ability : {"in", "out", "pwm", "sda", "scl"})
                EXPECT_TRUE(std::ranges::any_of(part.electronic->facts, [&](const auto &one) { return one.can_do(ability); })) << ability;
        }
    EXPECT_EQ(controllers, (std::set<std::string>{"arduino-nano", "esp32-c3-devkitm-1", "esp32-c3-supermini", "esp32-devkitc-v4", "raspberry-pi-pico", "raspberry-pi-zero-2-w"}));
    const auto &esp32 = *builtin("esp32-devkitc-v4").electronic;
    std::set<std::string> read_only;
    for (std::size_t i = 0; i < esp32.pins.size(); ++i)
        if (esp32.facts[i].input_only())
            read_only.insert(esp32.facts[i].code);
    EXPECT_EQ(read_only, (std::set<std::string>{"34", "35", "36", "39"}));
    EXPECT_FALSE(esp32.facts_of("GPIO6")->reserved.empty());
    EXPECT_TRUE(builtin("raspberry-pi-zero-2-w").electronic->facts_of("3")->can_do("sda"));
    EXPECT_FALSE(std::ranges::any_of(builtin("raspberry-pi-zero-2-w").electronic->facts, [](const auto &one) { return one.can_do("analog"); }));
    EXPECT_FALSE(builtin("arduino-nano").electronic->facts_of("A6")->can_do("in"));
}

TEST(library_electronic, faults_are_refused_with_their_reasons) {
    EXPECT_NE(refused([](json::Object &part) { part["prefix"] = {std::string("9")}; }).find("prefix"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["colour"] = {1.0}; }).find("colour"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["symbol"] = {std::string("flux")}; }).find("symbol"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pins"] = parsed(R"([{"number":"1"},{"number":"1"}])"); }).find("Two pins"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pins"] = parsed(R"([{"number":"1"},{"number":"2"},{"number":"3"}])"); }).find("no pad"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pads"] = parsed(R"([{"pin":"7","at":[0,0],"size":[2,2],"shape":"round"}])"); }).find("\"7\""), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pads"] = parsed(R"([{"pin":"1","at":[0,0],"size":[2,2],"shape":"round","hole":[2,2]}])"); }).find("smaller"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["outline"] = parsed("[[0,0],[1,1]]"); }).find("outline"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["height"] = {-1.0}; }).find("height"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["leads"] = parsed(R"({"shortest":9,"longest":5})"); }).find("two pads"), std::string::npos);
    const auto three = changed(builtin("potentiometer"), [](json::Value &file) {
        std::get<json::Object>(at(file, "electronic").content)["leads"] = parsed(R"({"shortest":5,"longest":9})");
    });
    EXPECT_NE(refusal_of(three).find("two pads"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["edge"] = {true}; }).find("port"), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pins"] = parsed(R"([{"number":"1","can":["fly"],"called":"1"},{"number":"2"}])"); }).find("\"can\""), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pins"] = parsed(R"([{"number":"1","can":["in"]},{"number":"2"}])"); }).find("\"called\""), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pins"] = parsed(R"([{"number":"1","needs":"tea"},{"number":"2"}])"); }).find("\"needs\""), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["pins"] = parsed(R"([{"number":"1","signal":"a b"},{"number":"2"}])"); }).find("\"signal\""), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["word"] = {std::string("2x")}; }).find("\"word\""), std::string::npos);
    EXPECT_NE(refused([](json::Object &part) { part["offboard"] = parsed(R"([{"pin":"1","at":[0,0,0]}])"); }).find("not both"), std::string::npos);
}

// How far the bent leads of the parts with two leads reach on a grid of holes (R-ELEC-004 C4), and no others.
TEST(library_electronic, bent_leads_say_how_far_they_reach) {
    std::set<std::string> bent;
    for (const auto &part : library::builtin_library().parts)
        if (part.electronic && part.electronic->leads) {
            bent.insert(part.id);
            EXPECT_LT(part.electronic->leads->shortest, part.electronic->leads->longest) << part.id;
        }
    EXPECT_EQ(bent, (std::set<std::string>{"led-red", "photoresistor", "resistor"}));
    EXPECT_DOUBLE_EQ(builtin("resistor").electronic->leads->shortest, 5.08);
    EXPECT_DOUBLE_EQ(builtin("resistor").electronic->leads->longest, 30.48);
}
