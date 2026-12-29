// The commands that make the plate of R-MACH-006 and R-DRW-010: 60 x 60 x 20 with a bore of 22 through its middle and four round
// bosses of 10 on its top. The tests of the window use them too.
#pragma once

#include "commands.h"
#include "drawing_parts.h"

#include <string>
#include <vector>

namespace marked {

inline const std::string TOP = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";

/** A block of `width` x 60 x 20 with a bore of 22 through (30, 30). */
inline std::vector<std::string> plate_with_bore(double width = 60) {
    return {commands::part("Plate"), commands::extrude("part-1", width, 60, 20),
            commands::make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":22,"through":true,"face":)" + TOP +
                                           R"(,"positions":[{"x":30,"y":30}]})")};
}

/** The bosses are the steps extrude-2 to extrude-5, 5 high. */
inline std::vector<std::string> plate_with_bosses() {
    auto all = plate_with_bore();
    int number = 1;
    for (const double x : {8.0, 52.0})
        for (const double y : {8.0, 52.0}) {
            const auto sketch = "sketch-" + std::to_string(number++);
            all.push_back(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":20},"entities":[)" + drawings::circle("circle-1", x, y, 5) + R"(],"constraints":[]})"));
            all.push_back(commands::make("add_extrude", R"({"part":"part-1","sketch":")" + sketch + R"(","regions":["circle-1"],"operation":"join","body":"extrude-1","distance":5})"));
        }
    return all;
}

} // namespace marked
