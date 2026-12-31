// Plates with holes of every kind, for the tests of hole tables and callouts in the core and in the window.
#pragma once

#include "commands.h"

#include <string>
#include <utility>
#include <vector>

namespace drawings {

using Places = std::vector<std::pair<double, double>>;

inline constexpr const char *ON_TOP = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";
inline constexpr const char *ON_UNDERSIDE = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/start"})";
inline constexpr const char *ON_FRONT = R"({"feature":"extrude-1","path":"extrude-1/line-1/side"})";
inline constexpr const char *THROUGH = R"("through":true)";

inline std::string positions(const Places &places) {
    std::string list;
    for (const auto &[x, y] : places)
        list += std::string(list.empty() ? "" : ",") + R"({"x":)" + std::to_string(x) + R"(,"y":)" + std::to_string(y) + "}";
    return R"("positions":[)" + list + "]";
}

inline std::string hole(const std::string &kind, const std::string &size, const std::string &depth, const Places &places, const std::string &face = ON_TOP) {
    return commands::make("add_hole", R"({"part":"part-1","kind":")" + kind + R"(","size":)" + size + "," + depth + R"(,"face":)" + face + "," + positions(places) + "}");
}

inline std::vector<std::string> plate(std::vector<std::string> holes, double width = 100, double depth = 60, double height = 10) {
    std::vector<std::string> work{commands::part("Plate"), commands::extrude("part-1", width, depth, height)};
    work.insert(work.end(), holes.begin(), holes.end());
    return work;
}

/** The plate of R-DRW-008 TC-1. */
inline std::vector<std::string> known_plate() {
    return plate({hole("tapped", R"("M5")", THROUGH, {{10, 10}, {90, 10}, {10, 50}, {90, 50}}),
                  hole("counterbore", R"("custom","diameter":6.6,"head":11,"headDepth":6)", THROUGH, {{40, 30}, {60, 30}}),
                  hole("simple", R"("custom","diameter":4)", R"("depth":8)", {{50, 5}}, ON_FRONT)});
}

} // namespace drawings
