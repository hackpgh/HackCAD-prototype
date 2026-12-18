// Examples of the commands of the module patterns (src/core/features/pattern_commands.cpp): the block repeated three times along
// x and then four, mirrored about the right plane and unlinked, joined with its mirror, and the mirror made an idler end, which
// is built only on a motor mount.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set patterns() {
    return {"patterns",
            then(a_block(),
                 {{"add_pattern", R"({"part":"part-1","body":"extrude-1","items":"body","kind":"linear","direction1":[1,0,0],)"
                                  R"("count1":3,"spacing1":50,"merge":true})"},
                  {"edit_pattern", R"({"feature":"pattern-1","count1":4})"},
                  {"add_mirror", R"({"part":"part-1","body":"extrude-1","plane":{"plane":"right","offset":0}})"},
                  {"edit_mirror", R"({"feature":"mirror-1","keepLinked":false})"},
                  {"add_combine", R"({"part":"part-1","body":"extrude-1","others":["mirror-1"],"keep":true})"},
                  {"edit_combine", R"({"feature":"combine-1","operation":"intersect"})"},
                  {"add_idler_end", R"({"part":"part-1","mirror":"mirror-1"})"},
                  {"edit_idler_end", R"({"feature":"idler_end-1","length":12})"}})};
}

} // namespace examples
