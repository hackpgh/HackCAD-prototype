// The presets of the pin map (R-ELEC-032 C3 to C5): that no preset can bring two parts to one pin or one to a pin that cannot do it,
// for every controller it is for, and what applying one changes.
#include "core/electronics/pins.h"
#include "core/electronics/pin_assign.h"
#include "core/electronics/presets.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "circuit_work.h"

namespace {

using circuit_work::Array;
using circuit_work::Circuit;
using circuit_work::list_of;
using circuit_work::text_of;
using core::electronics::Preset;

const library::Electronic &electronic(const std::string &id) { return *library_work::builtin(id).electronic; }

bool has(const library::Electronic &part, const std::string &number) {
    return std::ranges::find(part.pins, number, &core::electronics::Pin::number) != part.pins.end();
}

library::PinFacts facts_of(const library::Electronic &part, const std::string &number) {
    const auto *facts = part.facts_of(number);
    return facts ? *facts : library::PinFacts{};
}

/** `<key>.<number>` of a preset: the library parts it can be of, and the number. */
struct Pinned {
    std::vector<std::string> library;
    std::string number;
};
Pinned pinned(const Preset &preset, const std::string &pin) {
    const auto dot = pin.find('.');
    const auto part = std::ranges::find(preset.parts, pin.substr(0, dot), &core::electronics::PresetPart::key);
    if (part == preset.parts.end())
        throw std::runtime_error(preset.id + " has no part for " + pin);
    return {preset.kinds.at(part->kind).library, pin.substr(dot + 1)};
}

void stepper_parts(Circuit &circuit, int drivers) {
    circuit.insert("esp32-devkitc-v4");
    for (int i = 0; i < drivers; ++i)
        circuit.insert("tmc2209-driver", 60 + 30 * i);
    for (int i = 0; i < 2; ++i)
        circuit.insert("stepper-motor-nema-17", 200 + 60 * i);
}

} // namespace

TEST(circuit_presets, free_of_conflicts_on_every_controller) {
    std::set<std::string> ids;
    ASSERT_GE(core::electronics::presets().size(), 2u);
    for (const auto &preset : core::electronics::presets()) {
        ids.insert(preset.id);
        std::vector<std::string> all = preset.power;
        all.insert(all.end(), preset.ground.begin(), preset.ground.end());
        for (const auto &net : preset.nets)
            all.insert(all.end(), net.pins.begin(), net.pins.end());
        for (const auto &signal : preset.signals)
            all.push_back(signal.pin);
        EXPECT_EQ(std::set<std::string>(all.begin(), all.end()).size(), all.size()) << preset.id << " names a pin of a part twice";
        for (const auto &pin : all) {
            const auto [library, number] = pinned(preset, pin);
            for (const auto &one : library)
                EXPECT_TRUE(has(electronic(one), number)) << preset.id << ": " << one << " has no pin " << number;
        }
        EXPECT_FALSE(preset.controllers.empty());
        for (const auto &[controller, pins] : preset.controllers) {
            const auto &board = electronic(controller);
            ASSERT_TRUE(board.is_controller()) << controller;
            std::set<std::string> used;
            bool adc = false;
            for (const auto &signal : preset.signals) {
                SCOPED_TRACE(preset.id + " on " + controller + ", " + signal.id());
                const auto [library, number] = pinned(preset, signal.pin);
                const auto found = pins.find(signal.id());
                if (found == pins.end()) {
                    adc = true;
                    for (const auto &one : library)
                        EXPECT_EQ(facts_of(electronic(one), number).needs, "analog") << "only an analog part may go to an added ADC";
                    continue;
                }
                EXPECT_TRUE(used.insert(found->second).second) << found->second << " is used twice";
                ASSERT_TRUE(has(board, found->second)) << found->second;
                const auto facts = facts_of(board, found->second);
                EXPECT_EQ(facts.reserved, "") << found->second;
                // The one note that does not matter to a signal that is on or off.
                const bool digital = std::ranges::none_of(library, [&](const auto &one) { return facts_of(electronic(one), number).needs == "analog"; });
                if (!digital || facts.note != "no analog input while Wi-Fi is on")
                    EXPECT_EQ(facts.note, "") << found->second << " has a duty of its own, such as at the start";
                for (const auto &one : library) {
                    const auto needs = facts_of(electronic(one), number).needs;
                    EXPECT_FALSE(needs.empty()) << one << " " << number;
                    EXPECT_TRUE(facts.can_do(needs)) << found->second << " cannot do " << needs;
                }
            }
            if (adc) { // its two wires need pins of their own
                const auto free = [&](const char *ability) {
                    return std::ranges::any_of(board.pins, [&](const auto &pin) { return facts_of(board, pin.number).can_do(ability) && !used.contains(pin.number); });
                };
                EXPECT_TRUE(free("sda") && free("scl")) << preset.id << " on " << controller;
            }
            for (const auto &[name, number] : pins)
                EXPECT_TRUE(std::ranges::any_of(preset.signals, [&](const auto &signal) { return signal.id() == name; })) << controller << " has a pin for " << name;
        }
    }
    EXPECT_TRUE(ids.contains("stepper-2-axis") && ids.contains("emulator-controls"));
}

// The same on a circuit: each preset on each controller, with every signal on the pin that its file names.
TEST(circuit_presets, each_goes_on_each_controller) {
    for (const auto &preset : core::electronics::presets())
        for (const auto &[controller, pins] : preset.controllers) {
            SCOPED_TRACE(preset.id + " on " + controller);
            Circuit circuit;
            circuit.insert(controller);
            for (const auto &part : preset.parts)
                circuit.insert(preset.kinds.at(part.kind).library.front(), 100);
            circuit.act("apply_preset", Circuit::preset(preset.id));
            for (const auto &[name, number] : pins)
                EXPECT_NE(circuit.with("U1." + number), "") << name;
            for (const auto &row : list_of(circuit.read("pin_map"), "rows"))
                EXPECT_EQ(text_of(row, "problem"), "") << text_of(row, "pin");
            EXPECT_EQ(text_of(circuit.read("pin_map"), "header_problem"), "");
        }
}

// R-ELEC-032 TC-1
TEST(circuit_presets, two_axes) {
    Circuit circuit;
    stepper_parts(circuit, 2);
    circuit.insert("relay-module", 400);
    circuit.wire("U1.GPIO4", "K1.IN");
    const auto parts = circuit.netlist().parts;
    std::vector<std::string> drivers, motors;
    for (const auto &part : parts) {
        if (part.library == "tmc2209-driver")
            drivers.push_back(part.designator);
        if (part.library == "stepper-motor-nema-17")
            motors.push_back(part.designator);
    }
    ASSERT_EQ(drivers.size(), 2u);
    const auto before = json::write(core::to_json(circuit.model()));
    circuit.act("apply_preset", Circuit::preset("stepper-2-axis"));
    for (std::size_t i = 0; i < 2; ++i) {
        for (const auto *pin : {".STEP", ".DIR", ".EN"})
            EXPECT_EQ(circuit.with(drivers[i] + pin).rfind("U1.GPIO", 0), 0u) << drivers[i] << pin << ": " << circuit.with(drivers[i] + pin);
        EXPECT_NE((" " + circuit.with(drivers[i] + ".VIO")).find(" U1.3V3"), std::string::npos) << circuit.with(drivers[i] + ".VIO");
        EXPECT_NE((" " + circuit.with(drivers[i] + ".GND1")).find(" U1.GND"), std::string::npos) << circuit.with(drivers[i] + ".GND1");
        for (const auto &[coil, end] : std::map<std::string, std::string>{{".OA1", ".A1"}, {".OA2", ".A2"}, {".OB1", ".B1"}, {".OB2", ".B2"}})
            EXPECT_EQ(circuit.with(drivers[i] + coil), motors[i] + end);
    }
    EXPECT_EQ(circuit.with("K1.IN"), "U1.GPIO4");
    ASSERT_TRUE(circuit.undo());
    EXPECT_EQ(json::write(core::to_json(circuit.model())), before);
}

TEST(circuit_presets, a_missing_part_is_named_and_nothing_changes) {
    Circuit circuit;
    stepper_parts(circuit, 1);
    const auto before = json::write(core::to_json(circuit.model()));
    EXPECT_EQ(circuit.refused("apply_preset", Circuit::preset("stepper-2-axis")), "This preset needs 2 stepper drivers. The project has 1.");
    EXPECT_EQ(json::write(core::to_json(circuit.model())), before);
    for (const auto &one : list_of(circuit.read("presets", R"({"controller":"U1"})"), "presets"))
        if (text_of(one, "id") == "stepper-2-axis") {
            ASSERT_EQ(one.member("missing")->as<Array>()->size(), 1u);
            EXPECT_EQ(text_of(one.member("missing")->as<Array>()->front(), "library"), "tmc2209-driver");
        }
}

TEST(circuit_presets, a_pin_in_use_is_left_and_another_taken) {
    Circuit circuit;
    stepper_parts(circuit, 2);
    circuit.insert("led-red", 400);
    circuit.assign("D1.1", "U1.GPIO18");
    const auto said = circuit.notices("apply_preset", Circuit::preset("stepper-2-axis"));
    EXPECT_TRUE(std::ranges::any_of(said, [](const std::string &one) { return one.find("because GPIO 18 is in use") != std::string::npos; }));
    circuit.act("apply_preset", Circuit::preset("stepper-2-axis"));
    EXPECT_EQ(circuit.with("U1.GPIO18"), "D1.1");
    EXPECT_NE(circuit.refused("apply_preset", Circuit::preset("stepper-2-axis")).find("connected already"), std::string::npos);
}
