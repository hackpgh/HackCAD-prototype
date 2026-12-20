/**
 * @file
 * A profile run round edges of a body (R-FEAT-026). No Open CASCADE here.
 */
#pragma once

#include "core/kernel/history.h"
#include "core/kernel/kernel.h"

#include <cstdint>
#include <vector>

namespace kernel {

/** How a profile runs round edges (R-FEAT-026 C2, C4). */
struct EdgeRun {
    std::vector<std::uint32_t> edges; ///< Of the body, from 1; in any order, in one chain or several.
    bool upside_down = false;         ///< The profile's y axis points away from the other face instead of along it.
    bool other_side = false;          ///< The profile's x axis points out of the face the edge bounds instead of into it.
    double inset = 0;                 ///< mm the profile is moved along its x axis, away from the edge.
    double grow = 0;                  ///< mm every outline is grown by, or shrunk by when below 0: the gap of a fit.
};

/**
 * Where the profile lies at the start of each chain of the edges: its origin on the edge (moved by the inset), its x axis
 * in the face the edge bounds (the one that most edges of the chain bound, else the one that faces up most) and its y
 * axis along the other face. `bad_input` when the edges branch or do not lie between two faces.
 */
Result<std::vector<Plane>> edge_frames(const Shape &body, const EdgeRun &how);

/**
 * The profile run round each chain of the edges (R-FEAT-026 C1 to C4): mitred at sharp corners, turned round the axis of
 * arcs. Only the outlines of `profile` count; its plane is that of edge_frames(). One result for each chain, in the order of
 * edge_frames(); the sides come from the pieces as in extrude_traced(), and an open chain has a start and an end.
 * `corner_too_tight` when the profile reaches the axis of a curved edge, with that edge in Failure::part and its radius in
 * Failure::value.
 */
Result<std::vector<Made>> along_edges(const Shape &body, const Profile &profile, const EdgeRun &how);

} // namespace kernel
