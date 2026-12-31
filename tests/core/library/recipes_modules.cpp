// The electronic parts that are finished boards or are wired to one: controllers, motor drivers, a relay, a converter for analog
// signals and a light strip (R-ELEC-031, R-ELEC-032). What their pins are and can do comes from the makers named in each part.
#include "recipes_electronic_parts.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace recipes {
namespace {

/** One hole of a module: the number of its pin, its name, its role and what its maker states of it. */
struct Hole {
    std::string number, name, role;
    Object facts = {};
};

/** The pins and pads of a module with straight rows of holes. */
struct Rows {
    Array pins, pads;

    /** A row from a place on, `step` from hole to hole. */
    void add(const std::vector<Hole> &row, Place from, Place step, double hole, double copper) {
        for (std::size_t i = 0; i < row.size(); ++i) {
            const auto &[number, name, role, facts] = row[i];
            pins.push_back(pin(number, name.empty() ? number : name, role, facts));
            pads.push_back(ring(number, {from[0] + step[0] * static_cast<double>(i), from[1] + step[1] * static_cast<double>(i)}, hole, copper));
        }
    }
};

/** A pin of an ESP32 of any kind: every output goes to every pin through its switch matrix, I²C and light pulses too. */
Hole gpio(int number, const std::string &note = {}, bool analog = false) {
    const auto code = std::to_string(number);
    return {"GPIO" + code, {}, "io", can(std::string("in out ") + (analog ? "analog " : "") + "pwm interrupt sda scl", code, note)};
}

Hole ground(const std::string &number) { return {number, "GND", "ground"}; }
Hole supply(const std::string &number, const std::string &name) { return {number, name, "supply"}; }

const std::string AT_START = "it is read when the board starts";
const std::string USB_USES_IT = "the USB connection uses it for programs and messages";

/** The ESP32-DevKitC V4 with its two rows of 19 pins, seen with the antenna up. */
File esp32() {
    const std::string radio = "no analog input while Wi-Fi is on";
    const auto read_only = [](int number, const std::string &note) {
        const auto code = std::to_string(number);
        return Hole{"GPIO" + code, {}, "io", can(note.empty() ? "in analog interrupt" : "in analog", code, note)};
    };
    const auto flash = [](int number) { return Hole{"GPIO" + std::to_string(number), {}, {}, reserved("the memory of the board uses it")}; };
    const auto late = [&](int number, const std::string &note = {}) { return gpio(number, note.empty() ? radio : note + "; " + radio, true); };
    Rows rows;
    rows.add({supply("3V3", "3V3"), {"EN", "EN", ""}, read_only(36, "marked VP; its interrupt is not for use together with Wi-Fi or analog inputs"),
              read_only(39, "marked VN; its interrupt is not for use together with Wi-Fi or analog inputs"), read_only(34, ""), read_only(35, ""), gpio(32, "", true),
              gpio(33, "", true), late(25), late(26), late(27), late(14), late(12, AT_START + ": high makes its memory fail"), ground("GND1"), late(13), flash(9), flash(10),
              flash(11), supply("5V", "5V")},
             {-12.7, 22.86}, {0, -2.54}, 1.0, 1.7);
    rows.add({ground("GND2"), gpio(23), gpio(22), gpio(1, "marked TX; " + USB_USES_IT), gpio(3, "marked RX; " + USB_USES_IT), gpio(21), ground("GND3"), gpio(19), gpio(18),
              gpio(5, AT_START), gpio(17, "not free on boards with a WROVER module"), gpio(16, "not free on boards with a WROVER module"), late(4),
              late(0, AT_START + ", the button Boot is on it"), late(2, AT_START), late(15, AT_START), flash(8), flash(7), flash(6)},
             {12.7, 22.86}, {0, -2.54}, 1.0, 1.7);
    Drawing drawing("esp32");
    drawing.block_at(0, 0, 27.94, 48.26, 1.6, {.offset = "2.5 mm"});
    for (const double side : {-1.0, 1.0})
        drawing.block_at(side * 12.7, 0, 2.54, 48.26, 2.5, join());
    drawing.block_at(0, 18.17, 18, 24, 3, join(4.1));
    return file(facts("esp32-devkitc-v4", "ESP32 DevKitC V4", "boards",
                      "Espressif ESP32-DevKitC V4 user guide and its drawing of the board: size, rows and names of the pins; what they can do: ESP32 data sheet v5.3 and the "
                      "pages on GPIO and ADC of ESP-IDF. Other boards called ESP32 have other pins. The makers' papers state no height: type it; thickness, hole of 1.0 mm and the part "
                      "of the module on the board are HackCAD's own" + OUR_COPPER,
                      {"esp32", "devkit", "devkitc", "wroom", "wifi", "microcontroller", "module"},
                      {{"prefix", text("U")}, {"pins", Value{std::move(rows.pins)}}, {"ratings", Value{Object{{"logic_voltage", Value{3.3}}}}}, {"pads", Value{std::move(rows.pads)}},
                       {"outline", line({{-13.97, -24.13}, {13.97, -24.13}, {13.97, 24.13}, {9, 24.13}, {9, 30.17}, {-9, 30.17}, {-9, 24.13}, {-13.97, 24.13}})},
                       {"marks", Value{Array{line({{-9, 24.13}, {9, 24.13}})}}}},
                      CHECKED_PINS),
                drawing);
}

/** The ESP32-C3-DevKitM-1 with its two rows of 15 pins, seen with the antenna up. */
File esp32_c3() {
    Rows rows;
    rows.add({ground("GND1"), supply("3V3_1", "3V3"), supply("3V3_2", "3V3"), gpio(2, AT_START, true), gpio(3, "", true), ground("GND2"), {"RST", "RST", ""}, ground("GND3"), gpio(0, "", true),
              gpio(1, "", true), gpio(10), ground("GND4"), supply("5V_1", "5V"), supply("5V_2", "5V"), ground("GND5")},
             {-11.43, 17.395}, {0, -2.54}, 1.0, 1.7);
    rows.add({ground("GND6"), gpio(21, "marked TX; " + USB_USES_IT), gpio(20, "marked RX; " + USB_USES_IT), ground("GND7"), gpio(9, AT_START + ", the button Boot is on it"),
              gpio(8, AT_START + ", the coloured light of the board is on it"), ground("GND8"), gpio(7), gpio(6), gpio(5), gpio(4, "", true), ground("GND9"),
              gpio(18, "the USB port of the chip uses it"), gpio(19, "the USB port of the chip uses it"), ground("GND10")},
             {11.43, 17.395}, {0, -2.54}, 1.0, 1.7);
    Drawing drawing("esp32c3");
    drawing.block_at(0, 0, 25.4, 38.91, 1.6, {.offset = "2.5 mm"});
    for (const double side : {-1.0, 1.0})
        drawing.block_at(side * 11.43, -0.385, 2.54, 38.1, 2.5, join());
    return file(facts("esp32-c3-devkitm-1", "ESP32-C3 DevKitM-1", "boards",
                      "Espressif ESP32-C3-DevKitM-1 user guide and its drawing of the board: size, rows and names of the pins; what they can do: ESP32-C3 data sheet. That GPIO 5 is an "
                      "analog input too is left out: the maker writes that its converter does not work in some revisions of the chip. The makers' papers state no height: type it; thickness and hole of 1.0 mm are HackCAD's own" +
                          OUR_COPPER,
                      {"esp32", "esp32-c3", "devkit", "risc-v", "wifi", "microcontroller", "module"},
                      {{"prefix", text("U")}, {"pins", Value{std::move(rows.pins)}}, {"ratings", Value{Object{{"logic_voltage", Value{3.3}}}}}, {"pads", Value{std::move(rows.pads)}},
                       {"outline", rectangle(25.4, 38.91)}, {"marks", Value{Array{line({{-5, 19.455}, {-5, 14}, {5, 14}, {5, 19.455}})}}}},
                      CHECKED_PINS),
                drawing);
}

/** A small board on two rows of pins along y, `apart` from each other. */
Drawing small_module(const std::string &name, double width, double length, double apart, double row) {
    Drawing drawing(name);
    drawing.block_at(0, 0, width, length, 1.6, {.offset = "2.5 mm"});
    for (const double side : {-1.0, 1.0})
        drawing.block_at(side * apart / 2, 0, 2.54, row, 2.5, join());
    return drawing;
}

/** A stepper driver in the size that printers use. */
File stepper_driver() {
    Rows rows;
    rows.add({{"DIR", {}, {}, needs("out", "DIR")}, {"STEP", {}, {}, needs("out", "STEP")}, {"UART1", {}, {}}, {"UART2", {}, {}}, {"SPREAD", {}, {}}, {"MS2", {}, {}}, {"MS1", {}, {}},
              {"EN", {}, {}, needs("out", "EN", "low switches the motor on")}},
             {-6.35, 8.89}, {0, -2.54}, 1.0, 1.7);
    rows.add({ground("GND1"), supply("VIO", "VIO"), {"OB2", "coil B", ""}, {"OB1", "coil B", ""}, {"OA1", "coil A", ""}, {"OA2", "coil A", ""}, ground("GND2"), supply("VM", "VM")},
             {6.35, 8.89}, {0, -2.54}, 1.0, 1.7);
    return file(facts("tmc2209-driver", "TMC2209 stepper driver", "boards",
                      "Watterott SilentStepStick TMC2209 v2.0, the maker's board file: size, pins and places. VM 5.5 to 28 V for the motor, VIO 3.3 to 5 V for the signals. Boards of other makers "
                      "differ in the pins UART1, UART2, SPREAD, MS1 and MS2: check yours. The holes INDEX and DIAG are not drawn; no height is stated: type it; thickness and hole are HackCAD's own" +
                          OUR_COPPER,
                      {"stepper", "driver", "tmc2209", "silentstepstick", "module"},
                      {{"prefix", text("U")}, {"word", text("STEPPER")}, {"pins", Value{std::move(rows.pins)}}, {"pads", Value{std::move(rows.pads)}}, {"outline", rectangle(15.24, 20.32)},
                       {"marks", Value{Array{line({{-7.62, 7.62}, {-5.08, 10.16}})}}}},
                      CHECKED_PINS),
                small_module("stepper", 15.24, 20.32, 12.7, 20.32));
}

/** A driver for two small motors. */
File motor_driver() {
    Rows rows;
    rows.add({ground("GND1"), {"VMM", {}, {}}, {"BIN1", {}, {}, needs("out", "IN3")}, {"BIN2", {}, {}, needs("out", "IN4")}, {"AIN2", {}, {}, needs("out", "IN2")},
              {"AIN1", {}, {}, needs("out", "IN1")}, {"SLP", "nSLEEP", {}, needs("out", "SLEEP", "high switches the motors on; the board pulls it high itself")},
              {"FLT", "nFAULT", {}, needs("in", "FAULT")}},
             {-5.08, 8.89}, {0, -2.54}, 1.0, 1.7);
    rows.add({ground("GND2"), supply("VIN", "VIN"), {"BOUT1", {}, {}}, {"BOUT2", {}, {}}, {"AOUT2", {}, {}}, {"AOUT1", {}, {}}, {"AISEN", {}, {}}, {"BISEN", {}, {}}},
             {5.08, 8.89}, {0, -2.54}, 1.0, 1.7);
    return file(facts("drv8833-driver", "DRV8833 motor driver", "boards",
                      "Pololu 2130, DRV8833 dual motor driver carrier: size, pins, VIN 2.7 to 10.8 V, 1.2 A for each motor. How far its rows are apart is read off the maker's picture; "
                      "no height is stated: type it; thickness and hole are HackCAD's own" + OUR_COPPER,
                      {"motor", "driver", "drv8833", "h-bridge", "module"},
                      {{"prefix", text("U")}, {"word", text("MOTOR")}, {"pins", Value{std::move(rows.pins)}}, {"pads", Value{std::move(rows.pads)}}, {"outline", rectangle(12.7, 20.32)},
                       {"marks", Value{Array{line({{-6.35, 7.62}, {-3.81, 10.16}})}}}},
                      CHECKED_PINS),
                small_module("driver", 12.7, 20.32, 10.16, 20.32));
}

/** A converter that measures four voltages and says them over I²C. */
File converter() {
    Rows rows;
    rows.add({supply("VIN", "VIN"), ground("GND1"), {"SCL", {}, {}, needs("scl", "SCL")}, {"SDA", {}, {}, needs("sda", "SDA")}, {"ADDR", {}, {}}, {"ALERT", {}, {}, needs("in", "ALERT")}},
             {-6.35, -6.35}, {2.54, 0}, 1.0, 1.778);
    rows.add({{"AVDD", {}, {}}, {"AIN3", {}, {}}, {"AIN2", {}, {}}, {"AIN1", {}, {}}, {"AIN0", {}, {}}, ground("GND2")}, {-6.35, 6.35}, {2.54, 0}, 1.0, 1.778);
    Drawing drawing("adc");
    drawing.block_at(0, 0, 25.4, 17.78, 1.6, {.offset = "2.5 mm"});
    for (const double side : {-1.0, 1.0})
        drawing.block_at(0, side * 6.35, 15.24, 2.54, 2.5, join());
    Array holes;
    for (const double x : {-10.16, 10.16})
        for (const double y : {-6.35, 6.35})
            holes.push_back(bore({x, y}, 2.5));
    return file(facts("ads1115-adc", "ADS1115 ADC module", "boards",
                      "Adafruit 1085, the maker's board file: size, pins, holes and copper; 2 to 5 V, I²C address 0x48, its own resistors pull SDA and SCL up to VIN. Its inputs may not be higher than "
                      "VIN (TI ADS1115 data sheet). No height is stated: type it; the thickness is HackCAD's own",
                      {"adc", "analog", "converter", "ads1115", "i2c", "module"},
                      {{"prefix", text("U")}, {"word", text("ADC")}, {"pins", Value{std::move(rows.pins)}}, {"pads", Value{std::move(rows.pads)}}, {"holes", Value{std::move(holes)}},
                       {"outline", rectangle(25.4, 17.78)}, {"marks", Value{Array{line({{-7.62, -5.08}, {-7.62, -7.62}})}}}},
                      CHECKED_PINS),
                drawing);
}

/** A part that is wired to a board: its pins and where their wires begin. */
struct Lead {
    Hole pin;
    Place3 at;
};

Object wired(const std::string &prefix, const std::string &word, const std::vector<Lead> &leads) {
    Array pins, ends;
    for (const auto &[hole, at] : leads) {
        pins.push_back(pin(hole.number, hole.name.empty() ? hole.number : hole.name, hole.role, hole.facts));
        ends.push_back(wire_end(hole.number, at));
    }
    return {{"prefix", text(prefix)}, {"word", text(word)}, {"pins", Value{std::move(pins)}}, {"offboard", Value{std::move(ends)}}};
}

/** A relay on its own board. */
File relay() {
    Drawing drawing("relay");
    drawing.block_at(0, 0, 29.2, 25.4, 1.6);
    drawing.block_at(0, 0, 15, 20, 21.3, join(1.6));
    return file(facts("relay-module", "Relay module, 5 V", "boards",
                      "Pololu 2480, basic relay carrier with a 5 V relay: size, pins, EN high from 2.5 V on switches it on, its coil draws 80 mA. Where the pins are is read off the maker's picture; the "
                      "block of the relay is HackCAD's own. Mains voltage can kill: leave that wiring to someone who knows it",
                      {"relay", "switch", "module"},
                      wired("K", "RELAY",
                            {{{"IN", "EN", {}, needs("out", "PIN", "high switches the relay on")}, {-13.3, 2.54, 1.6}},
                             {supply("VDD", "VDD"), {-13.3, 0, 1.6}},
                             {ground("GND"), {-13.3, -2.54, 1.6}},
                             {{"NO", {}, {}}, {12, 5, 1.6}},
                             {{"NC", {}, {}}, {12, 0, 1.6}},
                             {{"COM", {}, {}}, {12, -5, 1.6}}}),
                      CHECKED_PINS),
                drawing);
}

/** A strip of lights that are set one by one; its start is at the origin and it runs along x. */
File light_strip() {
    Drawing drawing("strip");
    drawing.setting("length", "333 mm", true);
    drawing.outline({{-6, 0}, {6, 0}, {6, 4.6}, {-6, 4.6}}, "length", {.plane = "right"});
    auto one = facts("ws2812b-strip", "LED strip WS2812B, 5 V", "components",
                     "Pololu 2547: 12 mm wide, 4.6 mm thick, 60 lights on 2 m, red 5 V, green signal in, black ground; WS2812B data sheet: 3.5 to 5.3 V. The data sheet asks for a signal of 0.7 times the "
                     "supply, 3.5 V at 5 V: a controller of 3.3 V is a little below that. Which wire is where at the start of the strip is HackCAD's own; the end for the next strip is not drawn",
                     {"led", "strip", "neopixel", "ws2812b", "light"},
                     wired("LS", "LED",
                           {{supply("5V", "5V"), {0, 3, 2.3}},
                            {{"DIN", {}, {}, needs("out", "PIN", "at 5 V the strip asks for a signal of 3.5 V, a controller of 3.3 V is a little below that")}, {0, 0, 2.3}},
                            {ground("GND"), {0, -3, 2.3}}}),
                     CHECKED_PINS);
    one.exposed = {"length"};
    one.rows = {{"10 lights, 333 mm", {{"length", "333 mm"}}}, {"30 lights, 1 m", {{"length", "1000 mm"}}}, {"60 lights, 2 m", {{"length", "2000 mm"}}}};
    return file(one, drawing);
}

} // namespace

std::vector<File> electronic_modules() {
    return {esp32(), esp32_c3(), stepper_driver(), motor_driver(), converter(), relay(), light_strip()};
}

} // namespace recipes
