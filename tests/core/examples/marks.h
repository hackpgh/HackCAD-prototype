// The module marks (src/core/marks/): faces of a block marked as machined and not again, and two datums.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set marks() {
    return {"marks", then(a_block(), {{"mark_machined", R"({"faces":[{"body":"extrude-1","face":1},{"body":"extrude-1","face":2}],"finish":1.6})"},
                                      {"mark_machined", R"({"marks":["face-mark-1"]})"},
                                      {"unmark_machined", R"({"marks":["face-mark-2"]})"},
                                      {"set_datum", R"({"face":{"body":"extrude-1","face":1}})"},
                                      {"set_datum", R"({"face":{"body":"extrude-1","face":3},"letter":"B"})"},
                                      {"remove_datum", R"({"mark":"face-mark-1"})"}})};
}

} // namespace examples
