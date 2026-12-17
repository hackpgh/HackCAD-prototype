// The changes of the module history in the random walk: a part rolled back, a step switched off and on again, a step moved before
// the one in front of it, and the part rolled to the end again.
#pragma once

#include "core/history/history.h"
#include "core/json.h"
#include "core/model.h"

#include "walk.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk history() {
    Walk walk{.module = "history", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    // In the last steps of the walk, after step 496, each change in turn, in the place of a command of a type that came before; as in
    // the walks of attach and extrude, this leaves the random draws as they were. Earlier, a part rolled back or reordered changes
    // which feature later draws pick, and with it which changes of other modules the walk makes: the sketch module makes some of
    // its changes once only, the last at step 496.
    const auto done = std::make_shared<int>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 5 || step.number <= 496 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &part : step.model.parts) {
            const auto &features = part->features;
            const std::string arg = R"({"part":")" + part->id + "\"";
            if (*done == 0 && features.size() >= 3) {
                *done = 1;
                return commands::make("roll_back", arg + R"(,"at":")" + features[1]->id + "\"}");
            }
            if ((*done == 1 || *done == 2) && part->marker) {
                const bool off = *done == 1;
                *done += 1;
                return commands::make("suppress_steps", R"({"features":[")" + features.front()->id + R"("],"suppressed":)" +
                                                            (off ? "true}" : "false}"));
            }
            if (*done == 3 && part->marker) {
                const auto needs = core::history::needs_of(step.model, *part);
                for (std::size_t i = 0; i + 1 < features.size(); ++i) {
                    const auto &list = needs.at(features[i + 1]->id);
                    if (std::none_of(list.begin(), list.end(), [&](const auto &need) { return need.id == features[i]->id; })) {
                        *done = 4;
                        return commands::make("move_steps", R"({"features":[")" + features[i + 1]->id + R"("],"before":")" +
                                                                features[i]->id + "\"}");
                    }
                }
            }
            if (*done == 4 && part->marker) {
                *done = 5;
                return commands::make("roll_back", arg + R"(,"at":"end"})");
            }
        }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
