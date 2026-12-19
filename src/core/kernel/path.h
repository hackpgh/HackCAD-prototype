/**
 * @file
 * Paths as the kernel has them (R-FEAT-006 C1, R-FEAT-007 C3): shared by sweeps and the guide curves of lofts. Inside the kernel only.
 */
#pragma once

#include "core/kernel/history.h"

#include <TopoDS_Edge.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <optional>
#include <utility>
#include <vector>

class BRepAdaptor_Curve;

namespace kernel {

/** The pieces of a path joined end to end. */
struct Chain {
    TopoDS_Wire wire;
    std::vector<TopoDS_Edge> edges; ///< In order, each running the way of the path.
    bool closed = false;
    double length = 0; ///< mm
};

/** A point of a path, the way it runs there, and how far along it that is. */
struct Station {
    gp_Pnt point;
    gp_Vec tangent; ///< Of length 1.
    double at = 0;  ///< mm from the start.
};

/** The path as one wire; an open one starts at the end nearer `nearby`, or else at the first free end of its pieces. */
Result<Chain> chain_of(const Path &path, const std::optional<gp_Pnt> &nearby = std::nullopt);

/** Points of the path every `step` mm or closer, the first and the last included. */
std::vector<Station> stations(const Chain &chain, double step);

/** Where the path first bends with a radius smaller than `reach`, in mm along it; nothing when it never does. */
std::optional<double> too_tight(const Chain &chain, double reach);

/** The point of a piece of a path `target` mm along its curve from the curve's start, and the way the path runs there (of
 *  length 1; against the curve when `back`). Where the curve cannot be measured, the point is taken at `share` (0 to 1)
 *  of the way along the path. Shared by stations() and the copies along a path (motion.cpp). */
std::pair<gp_Pnt, gp_Vec> point_along(const BRepAdaptor_Curve &curve, bool back, double target, double share);

} // namespace kernel

namespace kernel {

/** A path laid onto a face and the faces that continue it smoothly. */
struct Followed {
    std::vector<gp_Pnt> points;
    std::vector<gp_Vec> normals; ///< Of the surface at each point, outward, of length 1.
};

/**
 * Lays the path, projected onto the plane of a flat face, onto that face and across straight edges onto the flat and
 * round faces that continue it without a bend, as a sticker is put on. `path_leaves_face` with where it runs off.
 */
Result<Followed> follow_face(const Chain &chain, const TopoDS_Shape &body, const TopoDS_Shape &face, double step);

} // namespace kernel
