// The electronic parts of the built-in library with their footprints on a circuit board (R-ELEC-008 C4): the shelves Boards,
// Controls, Power and Components. The places and sizes of the holes come from the makers' drawings named in each part. Few
// makers state how large the copper around a hole is, and some state no hole: those sizes are HackCAD's own, and the source says so.
#include "recipes_electronic_parts.h"

#include <array>
#include <cstddef>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace recipes {
namespace {

// The body of every part is a box, a disc or a few of them that touch, from the board at z = 0 up.

/** What a pin with this name does. */
std::string role_of(const std::string &name) {
    for (const char *ground : {"GND", "AGND"})
        if (name == ground)
            return "ground";
    for (const char *supply : {"5V", "3V3", "VIN", "VSYS", "VBUS", "3V3(OUT)"})
        if (name == supply)
            return "supply";
    for (const char *analog : {"A0", "A1", "A2", "A3", "A4", "A5", "A6", "A7"})
        if (name == analog)
            return "analog";
    if (name[0] == 'D' || name.starts_with("GP"))
        return "io";
    return {};
}

/** What the pins of an Arduino Nano can do: its data sheet, its pinout drawing and the data sheet of the ATmega328P. */
Object nano_pin(const std::string &name) {
    if (name[0] == 'A' && name.size() == 2) {
        const int number = name[1] - '0';
        return can(number > 5 ? "analog" : number == 4 ? "in out analog sda" : number == 5 ? "in out analog scl" : "in out analog", name,
                   number > 5 ? "analog input only" : "");
    }
    if (name[0] != 'D')
        return {};
    const int number = std::stoi(name.substr(1));
    const bool pulses = number == 3 || number == 5 || number == 6 || number == 9 || number == 10 || number == 11;
    return can(std::string("in out") + (pulses ? " pwm" : "") + (number == 2 || number == 3 ? " interrupt" : ""), std::to_string(number),
               number < 2 ? "the USB connection uses it for programs and messages" : "");
}

/** What the pins of a Raspberry Pi Pico can do: its data sheet and the table of functions of the RP2040. */
Object pico_pin(const std::string &name) {
    if (!name.starts_with("GP"))
        return {};
    const int number = std::stoi(name.substr(2));
    return can(std::string("in out") + (number >= 26 ? " analog" : "") + " pwm" + (number % 2 == 0 ? " sda" : " scl"), std::to_string(number));
}

/** What the pins of a Raspberry Pi Zero 2 W can do: the pages on GPIO of its maker. */
Object pi_pin(const std::string &name) {
    if (!name.starts_with("GPIO"))
        return {};
    const int number = std::stoi(name.substr(4));
    if (number < 2)
        return reserved("it is kept for the memory of a board that is plugged on (HAT)");
    const bool pulses = number == 12 || number == 13 || number == 18 || number == 19;
    return can(std::string("in out") + (pulses ? " pwm" : "") + (number == 2 ? " sda" : number == 3 ? " scl" : ""), std::to_string(number),
               number == 14 || number == 15 ? "the serial port uses it" : "");
}

/** The Arduino Nano with its two rows of 15 pins, on headers soldered into the board. */
File nano() {
    const std::array<const char *, 15> left = {"D13", "3V3", "AREF", "A0", "A1", "A2", "A3", "A4", "A5", "A6", "A7", "5V", "RST1", "GND1", "VIN"};
    const std::array<const char *, 15> right = {"D12", "D11", "D10", "D9", "D8", "D7", "D6", "D5", "D4", "D3", "D2", "GND2", "RST2", "D0", "D1"};
    Array pins, pads;
    for (const auto &[side, names] : {std::pair{-1.0, left}, std::pair{1.0, right}})
        for (std::size_t i = 0; i < names.size(); ++i) {
            const std::string number = names[i];
            const std::string name = number.starts_with("GND") ? "GND" : number.starts_with("RST") ? "RST" : number;
            pins.push_back(pin(number, name, role_of(name), nano_pin(name)));
            pads.push_back(ring(number, {side * 7.62, 17.78 - 2.54 * static_cast<double>(i)}, 1.0, 1.7));
        }
    Drawing drawing("nano");
    drawing.block_at(0, 0, 18, 43.2, 1.6, {.offset = "2.5 mm"});
    for (const double side : {-1.0, 1.0})
        drawing.block_at(side * 7.62, 0, 2.54, 38.1, 2.5, join());
    drawing.block_at(0, -18, 7.62, 5.08, 8.5, join(4.1)); // the ICSP header, the highest part
    return file(facts("arduino-nano", "Arduino Nano", "boards",
                      "Arduino Nano A000005 data sheet, pages 9 and 11 (modified 2026-12-23): board, rows of pins and total height. The height above "
                      "the board is the total less 6 mm of pin, which is HackCAD's assumption; the hole of 1.0 mm is too" + OUR_COPPER +
                          "; what the pins can do: the same data sheet, the pinout drawing of the board and the ATmega328P data sheet (checked 2026-12-30)",
                      {"arduino", "nano", "microcontroller", "atmega328", "module"},
                      {{"prefix", text("U")}, {"pins", Value{std::move(pins)}}, {"ratings", Value{Object{{"logic_voltage", Value{5.0}}}}},
                       {"pads", Value{std::move(pads)}}, {"outline", rectangle(18, 43.2)},
                       {"marks", Value{Array{line({{-3.9, 21.6}, {-3.9, 16}, {3.9, 16}, {3.9, 21.6}})}}}, {"height", Value{12.6}}}),
                drawing);
}

/** The Raspberry Pi Pico with its 40 pins; pin 1 is at the left of the USB connector. */
File pico() {
    const std::array<const char *, 40> names = {"GP0", "GP1", "GND", "GP2", "GP3", "GP4", "GP5", "GND", "GP6", "GP7",
                                                "GP8", "GP9", "GND", "GP10", "GP11", "GP12", "GP13", "GND", "GP14", "GP15",
                                                "GP16", "GP17", "GND", "GP18", "GP19", "GP20", "GP21", "GND", "GP22", "RUN",
                                                "GP26", "GP27", "AGND", "GP28", "ADC_VREF", "3V3(OUT)", "3V3_EN", "GND", "VSYS", "VBUS"};
    Array pins, pads;
    for (std::size_t i = 0; i < names.size(); ++i) {
        const bool left = i < 20;
        const double row = left ? static_cast<double>(i) : static_cast<double>(39 - i);
        const auto number = std::to_string(i + 1);
        pins.push_back(pin(number, names[i], role_of(names[i]), pico_pin(names[i])));
        pads.push_back(ring(number, {left ? -8.89 : 8.89, 24.13 - 2.54 * row}, 1.0, 1.7));
    }
    Drawing drawing("pico");
    drawing.block_at(0, 0, 21, 51, 1, {.offset = "2.5 mm"});
    for (const double side : {-1.0, 1.0})
        drawing.block_at(side * 8.89, 0, 2.54, 50.8, 2.5, join());
    return file(facts("raspberry-pi-pico", "Raspberry Pi Pico", "boards",
                      "Raspberry Pi Pico data sheet, pages 4 to 7: board, 40 holes of 1.0 mm, names of the pins. It does not state the height of the "
                      "board on its headers: type it" + OUR_COPPER +
                          "; what the pins can do: Pico data sheet release 22 and RP2040 data sheet, table 2 (checked 2026-12-30); interrupts are left out, they are not in those pages",
                      {"raspberry pi", "pico", "rp2040", "microcontroller", "module"},
                      {{"prefix", text("U")}, {"pins", Value{std::move(pins)}}, {"ratings", Value{Object{{"logic_voltage", Value{3.3}}}}},
                       {"pads", Value{std::move(pads)}}, {"outline", rectangle(21, 51)},
                       {"marks", Value{Array{line({{-4, 25.5}, {-4, 20}, {4, 20}, {4, 25.5}})}}}}),
                drawing);
}

/** The Raspberry Pi Zero 2 W with its header of two rows of 20. */
File pi_zero() {
    const std::array<const char *, 40> names = {"3V3", "5V", "GPIO2", "5V", "GPIO3", "GND", "GPIO4", "GPIO14", "GND", "GPIO15",
                                                "GPIO17", "GPIO18", "GPIO27", "GND", "GPIO22", "GPIO23", "3V3", "GPIO24", "GPIO10", "GND",
                                                "GPIO9", "GPIO25", "GPIO11", "GPIO8", "GND", "GPIO7", "GPIO0", "GPIO1", "GPIO5", "GND",
                                                "GPIO6", "GPIO12", "GPIO13", "GND", "GPIO19", "GPIO16", "GPIO26", "GPIO20", "GND", "GPIO21"};
    Array pins, pads;
    for (std::size_t i = 0; i < names.size(); ++i) {
        const auto number = std::to_string(i + 1);
        pins.push_back(pin(number, names[i], role_of(names[i]), pi_pin(names[i])));
        pads.push_back(ring(number, {-24.13 + 2.54 * static_cast<double>(i / 2), i % 2 == 0 ? 10.23 : 12.77}, 1.0, 1.7));
    }
    Drawing drawing("pi");
    drawing.block_at(0, 0, 65, 30, 1.4, {.offset = "2.5 mm"});
    drawing.block_at(0, 11.5, 50.8, 5.08, 2.5, join());
    return file(facts("raspberry-pi-zero-2-w", "Raspberry Pi Zero 2 W", "boards",
                      "Raspberry Pi Zero 2 W mechanical drawing: board and place of the header; names of the pins from the table of the gpiozero library. "
                      "The thickness and the hole of 1.0 mm are HackCAD's own; the drawing does not state a height: type it" + OUR_COPPER +
                          "; what the pins can do: the GPIO pages of the Raspberry Pi documentation (checked 2026-12-30); interrupts are left out, they are not in those pages",
                      {"raspberry pi", "zero", "pi zero", "computer", "module"},
                      {{"prefix", text("U")}, {"pins", Value{std::move(pins)}}, {"ratings", Value{Object{{"logic_voltage", Value{3.3}}}}},
                       {"pads", Value{std::move(pads)}}, {"outline", rectangle(65, 30)},
                       {"marks", Value{Array{line({{-25.4, 8.96}, {25.4, 8.96}})}}}}),
                drawing);
}

/** A USB-C socket for power: the opening faces down in its frame. */
File usb_c() {
    Array pads;
    for (const double side : {-1.0, 1.0})
        for (const double y : {-0.8, 3.0})
            pads.push_back(slot("SH", {side * 4.32, y}, {0.6, 1.2}, {1.1, 1.7}));
    const std::tuple<const char *, double, double> contacts[] = {{"B12", -2.75, 0.8}, {"B9", -1.52, 0.76}, {"A5", -0.5, 0.7},
                                                                 {"B5", 0.5, 0.7},    {"A9", 1.52, 0.76},  {"A12", 2.75, 0.8}};
    for (const auto &[number, x, width] : contacts)
        pads.push_back(surface(number, {x, 3.08}, {width, 1.2}));
    Drawing drawing("socket");
    drawing.block_at(0, 0, 8.94, 6.8, 3.16);
    return file(facts("usb-c-power", "USB-C socket, power only", "power",
                      "GCT USB4125 drawing of 2020-09-28, revision A6: body and recommended pads", {"usb", "usb-c", "type-c", "connector", "power"},
                      {{"prefix", text("J")},
                       {"pins", Value{Array{pin("SH", "shell", "ground"), pin("A5", "CC1"), pin("A9", "VBUS", "supply", power("source")), pin("A12", "GND", "ground"),
                                            pin("B5", "CC2"), pin("B9", "VBUS", "supply", power("source")), pin("B12", "GND", "ground")}}},
                       {"pads", Value{std::move(pads)}},
                       {"outline", rectangle(8.94, 6.8)},
                       {"height", Value{3.16}},
                       {"ports", Value{Array{port("USB-C", {0, -3.4}, {0, -1}, 8.94, 3.16)}}},
                       {"edge", Value{true}}}),
                drawing);
}

File barrel_jack() {
    Drawing drawing("jack");
    drawing.block_at(0, 0, 9, 14.4, 11);
    return file(facts("barrel-jack", "Barrel jack, 5.5 × 2.0 mm", "power",
                      "Same Sky PJ-102AH data sheet of 2024-09-12, page 2: body and recommended slots" + OUR_COPPER,
                      {"dc jack", "power jack", "barrel", "5.5 mm", "connector", "power"},
                      {{"prefix", text("J")},
                       {"pins", Value{Array{pin("1", "centre pin", "supply", power("source")), pin("2", "sleeve", "ground"), pin("3", "sleeve switch")}}},
                       {"pads", Value{Array{slot("1", {0, 6.5}, {1.6, 1}, {2.6, 2}), slot("2", {0, 0.5}, {1.6, 1}, {2.6, 2}),
                                            slot("3", {4.7, 3.5}, {1, 1.6}, {2, 2.6})}}},
                       {"outline", rectangle(9, 14.4)},
                       {"height", Value{11.0}},
                       {"ports", Value{Array{port("plug", {0, -7.2}, {0, -1}, 9, 11)}}},
                       {"edge", Value{true}}}),
                drawing);
}

File battery_plug() {
    Drawing drawing("header");
    drawing.block_at(0, 0, 5.9, 4.5, 6);
    return file(facts("jst-ph-2", "Battery plug JST PH, 2 pins", "power",
                      "JST PH series catalogue, pages 49 and 50, header B2B-PH-K-S: body, pins and hole of 0.7 mm. Which pin is plus differs by "
                      "battery: check yours" + OUR_COPPER,
                      {"jst", "ph", "battery", "lipo", "connector", "power"},
                      {{"prefix", text("J")},
                       {"pins", Value{Array{pin("1"), pin("2")}}},
                       {"pads", Value{Array{ring("1", {1, -0.55}, 0.7, 1.4), ring("2", {-1, -0.55}, 0.7, 1.4)}}},
                       {"outline", rectangle(5.9, 4.5)},
                       {"marks", Value{Array{line({{0.5, -2.25}, {0.5, -1.6}, {1.5, -1.6}, {1.5, -2.25}})}}},
                       {"height", Value{6.0}}}),
                drawing);
}

/** The middle of its frame is the shaft. */
File potentiometer() {
    Drawing drawing("pot");
    drawing.block_at(0, -0.25, 10, 11.5, 6.8);
    drawing.disc("6 mm", mm(8.2), join(6.8));
    return file(facts("potentiometer", "Potentiometer, 9 mm", "controls",
                      "Bourns PTV09A-4 data sheet with a shaft of 15 mm: body, pins, holes and shaft; its lower edge is read off the drawing" + OUR_COPPER,
                      {"pot", "knob", "volume", "variable resistor", "control"},
                      {{"prefix", text("RV")}, {"symbol", text("potentiometer")},
                       {"word", text("KNOB")},
                       {"pins", Value{Array{pin("1", "end"), pin("2", "wiper", "", needs("analog", "PIN")), pin("3", "end"), pin("MP", "mounting")}}},
                       {"pads", Value{Array{ring("1", {-2.5, -7}, 1, 2), ring("2", {0, -7}, 1, 2), ring("3", {2.5, -7}, 1, 2),
                                            slot("MP", {-5.3, 0}, {1.8, 2.2}, {2.8, 3.2}), slot("MP", {5.3, 0}, {1.8, 2.2}, {2.8, 3.2})}}},
                       {"outline", rectangle(-5, -6, 5, 5.5)},
                       {"height", Value{15.0}}}),
                drawing);
}

File slide_switch() {
    Drawing drawing("switch");
    drawing.block_at(0, 0, 11.6, 4, 3.4);
    drawing.block_at(1.25, 0, 2, 2, 2, join(3.4));
    return file(facts("slide-switch", "Slide switch", "controls",
                      "E-Switch EG1218 data sheet: body, lever and holes" + OUR_COPPER, {"switch", "on off", "spdt", "control"},
                      {{"prefix", text("S")}, {"symbol", text("switch")},
                       {"word", text("SWITCH")},
                       {"pins", Value{Array{pin("1", "throw", "", needs("in", "PIN")), pin("2", "common", "", needs("in", "PIN")), pin("3", "throw", "", needs("in", "PIN"))}}},
                       {"pads", Value{Array{ring("1", {-2.5, 0}, 1, 1.8), ring("2", {0, 0}, 1, 1.8), ring("3", {2.5, 0}, 1, 1.8)}}},
                       {"outline", rectangle(11.6, 4)},
                       {"height", Value{5.4}}}),
                drawing);
}

File button() {
    Drawing drawing("button");
    drawing.block_at(0, 0, 6.2, 6.2, 4.9);
    drawing.disc("3.5 mm", mm(0.85), join(4.9));
    return file(facts("tactile-button", "Push button, 6 mm, 2 pins", "controls",
                      "E-Switch TL1150 data sheet: body, button, its travel of 0.35 mm +-0.2 mm and holes of 1.2 mm" + OUR_COPPER, {"button", "tactile", "tact switch", "switch", "control"},
                      {{"prefix", text("S")}, {"symbol", text("button")},
                       {"word", text("BTN")},
                       {"pins", Value{Array{pin("1", "", "", needs("in", "PIN")), pin("2", "", "", needs("in", "PIN"))}}},
                       {"pads", Value{Array{ring("1", {-2.45, 0}, 1.2, 2.2), ring("2", {2.45, 0}, 1.2, 2.2)}}},
                       {"outline", rectangle(6.2, 6.2)},
                       {"marks", Value{Array{circle(3.5)}}},
                       {"height", Value{5.75}},
                       {"travel", Value{0.35}}}),
                drawing);
}

/** The middle of its frame is the stick. */
File analog_stick() {
    Array pins, pads;
    for (int i = 0; i < 3; ++i) {
        const auto number = std::to_string(i + 1);
        const double along = 2.5 * (i - 1);
        const bool wiper = i == 1;
        pins.push_back(pin("VR1-" + number, wiper ? "wiper 1" : "end 1", "", wiper ? needs("analog", "VR1") : Object{}));
        pads.push_back(ring("VR1-" + number, {8.73, along}, 1, 1.8));
        pins.push_back(pin("VR2-" + number, wiper ? "wiper 2" : "end 2", "", wiper ? needs("analog", "VR2") : Object{}));
        pads.push_back(ring("VR2-" + number, {-along, 8.73}, 1, 1.8));
    }
    const std::pair<const char *, Place> contacts[] = {{"a", {-3.25, -5.75}}, {"b", {-3.25, -10.25}}, {"c", {3.25, -5.75}}, {"d", {3.25, -10.25}}};
    for (const auto &[number, at] : contacts) {
        pins.push_back(pin(number, "switch"));
        pads.push_back(ring(number, at, 1.2, 2));
    }
    pins.push_back(pin("MP", "mounting"));
    for (const double x : {-6.325, 6.325})
        for (const double y : {-5.0, 5.0})
            pads.push_back(ring("MP", {x, y}, 1.5, 2.5));
    Drawing drawing("stick");
    drawing.block_at(0, 0, 13.15, 13.15, 11.2);
    drawing.block_at(8.2, 0, 3.6, 9, 10.8, join());
    drawing.block_at(0, 8.2, 9, 3.6, 10.8, join());
    drawing.block_at(0, -9, 9, 5.4, 6, join());
    drawing.disc("4 mm", mm(7.75), join(11.2));
    return file(facts("analog-stick", "Analog stick with button", "controls",
                      "ALPS RKJXV122400R, catalogue page: body, holes and height of the stick. The thickness of the stick and the shape of its housings are "
                      "read off the drawing; the maker does not say which contacts of the switch are joined: check with a meter" + OUR_COPPER +
                          "; that contact 2 is the wiper: figure A on the maker's page of the product (checked 2026-12-30)",
                      {"joystick", "thumbstick", "stick", "control"},
                      {{"prefix", text("RV")},
                       {"word", text("STICK")},
                       {"pins", Value{std::move(pins)}},
                       {"pads", Value{std::move(pads)}},
                       {"holes", Value{Array{bore({-4.3, 0}, 1.6), bore({4.3, 0}, 1.6)}}},
                       {"outline", rectangle(-8.2, -11.7, 10, 10)},
                       {"height", Value{18.95}}}),
                drawing);
}

File led() {
    Drawing drawing("led");
    drawing.disc("5.9 mm", mm(1));
    drawing.disc("5 mm", mm(7.6), join(1));
    return file(facts("led-red", "LED, red, 5 mm", "components",
                      "Kingbright WP7113ID data sheet, revision V.14A: body, pins 2.54 mm apart, 1.9 V at 10 mA. The hole of 0.9 mm is HackCAD's own" + OUR_COPPER + "; how far apart the bent leads reach, 0.1 to 0.6 in, is HackCAD's own",
                      {"led", "light", "diode", "5 mm"},
                      {{"prefix", text("D")}, {"symbol", text("led")},
                       {"word", text("LED")},
                       {"pins", Value{Array{pin("1", "anode", "anode", needs("out", "PIN")), pin("2", "cathode", "cathode", needs("out", "PIN"))}}},
                       {"ratings", Value{Object{{"forward_voltage", Value{1.9}}, {"forward_current", Value{0.01}}, {"polarity", Value{true}}}}},
                       {"pads", Value{Array{ring("1", {-1.27, 0}, 0.9, 1.7), ring("2", {1.27, 0}, 0.9, 1.7)}}},
                       {"outline", circle(5.9)},
                       {"marks", Value{Array{line({{2.5, -1.5}, {2.5, 1.5}})}}},
                       {"leads", Value{Object{{"shortest", Value{2.54}}, {"longest", Value{15.24}}}}},
                       {"height", Value{8.6}}}),
                drawing);
}

File photoresistor() {
    Drawing drawing("sensor");
    drawing.outline({{-2.55, -2.15}, {2.55, -2.15}, {2.55, 2.15}, {-2.55, 2.15}}, mm(2));
    return file(facts("photoresistor", "Photoresistor, 5 mm", "components",
                      "Advanced Photonix PDV-P8103 data sheet, revision B: body and leads 3.40 mm apart. The hole of 0.9 mm is HackCAD's own" + OUR_COPPER + "; how far apart the bent leads reach, 0.1 to 0.8 in, is HackCAD's own",
                      {"ldr", "light sensor", "photocell", "light dependent resistor"},
                      {{"prefix", text("LDR")}, {"symbol", text("photoresistor")},
                       {"word", text("LIGHT")},
                       {"pins", Value{Array{pin("1", "", "", needs("analog", "PIN")), pin("2", "", "", needs("analog", "PIN"))}}},
                       {"ratings", Value{Object{{"polarity", Value{false}}}}},
                       {"pads", Value{Array{ring("1", {-1.7, 0}, 0.9, 1.8), ring("2", {1.7, 0}, 0.9, 1.8)}}},
                       {"outline", rectangle(5.1, 4.3)},
                       {"leads", Value{Object{{"shortest", Value{2.54}}, {"longest", Value{20.32}}}}},
                       {"height", Value{2.0}}}),
                drawing);
}

/** Lying on the board, its leads bent down 10.16 mm apart. */
File resistor() {
    constexpr double AXIS = 1.25, LEAD = 0.58, SPAN = 10.16;
    Drawing drawing("resistor");
    drawing.disc_at({0, AXIS}, mm(2.5), mm(6.5), {.offset = mm(-3.25), .plane = "right"});
    drawing.disc_at({0, AXIS}, mm(LEAD), mm(SPAN), {.operation = "join", .offset = mm(-SPAN / 2), .plane = "right"});
    for (const double side : {-1.0, 1.0})
        drawing.disc_at({side * SPAN / 2, 0}, mm(LEAD), mm(AXIS), join());
    return file(facts("resistor", "Resistor, 0.4 W", "components",
                      "Vishay SFR25 data sheet of 2025-02-11, size 0207: body and leads. The distance of 10.16 mm between the holes and the hole of 0.9 mm are "
                      "HackCAD's own" + OUR_COPPER + "; how far apart the bent leads reach, 0.2 to 1.2 in, is HackCAD's own",
                      {"resistor", "ohm", "axial", "0207"},
                      {{"prefix", text("R")}, {"symbol", text("resistor")},
                       {"pins", Value{Array{pin("1"), pin("2")}}},
                       {"ratings", Value{Object{{"inductive", Value{false}}, {"polarity", Value{false}}, {"voltage_rating", Value{250.0}}}}},
                       {"pads", Value{Array{ring("1", {-SPAN / 2, 0}, 0.9, 1.8), ring("2", {SPAN / 2, 0}, 0.9, 1.8)}}},
                       {"outline", rectangle(6.5, 2.5)},
                       {"marks", Value{Array{line({{-SPAN / 2, 0}, {-3.25, 0}}), line({{3.25, 0}, {SPAN / 2, 0}})}}},
                       {"leads", Value{Object{{"shortest", Value{5.08}}, {"longest", Value{30.48}}}}},
                       {"height", Value{2.5}}}),
                drawing);
}

} // namespace

std::vector<File> electronic_parts() {
    return {nano(),          pico(),   pi_zero(),      usb_c(), barrel_jack(),   battery_plug(), potentiometer(),
            slide_switch(), button(), analog_stick(), led(),   photoresistor(), resistor()};
}

} // namespace recipes
