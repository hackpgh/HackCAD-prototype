// The night-light circuit, the standard test circuit of electronics (R-ELEC-001): its parts from a small test library, its six
// nets in their order, and its nine wires on a half breadboard (R-ELEC-002 TC-1), which the document is given directly, as the wire
// tool that draws them is not built yet.
#pragma once

#include "core/json.h"
#include "core/model.h"

#include <array>
#include <string>
#include <utility>
#include <vector>

#include "commands.h"

namespace night_light {

/** The commands that add a part of the test library: an Arduino Nano, resistors, a red LED, a button and a photoresistor. */
inline std::string arduino_nano() {
    return commands::make("add_electronic_part",
                          R"({"library":"arduino-nano","prefix":"U","value":"Arduino Nano","pins":[)"
                          R"({"number":"5V","name":"5V","role":"supply"},{"number":"GND1","name":"GND","role":"ground"},)"
                          R"({"number":"GND2","name":"GND","role":"ground"},{"number":"D2","name":"D2","role":"io"},)"
                          R"({"number":"D9","name":"D9","role":"io"},{"number":"A0","name":"A0","role":"analog"}],)"
                          R"("ratings":{"logic_voltage":5,"max_pin_current":0.04,"forward_voltage":null}})");
}
inline std::string resistor(const std::string &value) {
    return commands::make("add_electronic_part", R"({"library":"resistor","prefix":"R","value":")" + value +
                                                     R"(","pins":[{"number":"1"},{"number":"2"}],"ratings":{"inductive":false,"polarity":false}})");
}
inline std::string red_led() {
    return commands::make("add_electronic_part",
                          R"({"library":"led-red","prefix":"D","value":"red","pins":[{"number":"1","name":"anode","role":"anode"},)"
                          R"({"number":"2","name":"cathode","role":"cathode"}],)"
                          R"("ratings":{"forward_voltage":2.0,"forward_current":0.02,"polarity":true}})");
}
inline std::string button() {
    return commands::make("add_electronic_part",
                          R"({"library":"tactile-button","prefix":"S","value":"6 mm","pins":[{"number":"1"},{"number":"2"}]})");
}
inline std::string photoresistor() {
    return commands::make("add_electronic_part",
                          R"({"library":"photoresistor","prefix":"LDR","value":"GL5528","pins":[{"number":"1"},{"number":"2"}]})");
}

/** A net with a given name and role. */
inline std::string net(const std::string &name, const std::string &role, const std::string &pins) {
    return commands::make("add_net", R"({"name":")" + name + R"(","role":")" + role + R"(","pins":[)" + pins + "]}");
}

/** The parts, U1, R1, R2, D1, S1 and LDR1, then the nets 5V, D2, D9, LED_A, A0 and GND: 10 connections. */
inline std::vector<std::string> circuit() {
    return {arduino_nano(),
            resistor("220 Ω"),
            resistor("10 kΩ"),
            red_led(),
            button(),
            photoresistor(),
            net("5V", "supply", R"("U1.5V","LDR1.1")"),
            net("D2", "signal", R"("U1.D2","S1.1")"),
            net("D9", "signal", R"("U1.D9","R1.1")"),
            net("LED_A", "signal", R"("R1.2","D1.1")"),
            net("A0", "signal", R"("U1.A0","LDR1.2","R2.1")"),
            net("GND", "ground", R"("U1.GND1","U1.GND2","D1.2","S1.2","R2.2")")};
}

/** The document of a model with the parts placed on its first layout and the nine wires drawn on it. */
inline json::Value wired(const core::Model &model) {
    auto document = core::to_json(model);
    auto &layouts = std::get<json::Array>(std::get<json::Object>(document.content).at("layouts").content);
    auto &layout = std::get<json::Object>(layouts.front().content);
    const auto placed = [](const char *part, std::vector<std::pair<const char *, const char *>> holes) {
        json::Array list;
        for (const auto &[pin, hole] : holes)
            list.push_back({json::Object{{"pin", {std::string(pin)}}, {"hole", {std::string(hole)}}}});
        return json::Value{json::Object{{"part", {std::string(part)}}, {"holes", {std::move(list)}}, {"rotation", {0.0}}}};
    };
    layout["placements"] = {json::Array{
        placed("U1", {{"5V", "j4"}, {"GND1", "j5"}, {"GND2", "f5"}, {"D2", "f8"}, {"D9", "f15"}, {"A0", "j11"}}),
        placed("R1", {{"1", "c15"}, {"2", "c19"}}),
        placed("R2", {{"1", "c11"}, {"2", "c9"}}),
        placed("D1", {{"1", "b19"}, {"2", "b20"}}),
        placed("S1", {{"1", "d8"}, {"2", "d6"}}),
        placed("LDR1", {{"1", "e2"}, {"2", "e11"}})}};
    const std::array<std::array<const char *, 5>, 9> wires{{{"i4", "a2", "flat", "red", "net-1"},
                                                            {"g8", "e8", "flat", "yellow", "net-2"},
                                                            {"g15", "e15", "flat", "orange", "net-3"},
                                                            {"i11", "d11", "flat", "green", "net-5"},
                                                            {"i5", "-1", "flat", "black", "net-6"},
                                                            {"g5", "-5", "flat", "black", "net-6"},
                                                            {"a20", "-20", "flat", "black", "net-6"},
                                                            {"a6", "-6", "flat", "black", "net-6"},
                                                            {"a9", "-9", "flexible", "black", "net-6"}}};
    json::Array list;
    for (const auto &[from, to, style, colour, net] : wires)
        list.push_back({json::Object{{"from", {std::string(from)}},
                                     {"to", {std::string(to)}},
                                     {"bends", {json::Array{}}},
                                     {"style", {std::string(style)}},
                                     {"colour", {std::string(colour)}},
                                     {"net", {std::string(net)}}}});
    layout["wires"] = {std::move(list)};
    return document;
}

} // namespace night_light
