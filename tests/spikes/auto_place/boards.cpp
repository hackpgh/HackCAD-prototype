#include "spikes/auto_place/boards.h"

#include "core/breadboard_circuits.h"
#include "core/commands.h"
#include "core/document.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/electronics/promote.h"
#include "core/files.h"
#include "core/json.h"
#include "core/night_light.h"
#include "core/refusal.h"
#include "spikes/auto_place/measure.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "../../core/commands.h"

namespace auto_place {
namespace {

using breadboard_circuits::Dice;
using core::electronics::Layout;
using core::electronics::Netlist;

core::Model run(core::Model model, const std::vector<std::string> &commands) {
    core::Document document(std::move(model), core::builtin_commands());
    for (const auto &command : commands) {
        const auto done = document.execute(command);
        if (const auto *refused = std::get_if<core::Refusal>(&done))
            throw std::runtime_error(refused->reason);
    }
    return *document.snapshot();
}

core::electronics::Promotion promotion(const core::Model &model, const std::string &more) {
    auto made = core::electronics::promote(model, *json::parse(R"({"layout":"layout-1","type":"milled","copper":1)" + more + "}"));
    if (!made.problem.empty())
        throw std::runtime_error(made.problem);
    return made;
}

Board board_of(const std::string &name, core::Model model, const std::vector<std::string> &fixed) {
    auto bench = bench_of(model, fixed);
    return {.name = name, .model = std::move(model), .bench = std::move(bench)};
}

// Puts a free part where its rectangle has 1 mm to those of the others and is nearest the middle, in steps of 1 mm.
void put_near_middle(Bench &bench, std::size_t free, const std::vector<std::size_t> &others) {
    const auto &part = bench.items[free].turns[0];
    const auto fits = [&](Point2 at) {
        return std::ranges::all_of(others, [&](std::size_t i) {
            const auto &other = bench.items[i].turns[std::size_t(bench.start[i].turn)];
            const auto there = bench.start[i].at;
            return at.x + part.low.x >= there.x + other.high.x + 1 || at.x + part.high.x <= there.x + other.low.x - 1 ||
                   at.y + part.low.y >= there.y + other.high.y + 1 || at.y + part.high.y <= there.y + other.low.y - 1;
        });
    };
    const int x = int((bench.width / 2) - EDGE), y = int((bench.height / 2) - EDGE);
    int nearest = -1;
    for (int up = -y; up <= y; ++up)
        for (int across = -x; across <= x; ++across) {
            const Point2 at{double(across), double(up)};
            const bool on = at.x + part.low.x >= -x && at.x + part.high.x <= x && at.y + part.low.y >= -y && at.y + part.high.y <= y;
            const int away = (across * across) + (up * up);
            if (on && (nearest < 0 || away < nearest) && fits(at)) {
                nearest = away;
                bench.start[free] = {at, 0};
            }
        }
    if (nearest < 0)
        throw std::runtime_error("no room for " + bench.items[free].part);
}

// The board template with some parts and pins left out.
Board controller(const std::string &name, const std::vector<std::string> &without, const std::vector<std::string> &unwired) {
    auto model = run({}, {commands::make("insert_board_template", R"({"template":"game-controller"})")});
    auto netlist = *model.netlist;
    auto layout = *model.layouts.back();
    layout.board.traces.clear();
    layout.board.vias.clear();
    std::vector<std::string> fixed;
    for (const auto &part : std::vector(netlist.parts)) {
        if (std::ranges::find(without, part.value) != without.end()) {
            std::erase_if(layout.placements, [&](const auto &one) { return one.part == part.designator; });
            core::electronics::erase_part(netlist, part.designator);
        } else if (part.library == "tactile-button" || part.library == "analog-stick")
            fixed.push_back(part.designator);
        for (auto &net : netlist.nets)
            std::erase_if(net.pins, [&](const std::string &pin) {
                return core::electronics::designator_of(pin) == part.designator &&
                       std::ranges::find(unwired, std::string(core::electronics::number_of_pin(pin))) != unwired.end();
            });
    }
    std::erase_if(netlist.nets, [](const auto &net) { return net.pins.size() < 2; });
    model.netlist = std::make_shared<const Netlist>(std::move(netlist));
    model.layouts.back() = std::make_shared<const Layout>(std::move(layout));
    auto board = board_of(name, std::move(model), fixed);
    std::vector<std::size_t> there;
    for (std::size_t i = 0; i < board.bench.items.size(); ++i)
        if (board.bench.items[i].fixed)
            there.push_back(i);
    for (std::size_t i = 0; i < board.bench.items.size(); ++i)
        if (!board.bench.items[i].fixed) {
            put_near_middle(board.bench, i, there);
            there.push_back(i);
        }
    board.model = moved_to(board.model, board.bench, board.bench.start);
    return board;
}

// What the made circuits take from a controller: its pins for supply and ground, for lights and buttons, and for voltages.
struct Brain {
    std::string library, supply, ground;
    std::vector<std::string> digital, analog;
    std::string sda, scl;
};

Netlist circuit(std::uint64_t number) {
    static const std::vector<Brain> BRAINS = {
        {"arduino-nano", "5V", "GND1", {"D2", "D3", "D4", "D5", "D6", "D7", "D8", "D9", "D10"}, {"A0", "A1", "A2"}, "A4", "A5"},
        {"raspberry-pi-pico", "36", "38", {"4", "5", "9", "14", "17", "20", "22", "25", "29"}, {"31", "32", "34"}, "1", "2"},
        {"esp32-c3-supermini", "3V3", "GND", {"GPIO5", "GPIO6", "GPIO7", "GPIO10", "GPIO20", "GPIO21"}, {"GPIO0", "GPIO1", "GPIO3"}, "GPIO8", "GPIO9"}};
    Dice dice(number);
    const auto &brain = BRAINS[dice.below(BRAINS.size())];
    auto digital = brain.digital;
    for (std::size_t at = digital.size(); at > 1; --at)
        std::swap(digital[at - 1], digital[dice.below(at)]);
    Netlist netlist;
    std::map<std::string, int> numbers;
    const auto add = [&](const std::string &library) {
        auto part = breadboard_circuits::part_of(library, "");
        part.designator = part.prefix + std::to_string(++numbers[part.prefix]);
        netlist.parts.push_back(part);
        return part.designator;
    };
    std::vector<std::string> supply{add(brain.library) + "." + brain.supply}, ground{"U1." + brain.ground};
    std::vector<std::vector<std::string>> signals;
    const auto digital_pin = [&] {
        auto pin = "U1." + digital.back();
        digital.pop_back();
        return pin;
    };
    for (std::size_t lights = 1 + dice.below(3); lights > 0; --lights) {
        const auto resistor = add("resistor"), led = add("led-red");
        signals.push_back({digital_pin(), resistor + ".1"});
        signals.push_back({resistor + ".2", led + ".1"});
        ground.push_back(led + ".2");
    }
    for (std::size_t buttons = 1 + dice.below(3); buttons > 0; --buttons) {
        const auto button = add("tactile-button");
        signals.push_back({digital_pin(), button + ".1"});
        ground.push_back(button + ".2");
    }
    for (std::size_t sensor = 0, sensors = dice.below(3); sensor < sensors; ++sensor) {
        const auto light = add("photoresistor"), resistor = add("resistor");
        supply.push_back(light + ".1");
        signals.push_back({"U1." + brain.analog[sensor], light + ".2", resistor + ".1"});
        ground.push_back(resistor + ".2");
    }
    if (dice.below(2) == 0) {
        const auto plug = add("jst-ph-2");
        supply.push_back(plug + ".1");
        ground.push_back(plug + ".2");
    }
    if (dice.below(3) == 0) {
        const auto adc = add("ads1115-adc");
        supply.push_back(adc + ".VIN");
        ground.push_back(adc + ".GND1");
        signals.push_back({"U1." + brain.sda, adc + ".SDA"});
        signals.push_back({"U1." + brain.scl, adc + ".SCL"});
    }
    if (supply.size() > 1)
        breadboard_circuits::net(netlist, "supply", "supply", supply);
    breadboard_circuits::net(netlist, "GND", "ground", ground);
    for (const auto &signal : signals)
        breadboard_circuits::net(netlist, "", "signal", signal);
    return netlist;
}

} // namespace

Board night_light() {
    auto circuit = ::night_light::circuit();
    circuit.insert(circuit.begin(), commands::make("add_layout", R"({"type":"breadboard-half"})"));
    auto wired = core::from_json(::night_light::wired(run({}, circuit)));
    if (const auto *refused = std::get_if<core::Refusal>(&wired))
        throw std::runtime_error(refused->reason);
    return board_of("night light", promotion(std::get<core::Model>(wired), R"(,"width":70,"height":50)").result.model, {});
}

Board handheld() { return controller("handheld", {"X", "Y", "Select", "Start"}, {"ADDR"}); }

Board whole_handheld() { return controller("handheld, 31 connections", {}, {}); }

Board made(std::uint64_t number) {
    const auto model = run(breadboard_circuits::model_of(circuit(number)), {commands::make("show_as_breadboard", "{}")});
    const auto least = promotion(model, "").least.value();
    const auto size = R"(,"width":)" + std::to_string(least.first + 10) + R"(,"height":)" + std::to_string(least.second + 10);
    return board_of("made " + std::to_string(number), promotion(model, size).result.model, {});
}

} // namespace auto_place
