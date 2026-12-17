// The changes of the module project in the random walk: parts, their names, planes, features as such, the type and the units.
#pragma once

#include "walk.h"

#include <cstddef>
#include <optional>
#include <string>
#include <utility>

namespace walks {

inline Walk project() {
    Walk walk{.module = "project", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto part_change = [](std::size_t place, PartChange change) { return Place{.place = place, .part = std::move(change), .feature = {}}; };
    const auto feature_change = [](std::size_t place, FeatureChange change) {
        return Place{.place = place, .part = {}, .feature = std::move(change)};
    };
    const auto own_change = [](std::size_t place) { return Place{.place = place, .part = {}, .feature = {}}; };
    const auto rename = [](const Step &, const Part &part, const core::Feature &feature) -> std::optional<std::string> {
        const std::string feature_arg = R"({"feature":")" + feature.id + "\"";
        return commands::make("rename_feature", feature_arg + part.name_arg);
    };
    walk.places = {
        part_change(0, [](const Step &, const Part &part) -> std::optional<std::string> { return commands::make("delete_part", part.arg + "}"); }),
        part_change(1, [](const Step &, const Part &part) -> std::optional<std::string> { return commands::make("rename_part", part.arg + part.name_arg); }),
        own_change(4),
        feature_change(5, [](const Step &, const Part &, const core::Feature &feature) -> std::optional<std::string> {
            const std::string feature_arg = R"({"feature":")" + feature.id + "\"";
            return commands::make("delete_feature", feature_arg + "}");
        }),
        feature_change(6, rename),
        own_change(7),
        own_change(8),
        part_change(9, [](const Step &, const Part &part) -> std::optional<std::string> {
            return commands::make("add_plane", part.arg + R"(,"base":"right","offset":)" + part.length + "}");
        }),
        part_change(10, [](const Step &step, const Part &) -> std::optional<std::string> {
            return commands::make("set_units", step.below(2) ? R"({"units":"mm"})" : R"({"units":"in_fractions"})");
        }),
        part_change(11, [](const Step &step, const Part &) -> std::optional<std::string> {
            return commands::make("set_type", step.below(2) ? R"({"type":"woodworking","basedOn":"woodworking","toolSets":[]})"
                                                            : R"({"type":"print3d","basedOn":"print3d","toolSets":["motion"]})");
        }),
    };
    walk.own["plane"] = rename;
    return walk;
}

} // namespace walks
