// The module plans (src/core/plans/): what a member chose for the printed plans.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set plans() {
    return {"plans", then(a_block(), {{"set_plan_set", R"({"paper":"Tabloid","order":["cut_list","overall"],"leftOut":["exploded"]})"}})};
}

} // namespace examples
