/**
 * @file
 * How long a wire has to be that lies on a body (R-ELEC-031 C3): the shortest way along its faces from one point to another. The faces
 * are taken as triangles, and the way goes from edge to edge of them; how far off that is, wire_length_test.cpp says.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace core::electronics {

/** A way for a wire: its corners, both ends included, and its length. */
struct WirePath {
    std::vector<kernel::Vec3> points;
    double length = 0;
};

/** The straight way. */
WirePath straight(const kernel::Vec3 &from, const kernel::Vec3 &to);

/** The faces of a body for wires. */
class WireGround {
public:
    explicit WireGround(const kernel::Mesh &mesh);

    /** From a point to others, each beside the faces or on them; straight where no faces lead, and on a body with too many triangles. */
    std::vector<WirePath> paths(const kernel::Vec3 &from, const std::vector<kernel::Vec3> &to) const;

private:
    struct Foot {
        std::size_t triangle = 0;
        kernel::Vec3 at;
    };
    Foot foot_of(const kernel::Vec3 &point) const;
    void shorten(std::vector<std::size_t> &nodes, WirePath &path) const;

    std::vector<kernel::Vec3> m_nodes;                          ///< The corners of the triangles, then points between them on their edges.
    std::vector<std::array<std::size_t, 2>> m_edges;            ///< The corners of the edge that a node lies on; twice itself for a corner.
    std::vector<std::vector<std::size_t>> m_triangles, m_touch; ///< The nodes of each triangle, its corners first; the triangles at each node.
};

} // namespace core::electronics
