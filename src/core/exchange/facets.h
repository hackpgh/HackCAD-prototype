/**
 * @file
 * The triangles of a body as a file has them, and whether they close (R-XCH-002).
 */
#pragma once

#include "core/kernel/kernel.h"

#include <array>
#include <cstdint>
#include <vector>

namespace core::exchange {

/** Triangles whose corners are shared: counter-clockwise from outside, and in the numbers that a file holds. */
struct Facets {
    std::vector<std::array<float, 3>> points; ///< In mm, where the body is in the project.
    std::vector<std::array<std::uint32_t, 3>> triangles;
    std::vector<std::uint32_t> faces; ///< Of each triangle, the number of the body's face that it is part of; 0 when that is not known.
};

/** A side of a triangle that has not exactly one other running the other way. */
struct OpenEdge {
    kernel::Vec3 from, to;
};

/** Triangles, and why they are not a closed solid: each open edge once; none when they close. */
struct CheckedFacets {
    Facets facets;
    std::vector<OpenEdge> open;
};

/** Vertices closer than this, in mm, become one (C2). */
inline constexpr double WELD = 0.001;

/** Joins the corners that belong together, takes out triangles without an area, and looks at every edge (C1, C2). */
CheckedFacets check_facets(const kernel::Mesh &mesh);

/** The direction a triangle faces, of length 1; 0, 0, 0 when it has no area. */
kernel::Vec3 facing(const std::array<float, 3> &a, const std::array<float, 3> &b, const std::array<float, 3> &c);

/** The triangles as a mesh to draw: each flat, with a line along every side. */
kernel::Mesh to_draw(const Facets &facets);

} // namespace core::exchange
