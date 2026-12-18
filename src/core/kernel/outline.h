/**
 * @file
 * Flat outlines as the kernel has them (R-FEAT-004 to R-FEAT-007): shared by the steps that make a solid of a profile.
 * Inside the kernel only.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Pln.hxx>

#include <optional>
#include <vector>

namespace kernel {

/** Ends this close are one point, in mm. */
inline constexpr double JOINED = 1e-6;
/** The shortest piece of an outline and the smallest radius, in mm. */
inline constexpr double SHORTEST = 1e-5;

/** The distance between two points. */
double between(const Point2 &a, const Point2 &b);

/** Whether a direction has a length that can be used. */
bool is_direction(const Vec3 &v);

/** The plane as the kernel has it, or nothing when its axes do not make one. */
std::optional<gp_Pln> plane_of(const Plane &plane);

/** A failure when a number of the outline cannot be used. */
std::optional<Failure> bad_number(const Outline &outline);

/** Whether two corners of a shape are in the same place. The kernel's check lets outlines touch there. */
bool corners_touch(const TopoDS_Shape &shape);

/** Whether a piece runs back over the one before it: then the middle of the shorter one lies on the longer. */
bool folds_back(const std::vector<TopoDS_Edge> &edges);

/** An outline as the kernel has it. */
struct Drawn {
    TopoDS_Wire wire;               ///< Runs counter-clockwise seen from the normal.
    std::vector<TopoDS_Edge> edges; ///< Its edges in the order of the outline.
};

/** The outline as a closed wire. */
Result<Drawn> wire_of(const Outline &outline, const gp_Pln &plane);

/**
 * The flat area inside the outline and outside the holes.
 * @param pieces receives the edges of each outline, the outer one first
 */
Result<TopoDS_Face> face_of(const Profile &profile, const gp_Pln &plane, std::vector<std::vector<TopoDS_Edge>> &pieces);

} // namespace kernel
