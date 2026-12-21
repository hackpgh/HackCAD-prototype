/**
 * @file
 * The mesh that Open CASCADE makes, before it becomes one of HackCAD's: what tessellate() and accurate_mesh() share. It includes Open
 * CASCADE: nothing outside this folder may include it.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <BRepBuilderAPI_Copy.hxx>
#include <TopoDS_Shape.hxx>

#include <memory>
#include <optional>

namespace kernel {

/** A copy of a shape with its triangles. The kernel keeps a mesh inside the shape; a copy leaves ours unchanged, also for other threads. */
struct MeshedCopy {
    std::shared_ptr<BRepBuilderAPI_Copy> maker; ///< Knows which part of the copy is which of the original.

    /** The face of the copy for one of the original, facing the same way. */
    TopoDS_Shape face(const TopoDS_Shape &original) const;
};

/** Why a mesh cannot be made with a tolerance and an angle; nothing when it can. */
std::optional<Failure> bad_mesh_input(double chord, double angle);

/**
 * Copies a shape and gives the copy triangles.
 * @param quick whether by the algorithm whose time grows with the number of points and not with its square (Delabella)
 */
MeshedCopy meshed_copy(const TopoDS_Shape &original, double chord, double angle, bool quick = false);

/** Triangles and edge lines of the copy, with the numbers of the original. */
Result<Mesh> mesh_from(const TopoDS_Shape &original, const MeshedCopy &copy);

} // namespace kernel
