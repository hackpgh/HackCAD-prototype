// The changes of the module extrude in the random walk: new blocks, and a new distance for one.
#pragma once

#include "walk.h"

#include <cstddef>
#include <optional>
#include <string>

namespace walks {

inline Walk extrude() {
    Walk walk{.module = "extrude", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto add = [](const Step &step, const Part &part) -> std::optional<std::string> {
        return commands::extrude(part.part.id, 1 + 0.1 * static_cast<double>(step.below(1000)), 7, 3);
    };
    walk.places = {{.place = 2, .part = add, .feature = {}}, {.place = 3, .part = add, .feature = {}}};
    walk.own["extrude"] = [](const Step &step, const Part &, const core::Feature &feature) -> std::optional<std::string> {
        return commands::distance(feature.id, 1 + 0.001 * static_cast<double>(step.below(100000)));
    };
    return walk;
}

} // namespace walks
