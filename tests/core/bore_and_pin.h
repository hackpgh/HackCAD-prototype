// What the tests of tolerances and fits work on, in the core and in the window.
#pragma once

#include "commands.h"
#include "drawing_parts.h"

#include <string>
#include <vector>

/**
 * A plate 60 x 40 x 22 with a bore of 22 through it, and a pin of 22, whose sketch also has a straight length of 22. The pin stands
 * `beside` to the right, 0 for in the plate.
 */
inline std::vector<std::string> bore_and_pin_commands(int beside = 0) {
    const std::string top = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
    const auto x = [beside](int at) { return std::to_string(at + beside); };
    return {commands::part("Plate"),
            commands::extrude("part-1", 60, 40, 22),
            commands::make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":22,"through":true,"face":)" + top +
                                           R"(,"positions":[{"x":30,"y":20}]})"),
            commands::part("Pin"),
            commands::make("add_sketch", R"({"part":"part-2","attachment":{"plane":"top","offset":0},"entities":[)" + drawings::circle("circle-1", beside, 0, 11) +
                                             R"(,{"id":"line-1","kind":"line","start":[)" + x(30) + R"(,0],"end":[)" + x(52) + R"(,0]}],"constraints":[)" +
                                             drawings::size_rule("across", "diameter", drawings::ref("circle-1"), 22) + "," +
                                             drawings::size_rule("edge", "length", drawings::ref("line-1"), 22) + "]}"),
            commands::make("add_extrude", R"({"part":"part-2","sketch":"sketch-1","regions":["circle-1"],"distance":30})")};
}
