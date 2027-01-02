// Circuits for the tests of the breadboards that HackCAD makes: from a list of library parts and nets, or at random from a number.
#pragma once

#include "core/electronics/netlist.h"
#include "core/library/electronic.h"
#include "core/library/part.h"
#include "core/model.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace breadboard_circuits {

using core::electronics::Netlist;

inline core::electronics::Part part_of(const std::string &library, const std::string &designator) {
    const auto *found = library::find_part(library::builtin_library(), library);
    if (!found || !found->electronic)
        throw std::runtime_error("no part " + library);
    core::electronics::Part part;
    part.designator = designator;
    part.prefix = found->electronic->prefix;
    part.library = library;
    for (const auto &pin : found->electronic->pins)
        part.pins.push_back({.number = pin.number, .name = pin.name, .role = pin.role});
    return part;
}

inline std::string net(Netlist &netlist, const std::string &name, const std::string &role, std::vector<std::string> pins) {
    const auto id = "net-" + std::to_string(netlist.nets.size() + 1);
    netlist.nets.push_back({.id = id, .name = name, .role = role, .pins = std::move(pins)});
    return id;
}

inline core::Model model_of(Netlist netlist) {
    core::Model model;
    netlist.id = "netlist-1";
    model.netlist = std::make_shared<const Netlist>(std::move(netlist));
    return model;
}

// The same numbers on every computer, which those of the standard library are not.
class Dice {
public:
    explicit Dice(std::uint64_t seed) : m_state(seed * 2654435761U + 12345U) {}
    std::size_t below(std::size_t limit) {
        m_state = (m_state * 6364136223846793005ULL) + 1442695040888963407ULL;
        return std::size_t((m_state >> 33U) % limit);
    }

private:
    std::uint64_t m_state;
};

// Some controllers and many small parts, with all kinds of nets: pins are drawn and given to a supply, a ground or a signal.
inline Netlist at_random(std::uint64_t seed, std::size_t parts) {
    Dice dice(seed);
    Netlist netlist;
    const std::vector<std::string> large{"arduino-nano", "a4988-driver", "drv8833-driver", "esp32-c3-supermini", "raspberry-pi-pico", "ads1115-adc"};
    const std::vector<std::string> little{"resistor", "resistor", "resistor", "led-red", "tactile-button", "photoresistor", "jst-ph-2"};
    std::vector<std::string> pins;
    for (std::size_t at = 0; at < parts; ++at) {
        const auto &from = at % 8 == 0 ? large : little;
        auto part = part_of(from[dice.below(from.size())], "P" + std::to_string(at + 1));
        part.prefix = "P";
        for (const auto &pin : part.pins)
            if (at % 8 != 0 || dice.below(3) == 0)
                pins.push_back(part.designator + "." + pin.number);
        netlist.parts.push_back(std::move(part));
    }
    for (std::size_t at = pins.size(); at > 1; --at)
        std::swap(pins[at - 1], pins[dice.below(at)]);
    const auto take = [&](std::size_t count) {
        std::vector<std::string> some;
        for (; count > 0 && !pins.empty(); --count) {
            some.push_back(pins.back());
            pins.pop_back();
        }
        return some;
    };
    net(netlist, "5V", "supply", take(1 + dice.below(parts)));
    net(netlist, "GND", "ground", take(1 + dice.below(parts)));
    if (dice.below(2) == 0)
        net(netlist, "3V3", "supply", take(1 + dice.below(4)));
    while (pins.size() > 3)
        net(netlist, "", "signal", take(2 + (dice.below(5) == 0 ? dice.below(6) : 0)));
    return netlist;
}

} // namespace breadboard_circuits
