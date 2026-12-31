// Plates with shapes in or on their top, for the tests of toolpaths.
#pragma once

#include "../drawing_parts.h"
#include "../hole_parts.h"
#include "core/cutting/pieces.h"
#include "random_shapes.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace cam_work {

/** A shape with straight sides that is cut into the top of a plate, or into its underside at the height 0, or stands on it. */
inline std::vector<std::string> on_top(double height, const std::vector<core::cutting::Point> &corners, double distance, bool cuts, bool from_below = false) {
    std::string lines, region;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto id = "line-" + std::to_string(i + 1);
        const auto next = corners[(i + 1) % corners.size()];
        lines += (i ? "," : "") + std::string(R"({"id":")") + id + R"(","kind":"line","start":)" + drawings::at(corners[i].x, corners[i].y) + R"(,"end":)" + drawings::at(next.x, next.y) + "}";
        region += (i ? "+" : "") + id;
    }
    return {commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":)" + std::to_string(height) + R"(},"entities":[)" + lines + R"(],"constraints":[]})"),
            commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-SKETCH","regions":[")" + region + R"("],"distance":)" + std::to_string(distance) + R"(,"operation":")" + (cuts ? (from_below ? R"(cut")" : R"(cut","reverse":true)") : R"(join")") + R"(,"body":"extrude-1"})")};
}

inline std::vector<core::cutting::Point> box(double left, double front, double right, double back) { return {{left, front}, {right, front}, {right, back}, {left, back}}; }

/** A plate with shapes in or on its top, or in its underside. */
inline std::vector<std::string> shaped(double width, double depth, double height, const std::vector<std::pair<std::vector<core::cutting::Point>, double>> &shapes, bool from_below = false) {
    auto steps = drawings::plate({}, width, depth, height);
    int number = 1;
    for (const auto &[corners, distance] : shapes)
        for (auto &one : on_top(from_below ? 0 : height, corners, std::abs(distance), distance < 0, from_below)) {
            if (const auto place = one.find("SKETCH"); place != std::string::npos)
                one.replace(place, 6, std::to_string(number++));
            steps.push_back(std::move(one));
        }
    return steps;
}

/** Where on a blank its zero can be. */
inline const std::vector<std::string> PLACES{"front_left", "front", "front_right", "left", "center", "right", "back_left", "back", "back_right"};

/** A pocket in the top and one in the underside, which may lie over each other, and a hole through the part. */
inline std::vector<std::string> worked_on_both_sides(random_shapes::Source &random, double width, double depth, double height) {
    auto steps = drawings::plate({}, width, depth, height);
    const double left = random.from(5, 12), front = random.from(5, 10);
    int number = 1;
    for (const bool under : {false, true})
        for (auto &one : on_top(under ? 0 : height, box(left, front, left + random.from(12, 16), front + random.from(12, 16)), random.from(2, height / 2 - 1), true, under)) {
            if (const auto place = one.find("SKETCH"); place != std::string::npos)
                one.replace(place, 6, std::to_string(number++));
            steps.push_back(std::move(one));
        }
    steps.push_back(drawings::hole("simple", R"("custom","diameter":9)", drawings::THROUGH, {{width - 9, depth - 9}}));
    return steps;
}

} // namespace cam_work
