/**
 * @file
 * Edges of a shape as a sketch sees them (R-SKT-026): which faces meet in an edge, and where it falls on a plane. Part of
 * the kernel adapter; no Open CASCADE here.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstdint>
#include <vector>

namespace kernel {

/** An edge where two different faces meet; the numbers are those of a mesh. */
struct Meet {
    std::uint32_t edge;
    std::uint32_t first, second;
};

/** All edges where two different faces meet. Left out are the line where a round face closes on itself and tips. */
Result<std::vector<Meet>> meets(const Shape &shape);

/** An edge that fell on a plane at right angles, in the plane's own x and y (Plane). */
struct Shadow {
    enum class Form {
        point,   ///< x, y: the edge runs along the normal.
        line,    ///< x1, y1, x2, y2.
        circle,  ///< Centre x, y, radius.
        arc,     ///< Centre x, y, radius, start and end angle in radians, counter-clockwise.
        ellipse, ///< Centre x, y, one focus x, y, minor radius.
        curve,   ///< x and y of SAMPLES points, evenly spaced along the edge; of a closed one the first again at the end.
    };
    Form form = Form::point;
    std::vector<double> numbers;
    bool closed = false; ///< Of a curve.
    bool hole = false;   ///< A whole circle around a hole of the shape.
};

/** Through how many points a curve goes that is no line and no part of a circle or whole ellipse. */
inline constexpr int SAMPLES = 17;

/** What the edges with these numbers become on a plane, in the same order. */
Result<std::vector<Shadow>> project(const Shape &shape, const std::vector<std::uint32_t> &edges, const Plane &plane);

} // namespace kernel
