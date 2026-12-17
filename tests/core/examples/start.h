// What the examples of most modules start from: a part with a block, and a sketch in it.
#pragma once

#include "example.h"

#include <vector>

namespace examples {

/** A part `part-1` with a block `extrude-1`: `create_part` of the module project, `add_extrude` of the module extrude. */
inline std::vector<Example> a_block() {
    return {{"create_part", R"({"name":"Box"})"}, {"add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})"}};
}

/** The same with a sketch `sketch-1` that has a point `point-1`: `add_sketch` of the module attach. */
inline std::vector<Example> a_sketch() {
    return then(a_block(),
                {{"add_sketch", R"({"part":"part-1","entities":[{"id":"point-1","kind":"point","position":[0,0]}],"constraints":[]})"}});
}

} // namespace examples
