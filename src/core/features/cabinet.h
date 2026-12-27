/**
 * @file
 * Where the parts of a cabinet and of its drawers lie (R-WOOD-008, R-WOOD-009), as plain boxes before their joints. Nothing here
 * needs a shape, so the steps, the picture in the panel and the list of the parts work with the same numbers.
 *
 * The width runs along X, the depth along Y with the front at 0, the height along Z. All sizes are in mm.
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/units.h"

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace features::cabinet {

inline constexpr double INCH = 25.4;
inline constexpr double GROOVE = INCH / 4;         ///< The depth of the dados, rabbets and grooves (R-WOOD-008 C2, R-WOOD-009 C5).
inline constexpr double BACK_IN = INCH / 4;        ///< From the rear edge to the groove of the back (R-WOOD-008 C2).
inline constexpr double OVERLAY = INCH * 3 / 8;    ///< How far an overlay front reaches over the opening (R-WOOD-009 C4).
inline constexpr double INSET = INCH / 8;          ///< The gap around an inset front (C4).
inline constexpr double BETWEEN = INCH / 8;        ///< The gap between two fronts (C4).
inline constexpr double LOWER = INCH;              ///< How much lower than its front a box is (C5).
inline constexpr double BEHIND = INCH / 2;         ///< The room that the slides leave behind them (C7).
inline constexpr double BOTTOM_UP = INCH / 2;      ///< From the lower edge of a box to its bottom.
inline constexpr int MOST_DRAWERS = 12;            ///< C3.

/** A part as a box along the axes. */
struct Board {
    kernel::Vec3 low;
    double length = 0, width = 0, thickness = 0; ///< `length` is the way of the grain.
    char along = 'x', up = 'z';                  ///< The axes of the length and of the thickness.
    double longer = 0, wider = 0;                ///< What its joints add to the length and to the width.
};
/** The axis of its width. */
char across(const Board &board);
/** Its size along X, Y and Z. */
kernel::Vec3 size(const Board &board);
kernel::Vec3 high(const Board &board);

/** Why something cannot be made, and the setting that is to blame. */
struct Problem {
    std::string field;    ///< Such as `width`.
    std::string reason;
    double smallest = 0;  ///< What the setting must be more than; 0 when that is not the point.
};

/** The parts of a cabinet, in the order that they are made: `left`, `right`, `bottom`, `top` and `back`. */
const std::vector<std::string> &roles();
/** Such as `Left side`; for a part of a drawer such as `Drawer 2 bottom`. */
std::string called(std::string_view role);

struct Cabinet {
    double width = 0, depth = 0, height = 0;                   ///< The outside.
    std::map<std::string, double, std::less<>> thickness = {}; ///< By role; a part that is not there has none.
    /** By role: how far the front edge of a part is brought forward, or the back from the rear edge. */
    std::map<std::string, double, std::less<>> offset = {};
};

/** Why there is no room inside (R-WOOD-008 C7); nothing when there is. */
std::optional<Problem> problem(const Cabinet &cabinet, core::Units units);
/** One of its parts. */
Board board(const Cabinet &cabinet, std::string_view role);

/** The room for drawers. */
struct Opening {
    double left = 0, right = 0, bottom = 0, top = 0;
    double front = 0; ///< The Y of the front edges.
    double depth = 0; ///< From there to the back.
};
Opening opening(const Cabinet &cabinet);

/** What a drawer slide is, as its library entry says (R-WOOD-009 C2). */
struct Slide {
    std::string name; ///< Such as `22 in`.
    double length = 0, gap = 0, travel = 0, height = 0;
};

struct Drawers {
    Opening in;
    int count = 1;
    bool graduated = false; ///< Smallest on top; otherwise all as high.
    bool inset = false;     ///< Otherwise the fronts lie over the edges.
    Slide slide;
    std::map<std::string, double, std::less<>> thickness = {}; ///< By role, such as `2.front`.
};

/** The parts of one drawer: `front`, `left`, `right`, `boxfront`, `boxback` and `bottom`. */
const std::vector<std::string> &drawer_roles();
/** Such as `2.front`: drawers count from the top. */
std::string drawer_role(int drawer, std::string_view part);
/** The heights of the fronts from the top (C3, C4). */
std::vector<double> front_heights(const Drawers &drawers);
/** How deep the inside must be for the slides (C7). */
double needed_depth(const Drawers &drawers);
std::optional<Problem> problem(const Drawers &drawers, core::Units units);
/** One part by its role, such as `2.front`. */
Board board(const Drawers &drawers, std::string_view role);
/** The left and the right slide of a drawer, as bars of its real height. */
std::vector<Board> slides(const Drawers &drawers, int drawer);

} // namespace features::cabinet
