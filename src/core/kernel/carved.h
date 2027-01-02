/**
 * @file
 * The body of a carving from a depth picture (R-CAM-031 C9): a smooth top over a grid of heights, straight sides and a base, flat or
 * wrapped round a cylinder or a cone. Artwork that is raised or sunk by one depth is relief.h.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace kernel {

/** The most poles along a side: more takes minutes to draw and gigabytes of memory. */
inline constexpr std::size_t MOST_POLES = 400;

/** What is carved: poles of a surface as spline_grid.h places them, in mm from the plane along its normal. */
struct Carving {
    std::size_t columns = 0, rows = 0; ///< 2 to MOST_POLES each.
    std::vector<double> heights;       ///< By rows; the first is at the lowest y, the first of a row at the lowest x.
    double width = 0, height = 0;      ///< Along x and y; its middle is at the origin of the plane.
    double base = 0;                   ///< Where it ends below; less than every height.
};

/** What a face of the body is. */
enum class CarvedPart : std::uint8_t { top, left, right, front, back, base };

struct Carved {
    Shape shape;
    std::vector<CarvedPart> faces; ///< Of each face, counted from 0. The top is in several patches.
};

/** The round face that a carving lies on. */
struct CarvedRound {
    const Shape &body;
    std::uint32_t face;
};

/**
 * Makes the body. On a round face, which the plane touches at its origin, x and y run along the face and the heights stand on it.
 * Refuses what is deeper than the face is round and what would meet itself on the way round.
 */
Result<Carved> carved(const Carving &carving, const Plane &plane, const std::optional<CarvedRound> &round);

} // namespace kernel
