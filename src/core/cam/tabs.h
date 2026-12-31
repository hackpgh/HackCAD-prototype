/**
 * @file
 * The tabs that hold a piece in the blank after it is cut free (R-CAM-011 C2, C3, C6): where they stand along the way of the bit, and
 * over which stretches of it the bit has to be lifted so that all of their width stays.
 */
#pragma once

#include "core/cam/space.h"

#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** Tabs as they are asked for. Lengths in mm. */
struct TabWish {
    int count = 4;
    double width = 6, height = 2;
    bool typed = false; ///< By a member: then what does not fit is refused; otherwise there are fewer.
};

/** A tab, and the stretch of the contour where the bit is lifted, in mm from its start; `to` may lie after the end of a lap. */
struct Tab {
    double at = 0, from = 0, to = 0;
};

/** The tabs of one contour, in its order. */
struct Tabs {
    std::vector<Tab> all = {};
    double top = 0; ///< How high they stand, in the coordinates of the setup.
};

/** The stretch where a bit on a contour would take something of a tab; nothing when it would also do so elsewhere, as beside a thin tongue. */
std::optional<Tab> tab_at(const Ring &contour, double place, double width, double radius);

/**
 * Lays so many tabs evenly along a contour, out of its corners where there is room; none when they do not all fit. Between two of
 * them the bit has at least its radius to get down in.
 */
std::vector<Tab> lay_tabs(const Ring &contour, int count, double width, double radius);

} // namespace core::cam
