// The changes of the module electronics in the random walk: after step 320 a breadboard, two parts, a net, a pin added to it, a
// connection and a part deleted, each in the place of a change of a type the walk has made already, so the rest of the walk stays.
// It leaves the changes of the module drawing, which wait as well, in their place.
#pragma once

#include "core/json.h"
#include "core/modules.h"

#include "walk.h"

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace walks {

/** Whether a command type is one of a module whose changes wait for their turn, which another must not take the place of. */
inline bool waits(const std::string &type) {
    for (const auto &module : core::modules())
        if (std::string_view(module.name) == "drawing" || std::string_view(module.name) == "electronics")
            for (const auto &command : module.commands)
                if (command.name == type)
                    return true;
    return false;
}

inline Walk electronics() {
    Walk walk{.module = "electronics", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        static const std::array<std::pair<const char *, const char *>, 7> plan{{
            {"add_layout", R"({"type":"stripboard","columns":24,"rows":10})"},
            {"add_electronic_part", R"({"library":"resistor","prefix":"R","value":"10 kΩ","pins":[{"number":"1"},{"number":"2"}]})"},
            {"add_electronic_part", R"({"library":"button","prefix":"S","pins":[{"number":"1"},{"number":"2"}]})"},
            {"add_net", R"({"name":"GND","role":"ground","pins":["R1.2"]})"},
            {"add_to_net", nullptr},
            {"connect_pins", R"({"from":"R1.1","to":"S1.1"})"},
            {"delete_electronic_part", R"({"part":"S1"})"},
        }};
        const auto replaced = *json::parse(chosen)->member("type")->as<std::string>();
        if (*done == plan.size() || step.number <= 320 || !step.types.count(replaced) || waits(replaced))
            return std::nullopt;
        const auto &[type, args] = plan[(*done)++];
        if (args)
            return commands::make(type, args);
        return commands::make(type, R"({"net":")" + step.model.netlist->nets.back().id + R"(","pin":"S1.2"})");
    });
    return walk;
}

} // namespace walks
