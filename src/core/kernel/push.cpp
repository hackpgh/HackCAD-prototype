/**
 * @file
 * Faces that move along their normals (R-FEAT-003), where a profile meets a face (R-FEAT-002 C2), and how far shapes are apart.
 */
#include "core/kernel/inside.h"
#include "core/kernel/trace.h"

#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp.hxx>
#include <BRepOffset_MakeOffset.hxx>
#include <BRepTools.hxx>
#include <BRepTopAdaptor_FClass2d.hxx>
#include <BRep_Tool.hxx>
#include <GProp_GProps.hxx>
#include <IntCurvesFace_ShapeIntersector.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Lin.hxx>
#include <gp_Pnt2d.hxx>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace kernel {
namespace {

/** The distance at which a face is gone, in mm. */
constexpr double FLAT = 0.001;
/** No limit. */
constexpr double ENDLESS = std::numeric_limits<double>::infinity();

/** A distance in mm as far as it is told: to a thousandth. */
double told(double mm) { return std::round(mm * 1000) / 1000; }

/** The point of a face at its parameters, and its outward normal there. */
std::pair<gp_Pnt, gp_Dir> normal_at(const TopoDS_Face &face, double u, double v) {
    const BRepAdaptor_Surface surface(face);
    gp_Pnt point;
    gp_Vec du, dv;
    surface.D1(u, v, point, du, dv);
    gp_Dir normal(du.Crossed(dv));
    if (face.Orientation() == TopAbs_REVERSED)
        normal.Reverse();
    return {point, normal};
}

/** How deep a flat face can go into the solid before it meets another face, from points spread over it. */
double depth_of(const TopoDS_Shape &solid, const TopoDS_Face &face) {
    double u0 = 0, u1 = 0, v0 = 0, v1 = 0;
    BRepTools::UVBounds(face, u0, u1, v0, v1);
    BRepTopAdaptor_FClass2d inside(face, 1e-7);
    IntCurvesFace_ShapeIntersector rays;
    rays.Load(solid, 1e-7);
    double least = ENDLESS;
    constexpr int SPREAD = 7;
    for (int i = 1; i < SPREAD; ++i)
        for (int j = 1; j < SPREAD; ++j) {
            const double u = u0 + (u1 - u0) * i / SPREAD, v = v0 + (v1 - v0) * j / SPREAD;
            if (inside.Perform(gp_Pnt2d(u, v)) != TopAbs_IN)
                continue;
            const auto [point, normal] = normal_at(face, u, v);
            rays.Perform(gp_Lin(point, normal.Reversed()), 1e-6, 1e9);
            if (!rays.IsDone())
                continue;
            for (int hit = 1; hit <= rays.NbPnt(); ++hit)
                if (!rays.Face(hit).IsSame(face))
                    least = std::min(least, rays.WParameter(hit));
        }
    return least;
}

/** How far a face can move by `distance` before it passes the opposite side or shrinks to nothing. */
double room_of(const TopoDS_Shape &solid, const TopoDS_Face &face, double distance) {
    const BRepAdaptor_Surface surface(face);
    if (surface.GetType() == GeomAbs_Plane)
        return distance < 0 ? depth_of(solid, face) : ENDLESS;
    if (surface.GetType() == GeomAbs_Cylinder) {
        double u0 = 0, u1 = 0, v0 = 0, v1 = 0;
        BRepTools::UVBounds(face, u0, u1, v0, v1);
        const auto [point, normal] = normal_at(face, (u0 + u1) / 2, (v0 + v1) / 2);
        // Moving along the outward normal makes the radius smaller when that points to the axis, as in a hole.
        const gp_Cylinder cylinder = surface.Cylinder();
        const gp_Lin axis(cylinder.Axis());
        const gp_Vec away(axis.Normal(point).Location(), point);
        const bool towards_axis = away.Dot(gp_Vec(normal)) < 0;
        return towards_axis == (distance > 0) ? cylinder.Radius() : ENDLESS;
    }
    return ENDLESS;
}

} // namespace

Result<Shape> push_faces(const Shape &shape, const std::vector<std::uint32_t> &faces, double distance) {
    const auto made = push_faces_traced(shape, faces, distance);
    return made ? Result<Shape>(made->shape) : made.failure();
}

Result<Made> push_faces_traced(const Shape &shape, const std::vector<std::uint32_t> &faces, double distance) {
    return guarded([&]() -> Result<Made> {
        if (!usable(distance))
            return Failure{Error::bad_input, "The distance cannot be used."};
        if (std::abs(distance) <= FLAT)
            return Failure{Error::zero_distance, "The distance must be more than 0.001 mm."};
        if (faces.empty())
            return Failure{Error::bad_input, "No face was given."};
        const TopoDS_Shape &solid = shape.content().shape;
        const auto all = parts(solid, TopAbs_FACE);
        double room = ENDLESS;
        for (const auto number : faces) {
            if (number < 1 || number > static_cast<std::uint32_t>(all.Extent()))
                return Failure{Error::bad_input, "There is no face " + std::to_string(number) + "."};
            room = std::min(room, room_of(solid, TopoDS::Face(all(static_cast<int>(number))), distance));
        }
        if (std::abs(distance) >= room - FLAT)
            return Failure{Error::face_vanishes, "The face would pass the opposite side or shrink to nothing.", told(room)};

        BRepOffset_MakeOffset offset;
        offset.Initialize(solid, 0, 1e-7, BRepOffset_Skin, false, false, GeomAbs_Intersection);
        for (const auto number : faces)
            offset.SetOffsetOnFace(TopoDS::Face(all(static_cast<int>(number))), distance);
        offset.MakeOffsetShape();
        if (!offset.IsDone())
            return Failure{Error::kernel_failure, "The faces around it cannot follow it."};
        TopoDS_Shape result = offset.Shape();
        if (result.ShapeType() != TopAbs_SOLID)
            if (TopExp_Explorer one(result, TopAbs_SOLID); one.More())
                result = one.Current();
        const auto good = checked(result);
        if (!good)
            return good.failure();
        GProp_GProps mass;
        BRepGProp::VolumeProperties(good->content().shape, mass);
        if (!(mass.Mass() > FLAT))
            return Failure{Error::face_vanishes, "Nothing would be left of the body.", told(room)};

        Trace trace(good->content().shape);
        for (int i = 1; i <= all.Extent(); ++i) {
            const From from{From::What::face, 0, static_cast<std::uint32_t>(i)};
            const NCollection_List<TopoDS_Shape> made = offset.Generated(all(i)); // a copy: the next question reuses the list
            for (const auto &face : made)
                trace.add(face, from);
            const NCollection_List<TopoDS_Shape> moved = offset.Modified(all(i));
            for (const auto &face : moved)
                trace.add(face, from);
            if (made.IsEmpty() && moved.IsEmpty())
                trace.add(all(i), from);
        }
        return Made{*good, std::move(trace).faces()};
    });
}

Result<double> reach(const Profile &profile, const Shape &shape, std::uint32_t face) {
    return guarded([&]() -> Result<double> {
        const auto all = parts(shape.content().shape, TopAbs_FACE);
        if (face < 1 || face > static_cast<std::uint32_t>(all.Extent()))
            return Failure{Error::lost_reference, "The face where it is to end is not there."};
        const TopoDS_Face &end = TopoDS::Face(all(static_cast<int>(face)));
        const BRepAdaptor_Surface surface(end);
        const Vec3 &n = profile.plane.normal;
        if (!usable(n.x) || !usable(n.y) || !usable(n.z) || gp_Vec(n.x, n.y, n.z).Magnitude() < 1e-9)
            return Failure{Error::bad_input, "The plane of the profile has no normal."};
        const gp_Dir normal(n.x, n.y, n.z);
        if (surface.GetType() != GeomAbs_Plane || !surface.Plane().Axis().Direction().IsParallel(normal, 1e-9))
            return Failure{Error::bad_input, "For now an extrude ends only in a flat face that is parallel to its sketch."};
        const gp_Pnt origin(profile.plane.origin.x, profile.plane.origin.y, profile.plane.origin.z);
        const double distance = gp_Vec(origin, surface.Plane().Location()).Dot(gp_Vec(normal));
        // The profile as a thin solid through the face shows whether it reaches the face at all.
        auto there = profile;
        const gp_Pnt start = origin.Translated(gp_Vec(normal) * (distance - 0.5));
        there.plane.origin = {start.X(), start.Y(), start.Z()};
        const auto slab = extrude_traced(there, n, 1);
        if (!slab)
            return slab.failure();
        BRepAlgoAPI_Common common(slab->shape.content().shape, end);
        GProp_GProps area;
        if (common.IsDone())
            BRepGProp::SurfaceProperties(common.Shape(), area);
        if (!common.IsDone() || !(area.Mass() > 1e-6))
            return Failure{Error::end_not_met, "The extrude does not reach the face where it is to end."};
        return distance;
    });
}

Result<double> gap(const Shape &first, const Shape &second) {
    return guarded([&]() -> Result<double> {
        const TopoDS_Shape &a = first.content().shape, &b = second.content().shape;
        // One inside the other has its faces apart, yet they overlap.
        const auto inside = [](const TopoDS_Shape &one, const TopoDS_Shape &other) {
            const TopExp_Explorer corner(one, TopAbs_VERTEX);
            if (!corner.More())
                return false;
            BRepClass3d_SolidClassifier where(other, BRep_Tool::Pnt(TopoDS::Vertex(corner.Current())), 1e-7);
            return where.State() == TopAbs_IN;
        };
        if (inside(a, b) || inside(b, a))
            return 0.0;
        const BRepExtrema_DistShapeShape distance(a, b);
        if (!distance.IsDone())
            return Failure{Error::kernel_failure, "The kernel could not measure how far the shapes are apart."};
        return distance.Value();
    });
}

} // namespace kernel
