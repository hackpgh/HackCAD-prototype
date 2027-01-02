// The changes of the module carving in the random walk: a small relief and a change of it, late in it and each in the place of a change
// that no later one needs.
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"

#include "../examples/carving.h"
#include "walk.h"

#include <optional>
#include <string>

namespace walks {

inline Walk carving() {
    Walk walk{.module = "carving", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.waiting.emplace_back([](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (step.number <= 400 || step.model.parts.empty() || step.types.count("edit_carved_relief") || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features)
                if (feature->type == "carved_relief")
                    return commands::make("edit_carved_relief", R"({"feature":")" + feature->id + R"(","depth":4,"high":"black"})");
        // Not there yet, or undone.
        return commands::make("add_carved_relief", R"({"part":")" + step.model.parts.front()->id + R"(","width":30,"depth":3,)" + examples::small_ramp() + "}");
    });
    return walk;
}

} // namespace walks
