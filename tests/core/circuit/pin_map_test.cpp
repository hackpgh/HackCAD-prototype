// The pin map (R-ELEC-032): what each pin can do, which pins a part may go to, why others are refused, and the ADC for an analog part
// when the controller has no analog input left.
#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "circuit_work.h"

namespace {

using circuit_work::Array;
using circuit_work::Circuit;
using circuit_work::list_of;
using circuit_work::number_of;
using circuit_work::text_of;

/** The offered pins, with a space round each. */
std::string offered(const Circuit &circuit, const std::string &pin) {
    std::string all = " ";
    for (const auto &one : list_of(circuit.read("pin_map", R"({"controller":"U1","pin":")" + pin + "\"}"), "fitting"))
        all += text_of(one, "pin") + " ";
    return all;
}

json::Value row(const Circuit &circuit, const std::string &pin) {
    for (const auto &one : list_of(circuit.read("pin_map", R"({"controller":"U1"})"), "rows"))
        if (text_of(one, "pin") == pin)
            return one;
    throw std::runtime_error("no row " + pin);
}

std::string can(const Circuit &circuit, const std::string &pin) {
    std::string all;
    for (const auto &one : list_of(row(circuit, pin), "can"))
        all += (all.empty() ? "" : " ") + *one.as<std::string>();
    return all;
}

} // namespace

TEST(circuit_pin_map, says_what_the_maker_says) {
    Circuit circuit;
    EXPECT_EQ(text_of(circuit.read("pin_map"), "controller"), "");
    circuit.insert("led-red");
    EXPECT_EQ(text_of(circuit.read("pin_map"), "controller"), "") << "an LED is no controller";
    circuit.insert("arduino-nano", 100);
    EXPECT_EQ(text_of(circuit.read("pin_map"), "controller"), "U1");
    EXPECT_EQ(can(circuit, "U1.D2"), "in out interrupt");
    EXPECT_EQ(can(circuit, "U1.D9"), "in out pwm");
    EXPECT_EQ(can(circuit, "U1.A4"), "in out analog sda");
    EXPECT_EQ(can(circuit, "U1.A6"), "analog");
    circuit.wire("U1.D9", "D1.1");
    EXPECT_NE(text_of(row(circuit, "U1.D9"), "wired").find("D1"), std::string::npos);
    EXPECT_EQ(text_of(row(circuit, "U1.D8"), "wired"), "");
}

// R-ELEC-032 TC-2
TEST(circuit_pin_map, pins_of_one_name_and_several_parts_on_one_pin) {
    Circuit circuit;
    circuit.insert("raspberry-pi-zero-2-w");
    circuit.insert("tactile-button", 60);
    circuit.insert("tactile-button", 80);
    circuit.insert("gear-motor-n20", 100);
    circuit.wire("U1.6", "S1.2");
    circuit.wire("U1.6", "S2.2");
    const auto ground = row(circuit, "U1.6");
    EXPECT_EQ(text_of(ground, "label"), "GND, pin 6");
    EXPECT_TRUE(text_of(ground, "wired").starts_with("S1 pin 2 (") && text_of(ground, "wired").ends_with(") and 1 more")) << text_of(ground, "wired");
    EXPECT_EQ(text_of(row(circuit, "U1.3"), "label"), "GPIO 2");
    circuit.wire("U1.9", "M1.2");
    const auto rows = list_of(circuit.read("wiring_list"), "rows");
    EXPECT_TRUE(std::ranges::any_of(rows, [](const auto &one) { return text_of(one, "from_label") == "M1 terminal, pin 2" || text_of(one, "to_label") == "M1 terminal, pin 2"; }));
}

TEST(circuit_pin_map, a_pin_that_does_not_fit_or_is_in_use_is_refused) {
    Circuit circuit;
    circuit.insert("esp32-devkitc-v4");
    circuit.insert("led-red", 100);
    circuit.insert("led-red", 150);
    const auto why = circuit.refused("assign_pin", Circuit::assigning("D1.1", "U1.GPIO34"));
    EXPECT_NE(why.find("input only"), std::string::npos) << why;
    EXPECT_NE(why.find("Free pins that fit: GPIO "), std::string::npos) << why;
    const auto fits = offered(circuit, "D1.1");
    for (const auto *pin : {"34", "35", "36", "39", "6", "11"})
        EXPECT_EQ(fits.find(std::string(" U1.GPIO") + pin + " "), std::string::npos) << fits;
    EXPECT_NE(fits.find(" U1.GPIO4 "), std::string::npos) << fits;
    // A wire that is drawn by hand is refused in the same way.
    EXPECT_NE(circuit.refused("connect_wire", Circuit::ends("U1.GPIO34", "D1.1")).find("input only"), std::string::npos);
    EXPECT_NE(circuit.refused("connect_wire", Circuit::ends("U1.GPIO6", "D1.1")).find("GPIO 6"), std::string::npos);

    circuit.assign("D1.1", "U1.GPIO4");
    const auto used = circuit.refused("assign_pin", Circuit::assigning("D2.1", "U1.GPIO4"));
    EXPECT_NE(used.find("D1"), std::string::npos) << used;
    EXPECT_EQ(circuit.with("U1.GPIO4"), "D1.1");
    EXPECT_EQ(offered(circuit, "D2.1").find(" U1.GPIO4 "), std::string::npos);
}

TEST(circuit_pin_map, another_pin_and_no_pin) {
    Circuit circuit;
    circuit.insert("esp32-devkitc-v4");
    circuit.insert("led-red", 100);
    circuit.assign("D1.1", "U1.GPIO4");
    circuit.assign("D1.1", "U1.GPIO13");
    EXPECT_EQ(circuit.with("U1.GPIO4"), "");
    EXPECT_EQ(circuit.with("U1.GPIO13"), "D1.1");
    circuit.act("assign_pin", R"({"pin":"D1.1","to":null})");
    EXPECT_EQ(circuit.with("U1.GPIO13"), "");
    // The controller alone: a pin without a note is taken first.
    circuit.assign("D1.1", "U1");
    std::string taken;
    for (const auto &one : list_of(circuit.read("pin_map"), "rows"))
        if (!text_of(one, "wired").empty())
            taken = text_of(one, "note") + text_of(one, "reserved");
    EXPECT_EQ(taken, "");
}

// R-ELEC-032 C6
TEST(circuit_pin_map, an_adc_is_added_when_no_analog_pin_is_free) {
    Circuit circuit;
    circuit.insert("raspberry-pi-zero-2-w");
    circuit.insert("potentiometer", 100);
    const auto map = circuit.read("pin_map", R"({"controller":"U1","pin":"RV1.2"})");
    EXPECT_TRUE(map.member("fitting")->as<Array>()->empty());
    EXPECT_TRUE(*map.member("adc")->as<bool>());

    const auto said = circuit.notices("assign_pin", Circuit::assigning("RV1.2", "U1"));
    ASSERT_FALSE(said.empty());
    EXPECT_NE(said.front().find("ADC was added"), std::string::npos) << said.front();

    const auto steps = circuit.model().parts.size();
    circuit.assign("RV1.2", "U1");
    EXPECT_EQ(circuit.model().parts.size(), steps + 1) << "the ADC is in the tree";
    EXPECT_EQ(circuit.with("RV1.2"), "U2.AIN0");
    EXPECT_NE(circuit.with("U2.SDA").find("U1.3"), std::string::npos) << circuit.with("U2.SDA");
    EXPECT_NE(circuit.with("U2.SCL").find("U1.5"), std::string::npos) << circuit.with("U2.SCL");
    EXPECT_NE(circuit.with("U2.VIN").find("U1.1"), std::string::npos) << circuit.with("U2.VIN");
    EXPECT_NE(circuit.with("U2.GND1").find("U1."), std::string::npos) << circuit.with("U2.GND1");
    // One step takes all of it back.
    ASSERT_TRUE(circuit.undo());
    EXPECT_EQ(circuit.model().parts.size(), steps);
}

TEST(circuit_pin_map, a_second_analog_part_uses_the_same_adc) {
    Circuit circuit;
    circuit.insert("raspberry-pi-zero-2-w");
    circuit.insert("potentiometer", 100);
    circuit.insert("potentiometer", 150);
    circuit.assign("RV1.2", "U1");
    circuit.assign("RV2.2", "U1");
    EXPECT_EQ(circuit.with("RV2.2"), "U2.AIN1");
    // A controller with analog inputs gets none.
    Circuit nano;
    nano.insert("arduino-nano");
    nano.insert("potentiometer", 100);
    nano.assign("RV1.2", "U1");
    EXPECT_EQ(nano.with("RV1.2").rfind("U1.A", 0), 0u) << nano.with("RV1.2");
}
