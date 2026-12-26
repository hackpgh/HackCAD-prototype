// The changes of the module library in the random walk: after step 470 the shape of a nut goes into a sketch, as lines and as a
// reference. After step 493, past the variants, so that no change of another module comes to need it, the disc magnet goes into the
// first part as a part of its own, is updated to a newer version, is moved, and is made a reference and a footprint in turn. Each
// comes in the place of a change of a type the walk has made already.
#pragma once

#include "core/json.h"

#include "../examples/library.h"
#include "walk.h"

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk library() {
    Walk walk{.module = "library", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        static constexpr std::array<const char *, 3> EDITS = {R"("at":[1,0,0,0,1,0,0,0,1,5,5,20]})", R"("as":"reference"})",
                                                              R"("as":"footprint"})"};
        if (*done > EDITS.size() + 1 || step.number <= 493 || step.model.parts.empty() ||
            !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        if (*done == 0) {
            ++*done;
            const auto &part = *step.model.parts.front();
            return commands::make("insert_part", examples::inserted("disc-magnet", R"("as":"part","into":")" + part.id + "\""));
        }
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features)
                if (feature->type == "library_part") {
                    if (++*done == 2) // before the history's changes, which come last and take the place of others
                        return commands::make("update_part", examples::newer("disc-magnet"));
                    return commands::make("edit_part", R"({"feature":")" + feature->id + "\"," + EDITS[*done - 3]);
                }
        return std::nullopt;
    });
    const auto shapes = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([shapes](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        static constexpr std::array<const char *, 2> COMMANDS = {"add_part_shape", "show_part_shape"};
        if (*shapes == COMMANDS.size() || step.number <= 470 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features)
                if (feature->type == "sketch")
                    return commands::make(COMMANDS[(*shapes)++], examples::inserted("hex-nut-metric", R"("side":"top","position":[300,300],"feature":")" +
                                                                                                         feature->id + "\""));
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
