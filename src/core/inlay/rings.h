/**
 * @file
 * Closed rings of straight and round pieces that are moved sideways: what a round bit reaches, and what is smaller by a fit
 * (R-WOOD-015 C2, C3). In mm on a plane of their own; no kernel is used.
 */
#pragma once

#include "core/artwork/outlines.h"
#include "core/kernel/kernel.h"

#include <optional>
#include <vector>

namespace inlay {

using kernel::Point2;

/** A straight piece, or a round one with its centre. */
struct Piece {
    Point2 from, to;
    std::optional<core::artwork::Turn> turn;

    [[nodiscard]] Point2 at(double along) const;        ///< From 0 to 1.
    [[nodiscard]] Point2 direction(double along) const; ///< Of length 1, the way it runs.
    [[nodiscard]] double length() const;
};

/** The pieces of a closed ring, the area it bounds to their left: an outer edge counter-clockwise, a hole clockwise. */
using Ring = std::vector<Piece>;
using Rings = std::vector<Ring>;

/** Free curves follow arcs that are nowhere further away than this, in mm. */
inline constexpr double CLOSE = 0.002;

/** The rings of a shape. */
Rings rings_of(const kernel::Profile &shape);
/** The shapes that rings bound. */
core::artwork::Shapes shapes_of(const Rings &rings);
/** The same rings with the area outside of them to their left. */
Rings inside_out(const Rings &rings);

/** The nearest point of rings. */
struct Foot {
    Point2 at;
    double away = 1e300;
};
Foot nearest(const Rings &rings, const Point2 &point);

/**
 * The points of the area that are at least `by` from its edge; no rings when there are none, and nothing when the rings cross
 * themselves, or so nearly that they cannot be followed.
 */
std::optional<Rings> shrunk(const Rings &rings, double by);
/** The area and all points up to `by` from it. */
std::optional<Rings> grown(const Rings &rings, double by);

} // namespace inlay
