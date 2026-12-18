/**
 * @file
 * Fillets and chamfers with a size for each edge, and what the tools that pick their edges ask of the shape (R-FEAT-010 to
 * R-FEAT-012). Part of the kernel adapter; no Open CASCADE here.
 */
#pragma once

#include "core/kernel/history.h"

#include <cstdint>
#include <vector>

namespace kernel {

/** One edge to round or bevel, and how. */
struct EdgeSize {
    std::uint32_t edge = 0; ///< From 1, as the mesh numbers it.
    double size = 0;        ///< The radius; of a chamfer the distance on `face`, measured along it from the edge (R-FEAT-011 C2).
    double size2 = 0;       ///< Of a chamfer: the distance on the other face; 0 for the same as `size`.
    double angle = 0;       ///< Of a chamfer: degrees from `face`, more than 0 and less than 90, in place of `size2`; 0 for none.
    std::uint32_t face = 0; ///< Of a chamfer: the face of the edge that carries `size`, from 1; 0 for the kernel's choice.
};

/**
 * Rounds the edges, each with its radius, all in one operation: where three or more rounds meet the kernel fills the corner
 * with one face (R-FEAT-012 C1). An edge that continues a picked one without a kink is rounded with it.
 * A failure names the edge in Failure::part: `too_large` with the room it has in Failure::value when the radius does not fit
 * beside it, `cannot_round` when it fails at a size that fits (R-FEAT-012 C3).
 */
Result<Made> round_sized(const Shape &shape, const std::vector<EdgeSize> &edges);

/** Bevels the edges, each with its sizes, in one operation; failures as round_sized(). */
Result<Made> bevel_sized(const Shape &shape, const std::vector<EdgeSize> &edges);

/** The edges that go on from this one, at both ends, without a kink of more than 0.1°, in rising order, with it (R-FEAT-010 C4). */
Result<std::vector<std::uint32_t>> tangent_chain(const Shape &shape, std::uint32_t edge);

/** The edges where the material turns more than 180° between the two faces, in rising order (R-FEAT-010 C5). */
Result<std::vector<std::uint32_t>> inside_edges(const Shape &shape);

/**
 * The room beside an edge on its faces, in mm: the shortest distance from it to an edge of one of its faces that does not
 * touch it. A round or bevel as large as this does not fit.
 */
Result<double> room_beside(const Shape &shape, std::uint32_t edge);

/** How well a face joins its neighbours. */
struct Seam {
    double angle = 0; ///< The largest angle between the normals on both sides, in degrees.
    double gap = 0;   ///< The largest distance between the two surfaces, in mm.
};

/** For tests: how well a face joins its neighbours, measured at `points` places along each of its edges (R-FEAT-012 C1). */
Result<Seam> seam_of(const Shape &shape, std::uint32_t face, int points);

} // namespace kernel
