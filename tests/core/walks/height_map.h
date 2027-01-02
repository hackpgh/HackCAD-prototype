// The changes of the module height_map in the random walk: once each, for the first setup there is, late in it and each in the place of
// a change that no later one needs.
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"

#include "../examples/height_map.h"
#include "walk.h"

#include <optional>
#include <string>

namespace walks {

inline Walk height_map() {
    Walk walk{.module = "height_map", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.waiting.emplace_back([](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (step.number <= 505 || step.types.count("load_heights") || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        for (const auto &job : step.model.jobs)
            if (job->machine.id == "shapeoko-3-xl" && !job->setups.empty()) {
                const auto setup = R"({"setup":")" + job->setups.front().id + R"(",)";
                if (!step.types.count("change_height_map"))
                    return commands::make("change_height_map", setup + R"("on":true,"columns":2,"rows":2,"clear":true})");
                if (!step.types.count("set_heights"))
                    return commands::make("set_heights", setup + R"("points":[{"point":2,"z":0.1}],)" + examples::measured_place() + "}");
                if (job->setups.front().height_map.columns != 2)
                    return std::nullopt; // undone
                return commands::make("load_heights", setup + R"("text":"20 20 0.05\n90 20 0\n20 60 -0.02\n90 60 0.1\n",)" + examples::measured_place() + "}");
            }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
