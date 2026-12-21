// The changes of the module exchange in the random walk: after step 250 a cube from an STL file comes in as a reference and is moved
// once, each in the place of a change of a type the walk has made already.
#pragma once

#include "core/json.h"

#include "../import_work.h"
#include "../mesh_text.h"
#include "walk.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>

namespace walks {

inline Walk exchange() {
    Walk walk{.module = "exchange", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<std::size_t>(0);
    walk.waiting.emplace_back([done](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 2 || step.number <= 250 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        if (*done == 0) {
            ++*done;
            return imports::command("cube.stl", mesh_text::binary_stl(10), "reference");
        }
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features)
                if (feature->type == "import") {
                    ++*done;
                    return commands::make("move_reference", imports::shifted(feature->id, 5, 0, 0));
                }
        return std::nullopt;
    });
    return walk;
}

} // namespace walks
