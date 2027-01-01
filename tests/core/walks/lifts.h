// The module assembly (src/core/assembly/), lift mechanisms: one mechanism in the place of another, and what it weighs.
#pragma once

#include "walk.h"

#include "core/json.h"
#include "core/library/part.h"

#include <algorithm>

namespace walks {

/** A part of the walk of the module assembly: from step 92, before those of interfaces.h, a mechanism is placed, exchanged,
    weighed and deleted. A change that waits may take one of these steps, so each is made again until the document shows it. */
inline std::optional<std::string> lifts(const Step &step) {
    if (step.number < 92 || step.number > 112)
        return std::nullopt;
    const auto file = [](const char *id) { return R"({"file":)" + json::write(json::Value{library::find_part(library::builtin_library(), id)->text}) + "}"; };
    const bool swapped = step.types.count("swap_mechanisms") > 0;
    const bool weighed = step.types.count("set_weight") > 0;
    const auto &all = step.model.instances;
    const auto found = std::ranges::find_if(all, [](const auto &one) { return one->name.starts_with("Lift-top mechanism"); });
    if (found == all.end()) {
        if (swapped && weighed)
            return std::nullopt;
        return commands::make("insert_instance", R"({"library":)" + file("lift-top-mechanism") + R"(,"at":[1,0,0,0,1,0,0,0,1,0,-900,0]})");
    }
    const auto id = "\"" + (*found)->id + "\"";
    if (!swapped)
        return commands::make("swap_mechanisms", R"({"instances":[)" + id + R"(],"library":)" + file("lift-top-mechanism-light") + "}");
    if (!weighed)
        return commands::make("set_weight", R"({"part":")" + (*found)->source + R"(","kg":1.5})");
    return commands::make("delete_instances", R"({"instances":[)" + id + "]}");
}

} // namespace walks
