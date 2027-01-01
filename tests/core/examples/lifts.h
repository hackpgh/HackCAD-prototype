// The module assembly (src/core/assembly/): a lift mechanism that another takes the place of, and what a part weighs.
#pragma once

#include "example.h"

#include "core/json.h"
#include "core/library/part.h"

#include <string>
#include <vector>

namespace examples {

/** Goes on after the other examples of the module; the number is the first free one of the placed parts. */
inline std::vector<Example> lifts(int place) {
    const auto shelf = [](const char *id) { return R"({"file":)" + json::write(json::Value{library::find_part(library::builtin_library(), id)->text}) + "}"; };
    return {{"set_weight", R"({"part":"part-1","density":680})"},
            {"insert_instance", R"({"library":)" + shelf("lift-top-mechanism") + R"(,"at":[1,0,0,0,1,0,0,0,1,0,-900,0]})"},
            {"swap_mechanisms", R"({"instances":["inst-)" + std::to_string(place) + R"("],"library":)" + shelf("lift-top-mechanism-light") + "}"}};
}

} // namespace examples
