/** @file A blank as a solid thing on a table that somebody takes in both hands, worked out without anything of the program. */
#pragma once

#include "core/cam/placement.h"

#include <array>
#include <string>
#include <vector>

namespace turned_work {

using Vec = std::array<double, 3>;

/** Which way each side of the blank points: 1 as it is drawn, -1 the other way round. */
struct Pose {
    int x = 1, y = 1, z = 1;
    friend bool operator==(const Pose &, const Pose &) = default;
};

/** Half a turn around a line through the middle of the blank: what points along the line stays, all else is reversed. */
inline Pose half_a_turn(Pose pose, char around) {
    return {around == 'x' ? pose.x : -pose.x, around == 'y' ? pose.y : -pose.y, around == 'z' ? pose.z : -pose.z};
}

/** How the blank lies in a setup, from the words of R-CAM-017 C1. */
inline Pose pose_of(const std::string &flip) { return flip == "none" ? Pose{} : half_a_turn({}, flip[0]); }

/** The turn that a sentence for a member describes, as the letter of its line; 0 when nothing moves. */
inline char told(const std::string &sentence) {
    const auto says = [&](const char *words) { return sentence.find(words) != std::string::npos; };
    if (says("half round on the table"))
        return says("front edge goes to the back") && says("The same side stays up") ? 'z' : '?';
    if (says("urn the blank over") || says("turn it over"))
        return says("front edge goes to the back") ? 'x' : says("left edge goes to the right") ? 'y' : '?';
    return 0;
}

/** Where a point of the model is on the table, from the left front corner of the blank and the table, however the blank lies. */
inline Vec on_table(const core::cam::Box &blank, Pose pose, Vec point) {
    const Vec low{blank.low.x, blank.low.y, blank.low.z}, high{blank.high.x, blank.high.y, blank.high.z};
    const std::array<int, 3> way{pose.x, pose.y, pose.z};
    Vec result{};
    for (std::size_t i = 0; i < 3; ++i)
        result[i] = way[i] > 0 ? point[i] - low[i] : high[i] - point[i];
    return result;
}

/** Where the zero of a place is on the table: `left`, `front` and so on as the blank lies now. */
inline Vec zero_on_table(const core::cam::Box &blank, const std::string &place, bool on_top) {
    const auto says = [&](const char *word) { return place.find(word) != std::string::npos; };
    const auto along = [](bool low, bool high, double size) { return low ? 0 : high ? size : size / 2; };
    return {along(says("left"), says("right"), blank.high.x - blank.low.x), along(says("front"), says("back"), blank.high.y - blank.low.y), on_top ? blank.high.z - blank.low.z : 0};
}

inline const std::vector<std::string> PLACES{"front_left", "front", "front_right", "left", "center", "right", "back_left", "back", "back_right"};
inline const std::vector<std::string> FLIPS{"none", "x", "y"};

} // namespace turned_work
