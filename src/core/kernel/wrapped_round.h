/**
 * @file
 * A cylinder or a cone that something flat is wrapped round without being stretched: artwork (relief.h) and carvings (carved.h).
 * It includes Open CASCADE: nothing outside this folder may include it.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <Geom_Surface.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Cone.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>

#include <optional>
#include <variant>

namespace kernel {

/** The surface that something flat is wrapped round: a cylinder or a cone, and where a point of it comes to on it. */
struct Round {
    std::variant<gp_Cylinder, gp_Cone> surface;
    double u = 0, v = 0;       ///< Where the origin of what is flat is.
    double cx = 0, cy = 0;     ///< How much of its x and y runs round the axis.
    double ax = 0, ay = 0;     ///< And along it.
    double out = 1;            ///< 1 when the face looks away from the axis, -1 inside a hole.

    /** Where a point comes to, in the parameters of the surface. */
    [[nodiscard]] gp_Pnt2d at(const Point2 &p) const;
    /** The surface at a distance outwards from the body. */
    [[nodiscard]] Handle(Geom_Surface) lifted(double by) const;
    /** The point with these parameters of that surface. */
    [[nodiscard]] gp_Pnt lifted_point(const gp_Pnt2d &there, double by) const;
    /** The least radius that is left when the surface is moved by `by`, about where the origin is. */
    [[nodiscard]] double radius(double by) const;
};

/** The face as something to wrap round; nothing when it is no cylinder or cone. */
std::optional<Round> round_of(const TopoDS_Face &face, const gp_Pln &plane);

} // namespace kernel
