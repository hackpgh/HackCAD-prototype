// Parts that the tests of sheet dimensions draw, as commands, so that tests of the shell make the same ones.
#pragma once

#include "commands.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace drawings {

/** `[x,y]`. */
inline std::string at(double x, double y) { return "[" + std::to_string(x) + "," + std::to_string(y) + "]"; }

/** A sketch `sketch-1` of a part `part-1` with a closed outline of `line-1`, `line-2`, ..., and rules. */
inline std::string outline(const std::vector<std::pair<double, double>> &corners, const std::string &rules = "", const std::string &more = "") {
    std::string lines;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto &from = corners[i], &to = corners[(i + 1) % corners.size()];
        lines += std::string(i ? "," : "") + R"({"id":"line-)" + std::to_string(i + 1) + R"(","kind":"line","start":)" +
                 at(from.first, from.second) + R"(,"end":)" + at(to.first, to.second) + "}";
    }
    return commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" + lines + more +
                                            R"(],"constraints":[)" + rules + "]}");
}

/** The plate of R-DRW-004 TC-1: 60 x 40, 10 thick, a hole of 8, one corner rounded by 5 and one edge at 30 degrees to the base. */
inline std::vector<std::string> plate_with_slope() {
    const std::string region = "region(line-1,line-2,line-3,line-4,line-5)";
    return {commands::part("Plate"),
            outline({{0, 0}, {60, 0}, {60, 40}, {34.64101615137755, 40}, {0, 20}}),
            commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4+line-5"],"distance":10})"),
            commands::make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":8,"through":true,"face":)"
                                       R"({"feature":"extrude-1","path":"extrude-1/)" + region + R"(/end"},"positions":[{"x":45,"y":15}]})"),
            commands::make("add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[{"feature":"extrude-1","path":)"
                                         R"("extrude-1/line-2/side+extrude-1/line-3/side"}]}],"sizeA":5})")};
}

/** The plate of R-DRW-004 TC-2: a block of 60 x 40 x 10 with a hole of 8 through it. */
inline std::vector<std::string> plate_with_hole() {
    return {commands::part("Plate"), commands::extrude("part-1", 60, 40, 10),
            commands::make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":8,"through":true,"face":)"
                                       R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},)"
                                       R"("positions":[{"x":30,"y":20}]})")};
}

} // namespace drawings
