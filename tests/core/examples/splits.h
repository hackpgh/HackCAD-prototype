// Examples of the commands of the module splits (src/core/features/split_commands.cpp): the block split across its length
// with two pins and the split moved; then a two-part enclosure of the back half (shell, split at a height and lip as one
// group), a second lip on the front half of that split, and the first lip given a wider clearance.
#pragma once

#include "example.h"
#include "start.h"

namespace examples {

inline Set splits() {
    return {"splits",
            then(a_block(),
                 {{"add_split", R"({"part":"part-1","body":"extrude-1","plane":"right","offset":0,"pins":2})"},
                  {"edit_split", R"({"feature":"split-1","offset":"2 mm"})"},
                  {"add_enclosure", R"({"part":"part-1","body":"extrude-1","wall":2,"at":5})"},
                  {"add_lip", R"({"part":"part-1","split":"split-2","wall":2,"on":"front"})"},
                  {"edit_lip", R"({"feature":"lip-1","clearance":0.3})"}})};
}

} // namespace examples
