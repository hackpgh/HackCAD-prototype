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

/** The plane of a profile as the kernel has it, or the failure every step that makes a solid of one profile gives. */
Result<gp_Pln> profile_plane(const Profile &profile);

/** A profile's plane and the flat area it draws there. */
struct Flat {
    gp_Pln plane;      ///< The plane of the profile.
    TopoDS_Face face;  ///< The area inside the outline and outside the holes.
};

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

/**
 * The plane of the profile, then its face: the first step of a solid made of one profile.
 * @param pieces receives the edges of each outline, the outer one first
 */
Result<Flat> plane_and_face(const Profile &profile, std::vector<std::vector<TopoDS_Edge>> &pieces);

} // namespace kernel
