// A pasted pin list (R-ELEC-033 C1 to C4): what each line gives, the reason for one that cannot be used, and text that is made to do harm.
#include "core/electronics/model_parts.h"
#include "core/electronics/pin_list.h"

#include <chrono>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "circuit_work.h"

namespace {

using circuit_work::Array;
using circuit_work::Circuit;
using circuit_work::text_of;
using core::electronics::PinLine;

std::string args(const std::string &text, const std::string &more = {}) { return R"({"text":)" + json::write(json::Value{text}) + more + "}"; }

std::vector<PinLine> linesOf(const Circuit &circuit, const std::string &text) {
    auto model = circuit.model();
    core::electronics::adopt_parts(model);
    return core::electronics::read_pin_list(model, text).lines;
}

/** Why one line is refused; empty for a good one. */
std::string reason(const Circuit &circuit, const std::string &line) {
    const auto lines = linesOf(circuit, line);
    return lines.size() == 1 ? lines[0].reason : std::to_string(lines.size()) + " lines";
}

struct Small : Circuit {
    Small() {
        insert("arduino-nano");
        insert("resistor", 100);
        insert("led-red", 150);
        act("name_pin", R"({"pin":"U1.D2","name":""})"); // which keeps the parts of the model as parts of the circuit
    }
};

} // namespace

// R-ELEC-033 TC-1
TEST(circuit_pin_list, lines_of_a_list) {
    Small circuit;
    const std::string text = "U1 D9 -> R1 1\nu1.gnd1, d1 cathode : GND\n# note\n\nU1 D99 -> R1 2";
    const auto lines = linesOf(circuit, text);
    ASSERT_EQ(lines.size(), 3u);
    EXPECT_EQ(lines[0].reason, "");
    EXPECT_EQ(lines[0].from + " " + lines[0].to, "U1.D9 R1.1");
    EXPECT_EQ(lines[1].reason, "");
    EXPECT_EQ(lines[1].net, "GND");
    EXPECT_EQ(lines[2].number, 5u);
    EXPECT_NE(lines[2].reason.find("U1 has no pin D99"), std::string::npos) << lines[2].reason;
    EXPECT_FALSE(circuit.model().netlist && !circuit.model().netlist->nets.empty()) << "reading changes nothing";

    circuit.act("add_pin_list", args(text));
    EXPECT_EQ(circuit.with("U1.D9"), "R1.1");
    EXPECT_EQ(circuit.with("D1.2"), "U1.GND1");
    EXPECT_EQ(core::electronics::net_of(circuit.netlist(), "D1.2")->name, "GND");
    ASSERT_TRUE(circuit.undo());
    EXPECT_TRUE(circuit.netlist().nets.empty());
}

TEST(circuit_pin_list, a_near_name_is_suggested) {
    Circuit circuit;
    circuit.insert("esp32-devkitc-v4");
    circuit.insert("resistor", 100);
    const auto why = reason(circuit, "ESP23 4 to R1 1");
    EXPECT_NE(why.find("ESP32"), std::string::npos) << why;
    EXPECT_EQ(reason(circuit, "ESP32 4 to R1 1"), "");
    EXPECT_EQ(reason(circuit, "banana 4 to R1 1").find("Did you mean"), std::string::npos);
}

TEST(circuit_pin_list, all_ways_to_part_two_pins) {
    const Small circuit;
    for (const auto *line : {"U1 D9\tR1 1", "U1 D9,R1 1", "U1.D9 -> R1.1", "U1 D9 \xE2\x86\x92 R1 1", "u1 d9 TO r1 1", "  U1 D9->R1 1  ", "U1 D9 -> R1 1 : LED\r"})
        EXPECT_EQ(reason(circuit, line), "") << line;
    for (const auto *line : {"U1 D9", "U1 D9 -> ", "-> R1 1", "U1 -> R1 1", "U1 D9 -> U1 D9", "hello"})
        EXPECT_NE(reason(circuit, line), "") << line;
}

TEST(circuit_pin_list, a_line_that_does_harm_is_refused) {
    Circuit circuit;
    circuit.insert("esp32-devkitc-v4");
    circuit.insert("led-red", 100);
    EXPECT_NE(reason(circuit, "U1 GPIO34 -> D1 1").find("input only"), std::string::npos) << reason(circuit, "U1 GPIO34 -> D1 1");
    EXPECT_NE(reason(circuit, "U1 GPIO6 -> D1 1"), "");
    const auto twice = linesOf(circuit, "U1 4 -> D1 1\nU1 4 -> D1 1");
    EXPECT_EQ(twice.at(0).reason, "");
    EXPECT_NE(twice.at(1).reason.find("connected already"), std::string::npos) << twice.at(1).reason;
    EXPECT_EQ(circuit.refused("add_pin_list", args("U1 GPIO34 -> D1 1")).rfind("Line 1: ", 0), 0u);
    EXPECT_EQ(circuit.refused("add_pin_list", args("U1 4 -> D1 1\n\nU1 99 -> D1 2", R"(,"lines":[1,3])")).rfind("Line 3: ", 0), 0u);
}

TEST(circuit_pin_list, text_without_measure) {
    const Small circuit;
    const auto problem = [&](const std::string &text) { return core::electronics::read_pin_list(circuit.model(), text).problem; };
    EXPECT_NE(problem(std::string(core::electronics::MOST_LIST_BYTES + 1, 'x')), "");
    std::string many;
    for (std::size_t i = 0; i <= core::electronics::MOST_LIST_LINES; ++i)
        many += "a\n";
    EXPECT_NE(problem(many), "");
    EXPECT_NE(reason(circuit, "U1 D9 -> R1 1 " + std::string(core::electronics::LONGEST_LIST_LINE, 'x')), "");
    EXPECT_NE(reason(circuit, "U1 D9 -> R1 1 : " + std::string(200, 'n')), "") << "a net name has 64 letters at most";
    EXPECT_NE(reason(circuit, "U1 D\xFF\xFE -> R1 1"), "");
    for (const auto &line : linesOf(circuit, std::string("U1 D9 \x1b[31m\x01 -> R1 1\0x", 24)))
        for (const char letter : line.text + line.reason)
            EXPECT_GE(static_cast<unsigned char>(letter), 32);
    EXPECT_TRUE(linesOf(circuit, "").empty());
}

TEST(circuit_pin_list, a_thousand_lines_on_a_big_circuit) {
    Circuit circuit;
    for (int i = 0; i < 1200; ++i)
        circuit.act("add_electronic_part", R"({"library":"thing","prefix":"X","pins":[{"number":"1"},{"number":"2"}]})");
    std::string text;
    for (int i = 1; i <= 1000; ++i)
        text += "X" + std::to_string(i) + " 2 -> X" + std::to_string(i + 1) + " 1\n";
    const auto start = std::chrono::steady_clock::now();
    const auto lines = linesOf(circuit, text);
    const std::chrono::duration<double> took = std::chrono::steady_clock::now() - start;
    ASSERT_EQ(lines.size(), 1000u);
    for (const auto &line : lines)
        ASSERT_EQ(line.reason, "") << line.text;
    RecordProperty("seconds", std::to_string(took.count()));
    std::printf("1000 lines on 1200 parts: %.2f s\n", took.count());
}
