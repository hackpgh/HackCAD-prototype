/**
 * @file
 * The copper on one side of a board as the mill sees it (R-CAM-035): what of it hangs together, where two nets are too near for a
 * bit, and the contours that keep a distance from all of it. It does not matter whether the copper comes from drawings or from a
 * board of the project. In mm, in the coordinates of whoever asks. Plain geometry, without the kernel.
 */
#pragma once

#include "core/cam/space.h"
#include "core/cutting/pieces.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** All that lies within `radius` of a line, of one point (a round pad), or of an area. */
struct CopperShape {
    std::vector<std::vector<cutting::Point>> lines; ///< One line; of an area its closed edges, whose holes are free of copper.
    double radius = 0;
    bool area = false;
    std::string net = {}; ///< Its name, when somebody knows it.
};
using Copper = std::vector<CopperShape>;

/** How far a point is from a shape; below 0 when it is on it. */
double distance_to(const CopperShape &shape, cutting::Point p);

/** Two pieces of copper nearer than this touch, in mm: drawings are rounded. */
inline constexpr double TOUCHING = 0.0005;

/** The number of the net of each shape: what touches is one net, whatever it is called. */
std::vector<std::size_t> nets_of(const Copper &copper);

/** Where two nets are nearer to each other than they should be. */
struct CopperGap {
    cutting::Point at;      ///< The middle of its narrowest place.
    double width = 0;       ///< There.
    std::size_t one = 0, other = 0; ///< A shape on each side of it.
};
/** All places where different nets are nearer than `width`, the narrowest first; a stretch along two traces counts once. */
std::vector<CopperGap> narrow_gaps(const Copper &copper, double width);

/** The contours around copper. */
struct Around {
    std::vector<Ring> rings;  ///< Closed, with the copper on their right.
    double distance = 0;      ///< How far they are from it: as asked, or up to 0.002 mm less.
};
/** The contours that run everywhere at a distance from the copper; nothing when they cannot be worked out. */
std::optional<Around> around(const Copper &copper, double distance);

} // namespace core::cam
