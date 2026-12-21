/**
 * @file
 * The triangles of a reference as a project keeps them (R-XCH-008 C2), and as they are drawn.
 */
#pragma once

#include "core/kernel/motion.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace eval {

/** Triangles with shared corners, in the numbers of the file they came from. */
struct KeptMesh {
    std::vector<std::array<float, 3>> points;
    std::vector<std::array<std::uint32_t, 3>> triangles;
};

/** The mesh as text of ASCII letters: the same for the same mesh. */
std::string mesh_text(const KeptMesh &mesh);

/** The mesh from its text; nothing when the text is damaged. */
std::optional<KeptMesh> mesh_from_text(std::string_view text);

/**
 * The mesh in mm at its place, as it is drawn: one face, with lines where two triangles meet at a sharp edge and where one has no
 * neighbour. Every point of the mesh is a point of the result, at the same position.
 * @param scale how many mm the number 1 of the mesh is
 */
kernel::Mesh drawn_mesh(const KeptMesh &mesh, double scale, const kernel::Motion &at);

} // namespace eval
