// The Arduino header (R-ELEC-033 C5 to C7): its lines, names that C++ can use, two pins with one name, and that a sketch with it compiles.
#include "core/electronics/pin_names.h"

#include "../process.h"
#include "../temporary.h"

#include <chrono>
#include <optional>
#include <regex>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "circuit_work.h"

namespace {

using circuit_work::Circuit;
using circuit_work::text_of;
using core::electronics::code_name;

struct Toaster : Circuit {
    Toaster() {
        insert("esp32-c3-devkitm-1");
        insert("ws2812b-strip", 100);
        insert("drv8833-driver", 200);
        assign("LS1.DIN", "U1.GPIO8");
        assign("U2.AIN1", "U1.GPIO4");
        assign("U2.AIN2", "U1.GPIO5");
    }
};

std::string name_it(const std::string &pin, const std::string &name) { return R"({"pin":")" + pin + R"(","name":)" + json::write(json::Value{name}) + "}"; }

std::vector<std::string> defines(const std::string &text) {
    std::vector<std::string> found;
    const std::regex line("#define \\w+ \\w+");
    for (std::sregex_iterator one(text.begin(), text.end(), line), end; one != end; ++one)
        found.push_back(one->str());
    return found;
}

/** Whether a sketch with this header in it compiles, by the compiler of this build. */
void compiles(const std::string &header, const std::string &body) {
    if (!Process::supported())
        GTEST_SKIP() << "this system starts no compiler";
    const Temporary temporary;
    put(temporary.path("pins.h"), header);
    put(temporary.path("sketch.cpp"), "#include <Arduino.h>\n#include \"pins.h\"\n#include \"pins.h\"\n" + body);
#ifdef _MSC_VER
    const std::vector<std::string> arguments{"/nologo", "/Zs", "/WX", "/I" HACKCAD_STAND_IN, temporary.path("sketch.cpp")};
#else
    const std::vector<std::string> arguments{"-fsyntax-only", "-Wall", "-Wextra", "-Werror", "-I" HACKCAD_STAND_IN, temporary.path("sketch.cpp")};
#endif
    Process compiler(HACKCAD_COMPILER, arguments);
    EXPECT_EQ(compiler.ended(std::chrono::seconds(60)), std::optional(0)) << header;
}

} // namespace

// R-ELEC-033 TC-2
TEST(circuit_pin_header, the_toaster) {
    Toaster circuit;
    const auto header = circuit.read("pin_header");
    const auto text = text_of(header, "text");
    EXPECT_EQ(text_of(header, "problem"), "");
    EXPECT_EQ(defines(text), (std::vector<std::string>{"#define LED_PIN 8", "#define MOTOR_IN1 4", "#define MOTOR_IN2 5"})) << text;
    compiles(text, "void setup() { pinMode(LED_PIN, OUTPUT); digitalWrite(MOTOR_IN1, LOW); digitalWrite(MOTOR_IN2, HIGH); }\n"
                   "static_assert(LED_PIN == 8 && MOTOR_IN1 == 4 && MOTOR_IN2 == 5, \"the pins\");\n");

    circuit.act("name_pin", name_it("U1.GPIO5", "MOTOR_IN1"));
    const auto refused = circuit.read("pin_header");
    EXPECT_EQ(text_of(refused, "text"), "");
    EXPECT_NE(text_of(refused, "problem").find("GPIO 4"), std::string::npos) << text_of(refused, "problem");
    EXPECT_NE(text_of(refused, "problem").find("GPIO 5"), std::string::npos) << text_of(refused, "problem");

    circuit.act("name_pin", name_it("U1.GPIO5", "2nd led"));
    EXPECT_EQ(defines(text_of(circuit.read("pin_header"), "text")), (std::vector<std::string>{"#define LED_PIN 8", "#define MOTOR_IN1 4", "#define PIN_2ND_LED 5"}));
}

TEST(circuit_pin_header, any_text_becomes_a_name) {
    EXPECT_EQ(code_name("2nd led"), "PIN_2ND_LED");
    EXPECT_EQ(code_name("Motor in-1"), "MOTOR_IN_1");
    EXPECT_EQ(code_name("  "), "");
    EXPECT_EQ(code_name("\xC3\xA9\xE2\x86\x92"), "");
    const std::regex valid("[A-Z][A-Z0-9_]*");
    std::string header = "#ifndef PINS_H\n#define PINS_H\n", body = "int sum() { return 0";
    int number = 0;
    for (const auto *text : {"int", "class", "A0", "INPUT", "OUTPUT", "HIGH", "LED_BUILTIN", "PI", "SDA", "_x", "__x", "a__b", "x\"; system(1); //", "caf\xC3\xA9", "#define X", "9", "a\nb"}) {
        const auto name = code_name(text);
        EXPECT_TRUE(std::regex_match(name, valid)) << text << " gives " << name;
        EXPECT_EQ(code_name(name), name) << "a name stays as it is";
        header += "#undef " + name + "\n#define " + name + " " + std::to_string(++number) + "\n";
        body += " + " + name;
    }
    compiles(header + "#endif\n", body + "; }\nint level = HIGH + LOW + INPUT + OUTPUT + LED_BUILTIN + A0 + SDA;\n");
}

TEST(circuit_pin_header, the_name_of_the_project_cannot_leave_its_comment) {
    const Toaster circuit;
    const core::electronics::PinBook book(circuit.model());
    for (const auto *project : {"night */ int x; /*", "a\n#error no", "back\\", "\?\?/", "\xE2\x80\xA8", ""}) {
        const auto made = core::electronics::pin_header(book, circuit.netlist().parts.front(), project);
        ASSERT_TRUE(std::holds_alternative<std::string>(made));
        const auto text = std::get<std::string>(made);
        EXPECT_EQ(defines(text).size(), 3u) << text;
        compiles(text, "int pin = LED_PIN;\n");
        const auto file = core::electronics::header_file(project);
        EXPECT_TRUE(std::regex_match(file, std::regex("([A-Za-z0-9_]+_)?pins\\.h"))) << file;
    }
    EXPECT_EQ(core::electronics::header_file("Night light"), "Night_light_pins.h");
}

TEST(circuit_pin_header, no_pin_in_use_no_header) {
    Circuit circuit;
    EXPECT_NE(text_of(circuit.read("pin_header"), "problem"), "");
    circuit.insert("arduino-nano");
    EXPECT_NE(text_of(circuit.read("pin_header"), "problem"), "");
}
