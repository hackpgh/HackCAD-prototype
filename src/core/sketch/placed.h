/**
 * @file
 * A sketch moved, turned in steps of 90° and mirrored as a whole, for a copy that is placed elsewhere (R-SKT-039 C4, C5).
 */
#pragma once

#include "core/sketch/sketch.h"

#include <array>
#include <set>
#include <string>
#include <variant>

namespace sketch {

/**
 * A move of the plane that keeps sizes: `p' = A p + shift`, where A turns by a multiple of 90° and may mirror, so that its numbers
 * are -1, 0 or 1.
 */
struct Rigid {
    int xx = 1, xy = 0, yx = 0, yy = 1;
    std::array<double, 2> shift = {0, 0};

    std::array<double, 2> operator()(const std::array<double, 2> &p) const;
    /** Where a way points after the move, without the shift. */
    std::array<double, 2> turned(const std::array<double, 2> &way) const;
    bool mirrors() const { return xx * yy - xy * yx < 0; }
    /** Whether it turns the x axis into the y axis. */
    bool crosses() const { return xx == 0; }
};

/** Where a copy lies: its anchor, in the source's coordinates, goes to `position`, turned by `turns` × 90° anticlockwise after mirroring. */
struct Placement {
    std::array<double, 2> anchor = {0, 0};
    std::array<double, 2> position = {0, 0};
    int turns = 0;         ///< 0 to 3.
    bool mirrored = false; ///< Left to right, before it is turned.
};

/** The move that puts the source of a copy where a placement says. */
Rigid rigid_of(const Placement &placement);
/** The move back. */
Rigid inverse(const Rigid &move);
/** First one move, then the other. */
Rigid then(const Rigid &first, const Rigid &second);

/** A sketch after a move, with the rules whose sizes could not keep their meaning and therefore lose their formulas. */
struct Moved {
    Sketch sketch;
    std::set<std::string> resized; ///< IDs of dimensions whose size changed.
};

/**
 * Moves every shape, the points that rules count from and the origin of a sketch; a horizontal rule becomes a vertical one where the
 * move turns across, and a mirror swaps the ends of arcs, the sides of offsets and the lines of angles. The reason when its rules
 * would not hold the shapes where they are moved to.
 */
std::variant<Moved, std::string> moved(const Sketch &sketch, const Rigid &move);

/** The centre of the box around the shapes of a sketch that are not only there to help; its origin when it has none. */
std::array<double, 2> outline_centre(const Sketch &sketch);

} // namespace sketch
