// More finished boards: the ones that a project brings from a shop and only has to hold (R-ELEC-023, R-LIB-017). Every size comes from the
// maker named in the part; what a maker does not state is HackCAD's own and says so.
#include "recipes_modules.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace recipes {
namespace {

const std::string CHECKED_BOARD = "; checked 2026-12-30";

/** What a member has to know of a board that many shops sell. */
const std::string MEASURE = "Boards with this name differ between makers. Measure yours. ";

/** The ESP32-C3 SuperMini with its two rows of 8 pins, seen with the USB socket down. */
File esp32_c3_supermini() {
    Rows rows;
    rows.add({gpio(5), gpio(6), gpio(7), gpio(8, AT_START + ", the blue light of the board is on it"), gpio(9, AT_START + ", the button Boot is on it"), gpio(10),
              gpio(20, "marked RX"), gpio(21, "marked TX")},
             {7.62, -9.69}, {0, 2.54}, 1.0, 1.7);
    rows.add({supply("5V", "5V"), ground("GND"), supply("3V3", "3V3"), gpio(4, "", true), gpio(3, "", true), gpio(2, AT_START, true), gpio(1, "", true), gpio(0, "", true)},
             {-7.62, -9.69}, {0, 2.54}, 1.0, 1.7);
    return module_file(facts("esp32-c3-supermini", "ESP32-C3 SuperMini", "boards",
                             MEASURE + "Nologo ESP32-C3 SuperMini, the maker's page and drawing: size, distance of the rows, names of the pins; 3.3 to 6 V on the pin 5V. How far the first "
                                       "pins and the USB socket are from the edge is read off the drawing. It has no holes for screws; what the pins can do: ESP32-C3 data sheet; size of the "
                                       "USB socket: GCT USB4125; thickness, height and hole are HackCAD's own" + OUR_COPPER,
                             {"esp32", "esp32-c3", "supermini", "risc-v", "wifi", "microcontroller", "module"},
                             {{"prefix", text("U")}, {"pins", Value{std::move(rows.pins)}}, {"ratings", Value{Object{{"logic_voltage", Value{3.3}}}}}, {"pads", Value{std::move(rows.pads)}},
                              {"outline", rectangle(18, 22.52)}, {"marks", Value{Array{line({{-4.47, -11.26}, {-4.47, -6}, {4.47, -6}, {4.47, -11.26}})}}}},
                             CHECKED_BOARD),
                       {.name = "supermini", .width = 18, .length = 22.52, .underside = 2.5, .below = two_rows(15.24, 20.32, -0.8),
                        .parts = {{0, -9.61, 8.94, 7.1, 3.16}}, .version = "Nologo, seen 2026-12", .ports = {{"USB", {0, -13.16}, {0, -1}, 8.94, 3.16, 1.58}}});
}

/** The stepper driver with the A4988 chip. */
File a4988() {
    Rows rows;
    rows.add({{"EN", {}, {}, needs("out", "EN", "low switches the motor on")}, {"MS1", {}, {}}, {"MS2", {}, {}}, {"MS3", {}, {}}, {"RST", {}, {}, {}},
              {"SLP", {}, {}}, {"STEP", {}, {}, needs("out", "STEP")}, {"DIR", {}, {}, needs("out", "DIR")}},
             {-6.35, 8.89}, {0, -2.54}, 1.0, 1.7);
    rows.add({motor_supply("VMOT"), ground("GND1"), motor_output("2B", "coil 2"), motor_output("2A", "coil 2"), motor_output("1A", "coil 1"), motor_output("1B", "coil 1"), supply("VDD", "VDD"), ground("GND2")},
             {6.35, 8.89}, {0, -2.54}, 1.0, 1.7);
    return module_file(facts("a4988-driver", "A4988 stepper driver", "boards",
                             MEASURE + "Pololu 1182, A4988 stepper motor driver carrier, and its dimension diagram md09b of 2015-12-15: size, rows, thickness, height and pins; VMOT 8 to 35 V "
                                       "for the motor. The height is without a heat sink. It has no holes for screws; the plastic of its pins is HackCAD's own" + OUR_COPPER,
                             {"stepper", "driver", "a4988", "module"},
                             {{"prefix", text("U")}, {"word", text("STEPPER")}, {"pins", Value{std::move(rows.pins)}}, {"pads", Value{std::move(rows.pads)}}, {"outline", rectangle(15.24, 20.32)},
                              {"marks", Value{Array{line({{-7.62, 7.62}, {-5.08, 10.16}})}}}},
                             CHECKED_BOARD),
                       {.name = "a4988", .width = 15.24, .length = 20.32, .thickness = 1.57, .underside = 2.5, .below = two_rows(12.7, 20.32), .parts = {{0, 0, 5, 5, 1.8}},
                        .version = "md09b", .warm = true});
}

/** A converter from a higher voltage to 5 V. */
File buck_converter() {
    return module_file(facts("buck-converter-5v", "Buck converter, 5 V, 2.5 A", "power",
                             MEASURE + "Pololu 2858, D24V22F5 step-down regulator, and its dimension diagram reg19a of 2015-11-12: size, two holes of 2.18 mm for M2 screws, thickness and "
                                       "height; up to 36 V in, 5 V out; parts below the board reach down 1.1 mm. The order of its pins is read off the maker's picture. Boards with the LM2596 "
                                       "chip have other sizes: make a reference board from yours",
                             {"buck", "step-down", "regulator", "converter", "5 V", "power", "module"},
                             wired("PS", "POWER",
                                   {{{"PG", {}, {}}, {-7.62, -7.62, 1.02}},
                                    {{"EN", {}, {}}, {-5.08, -7.62, 1.02}},
                                    {supply("VIN", "VIN"), {-2.54, -7.62, 1.02}},
                                    {ground("GND1"), {0, -7.62, 1.02}},
                                    {supply("VOUT", "VOUT"), {2.54, -7.62, 1.02}},
                                    {ground("GND2"), {-7.62, 3.05, 1.02}}}),
                             CHECKED_BOARD),
                       {.name = "buck", .width = 17.78, .length = 17.78, .thickness = 1.02, .parts = {{0, 0.5, 15, 8, 6}}, .holes = {{-6.6, 6.6}, {6.6, -6.6}}, .hole = 2.18,
                        .version = "reg19a", .warm = true});
}

/** A driver for two motors with a heat sink. */
File l298n() {
    const auto in = [](const std::string &name) { return Hole{name, {}, {}, needs("out", name)}; };
    return module_file(facts("l298n-driver", "L298N motor driver", "boards",
                             MEASURE + "Handson Technology user guide MDU-1049: 43 x 43 mm and 27 mm high, 5 to 35 V, 2 A. The guide gives no sizes for its holes: four of 3 mm, 37 mm apart, and the "
                                       "places of the terminals are read off its picture. The thickness is HackCAD's own",
                             {"motor", "driver", "l298n", "h-bridge", "module"},
                             wired("U", "MOTOR",
                                   {{supply("5V", "5V"), {-18.2, 13.6, 1.6}}, {ground("GND"), {-18.2, 8.3, 1.6}}, {motor_supply("12V"), {-18.2, 3.2, 1.6}},
                                    {in("ENA"), {-19, -1.4, 1.6}}, {in("IN1"), {-19, -3.9, 1.6}}, {in("IN2"), {-19, -6.4, 1.6}}, {in("IN3"), {-19, -9, 1.6}}, {in("IN4"), {-19, -11.6, 1.6}},
                                    {in("ENB"), {-19, -14.1, 1.6}}, {motor_output("A1", "output A"), {-11.1, 17.7, 1.6}}, {motor_output("A2", "output A"), {-6.1, 17.7, 1.6}},
                                    {motor_output("B1", "output B"), {-11.1, -17.3, 1.6}}, {motor_output("B2", "output B"), {-6.1, -17.3, 1.6}}}),
                             CHECKED_BOARD),
                       {.name = "l298n", .width = 43, .length = 43, .parts = {{14, 0, 15, 24, 25.4}, {-17.5, 8.4, 7.5, 15, 10}, {-8.6, 17.5, 10.5, 7.5, 10}, {-8.6, -17.3, 10.5, 7.5, 10}},
                        .holes = {{-18.5, -18.5}, {18.5, -18.5}, {-18.5, 18.5}, {18.5, 18.5}}, .hole = 3, .version = "MDU-1049", .warm = true});
}

/** A controller for a machine with four axes, with its ESP32 and its stepper drivers on it. */
File fluidnc() {
    return module_file(facts("fluidnc-4-axes", "FluidNC controller, 4 axes", "boards",
                             MEASURE + "TMC2209_4x_DK V2.6 by B. Dring, the published board files: size, four holes of 3.56 mm and the places of the sockets and of the power terminal; the board "
                                       "prints which side of the terminal is plus. Drawn with an ESP32 DevKitC in its sockets, the USB socket to the right, and a micro SD card. Heights and the "
                                       "sizes of the openings are HackCAD's own: measure them. The plugs of the motors and switches are not listed as pins",
                             {"cnc", "grbl", "fluidnc", "esp32", "tmc2209", "controller", "stepper", "module"},
                             wired("U", "CNC", {{motor_supply("VMOT"), {43.2, -24.9, 1.6}}, {ground("GND"), {43.2, -24.9, 1.6}}}), CHECKED_BOARD),
                       {.name = "fluidnc", .width = 100, .length = 75,
                        .parts = {{25.16, 14.07, 48.26, 27.94, 15.7}, {47, 14.07, 6, 8, 15.3}, {43.2, -24.85, 8, 10, 10}, {42.5, 13.85, 15, 14, 1.8}},
                        .holes = {{-46.75, -34.25}, {46.75, -34.25}, {-46.75, 34.25}, {46.75, 34.25}}, .hole = 3.56, .version = "V2.6",
                        .ports = {{"USB", {50, 14.07}, {1, 0}, 8, 2.7, 13.95}, {"micro SD", {50, 13.85}, {1, 0}, 12, 1.8, 0.9, true}}, .warm = true});
}

/** A stepper driver in a metal case of its own. */
File external_driver() {
    const auto in = [](const std::string &name, const std::string &word) { return Hole{name, {}, {}, needs("out", word)}; };
    return module_file(facts("dm542t-driver", "Stepper driver DM542T, external", "boards",
                             MEASURE + "StepperOnline DM542T manual, figure 1: 118 x 75.5 x 25.5 mm with the holes of 3.5 mm in its foot, 112 mm apart; 20 to 50 V. The thickness of the foot and the "
                                       "places of the terminals are HackCAD's own. The maker asks for it to stand on its narrow side for cooling",
                             {"stepper", "driver", "dm542", "dm542t", "external", "module"},
                             wired("U", "STEPPER",
                                   {{in("PUL+", "STEP"), {-40, -35, 12}}, {{"PUL-", {}, {}}, {-35, -35, 12}}, {in("DIR+", "DIR"), {-30, -35, 12}}, {{"DIR-", {}, {}}, {-25, -35, 12}},
                                    {in("ENA+", "EN"), {-20, -35, 12}}, {{"ENA-", {}, {}}, {-15, -35, 12}}, {ground("GND"), {10, -35, 12}}, {motor_supply("+V"), {15, -35, 12}},
                                    {motor_output("A+", "coil A"), {20, -35, 12}}, {motor_output("A-", "coil A"), {25, -35, 12}}, {motor_output("B+", "coil B"), {30, -35, 12}}, {motor_output("B-", "coil B"), {35, -35, 12}}}),
                             CHECKED_BOARD),
                       {.name = "dm542t", .width = 118, .length = 75.5, .thickness = 2, .parts = {{0, 0, 104, 75.5, 23.5}},
                        .holes = {{-56, -12.45}, {56, -12.45}, {-56, 10.05}, {56, 10.05}}, .hole = 3.5, .version = "DM542T", .warm = true});
}

/** Eight lights in a row on a small board. */
File light_stick() {
    std::vector<Block> lights;
    for (int n = 0; n < 8; ++n)
        lights.push_back({-22.225 + 6.35 * n, -1.27, 5, 5, 1.59});
    return module_file(facts("ws2812b-stick-8", "LED strip WS2812B, 8 lights", "components",
                             "Adafruit 1426, NeoPixel Stick, its page and the maker's board file v2: size, 3.19 mm high, two holes of 2.2 mm for M2 screws, lights and pins; the maker's strips on tape "
                             "have no holes. WS2812B data sheet: 3.5 to 5.3 V, a signal of 0.7 times the supply. The thickness of the board is HackCAD's own",
                             {"led", "strip", "stick", "neopixel", "ws2812b", "light", "module"},
                             wired("LS", "LED",
                                   {{ground("GND1"), {-24, -3.81, 1.6}},
                                    {supply("5V", "5V"), {-24, -1.27, 1.6}},
                                    {{"DIN", {}, {}, needs("out", "PIN", "at 5 V the lights ask for a signal of 3.5 V, a controller of 3.3 V is a little below that")}, {-24, 1.27, 1.6}},
                                    {ground("GND2"), {-24, 3.81, 1.6}},
                                    {ground("GND3"), {24, -3.81, 1.6}},
                                    {{"DOUT", {}, {}}, {24, -1.27, 1.6}},
                                    {supply("5V_2", "5V"), {24, 1.27, 1.6}},
                                    {ground("GND4"), {24, 3.81, 1.6}}}),
                             CHECKED_BOARD),
                       {.name = "stick", .width = 50.8, .length = 10.16, .parts = lights, .holes = {{-12.7, 3.048}, {12.7, 3.048}}, .hole = 2.2, .version = "v2"});
}

/** A display without its electronics, seen with its cable down: as large as its glass, and where the picture is on it (R-ELEC-038 C1). */
struct Screen {
    std::string id, name, source, word;
    std::vector<std::string> tags;
    double width = 0, height = 0, thickness = 0;
    double picture_width = 0, picture_height = 0;
    double left = 0, top = 0; ///< From the edges of the glass to the picture.
};

File display(const Screen &one) {
    const auto exactly = [](double value) { return Value{std::round(value * 1000) / 1000}; };
    return module_file(facts(one.id, one.name, "boards", one.source, one.tags,
                             {{"prefix", text("DS")}, {"word", text(one.word)}, {"bare", Value{true}}, {"pins", Value{Array{}}},
                              {"picture", Value{Object{{"width", Value{one.picture_width}}, {"height", Value{one.picture_height}},
                                                       {"right", exactly(one.left + one.picture_width / 2 - one.width / 2)},
                                                       {"up", exactly(one.height / 2 - one.top - one.picture_height / 2)}}}}},
                             "; checked 2027-01-01"),
                       {.name = "display", .width = one.width, .length = one.height, .thickness = one.thickness});
}

std::vector<File> displays() {
    return {display({.id = "display-raspberry-pi-touch-7", .name = "Raspberry Pi Touch Display, 7 in",
                     .source = "Raspberry Pi, mechanical drawing of the 7 inch display, rev. 003 of 2021-11-22: glass 192.96 x 110.76 mm, 5.96 mm thick without what is behind it, picture "
                               "154.08 x 85.92 mm, each to 0.2 mm. The cables, the board and the threaded brackets behind the glass are not drawn: leave room for them",
                     .word = "DISPLAY", .tags = {"display", "screen", "touch", "lcd", "raspberry pi", "7 inch", "800x480"},
                     .width = 192.96, .height = 110.76, .thickness = 5.96, .picture_width = 154.08, .picture_height = 85.92, .left = 19.44, .top = 11.41}),
            display({.id = "display-panel-5-inch-800x480", .name = "Display panel 5 in, 800 × 480",
                     .source = "Waveshare, drawing of the panel of its 5inch HDMI LCD: 120.7 x 75.8 mm, at most 3.1 mm thick, picture 108 x 64.8 mm, 3.36 mm from the edge across from the cable, "
                               "each to 0.2 mm. This is the panel alone, without the board that is often glued behind it. Panels with this name differ: measure yours",
                     .word = "DISPLAY", .tags = {"display", "screen", "tft", "lcd", "panel", "5 inch", "800x480"},
                     .width = 120.7, .height = 75.8, .thickness = 3.1, .picture_width = 108, .picture_height = 64.8, .left = 6.35, .top = 3.36}),
            display({.id = "display-oled-0-96-glass", .name = "OLED glass 0.96 in, 128 × 64",
                     .source = "Univision UG-2864HSWEG01, data sheet SAS1-9046-B, parts 1.2 and 1.4: glass 26.7 x 19.26 mm, 1.45 mm thick, picture 21.744 x 10.864 mm, 2.1 mm from the edge across "
                               "from the cable. This is the glass alone: the small boards with four pins that carry it differ between makers, so measure yours",
                     .word = "OLED", .tags = {"display", "screen", "oled", "ssd1306", "0.96 inch", "128x64"},
                     .width = 26.7, .height = 19.26, .thickness = 1.45, .picture_width = 21.744, .picture_height = 10.864, .left = 2.478, .top = 2.1})};
}

} // namespace

std::vector<File> electronic_boards() {
    std::vector<File> files{esp32_c3_supermini(), a4988(), buck_converter(), l298n(), fluidnc(), external_driver(), light_stick()};
    for (auto &one : displays())
        files.push_back(std::move(one));
    return files;
}

} // namespace recipes
