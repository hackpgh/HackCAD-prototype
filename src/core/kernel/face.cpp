#include "core/kernel/face.h"

#include "core/kernel/inside.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBndLib.hxx>
#include <BRepGProp.hxx>
#include <BRepGProp_Face.hxx>
#include <BRepTools.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <GProp_GProps.hxx>
#include <GeomAPI_ProjectPointOnSurf.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <gp_Ax3.hxx>
#include <gp_Trsf.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace {

/** Numbers closer than this count as equal when an axis is chosen, so that rounding never decides. */
constexpr double SAME = 1e-9;

std::array<double, 3> list(const kernel::Vec3 &v) { return {v.x, v.y, v.z}; }

kernel::Vec3 vec(const gp_XYZ &v) { return {v.X(), v.Y(), v.Z()}; }

gp_XYZ xyz(const kernel::Vec3 &v) { return {v.x, v.y, v.z}; }

/** The face with a number; a null one when there is none. */
TopoDS_Face face_of(const kernel::Shape &shape, std::uint32_t number) {
    const auto all = kernel::parts(shape.content().shape, TopAbs_FACE);
    return number >= 1 && number <= static_cast<std::uint32_t>(all.Extent()) ? TopoDS::Face(all(static_cast<int>(number)))
                                                                             : TopoDS_Face();
}

kernel::Failure no_face(std::uint32_t number) {
    return {kernel::Error::bad_input, "The shape has no face " + std::to_string(number) + "."};
}

/** Where the outside of a solid is at a place of one of its faces; of length 1, or 0 at a tip. */
gp_XYZ outward(const TopoDS_Face &face, double u, double v) {
    gp_Pnt place;
    gp_Vec normal;
    BRepGProp_Face(face).Normal(u, v, place, normal);
    return normal.Magnitude() > 1e-12 ? normal.Normalized().XYZ() : gp_XYZ(0, 0, 0);
}

/** Whether a direction is the better x axis of two equally long edges: more along X, then Y, then Z. */
bool more_level(const kernel::Vec3 &a, const kernel::Vec3 &b) {
    const auto first = list(a), second = list(b);
    for (std::size_t i = 0; i < 3; ++i)
        if (std::abs(std::abs(first[i]) - std::abs(second[i])) > SAME)
            return std::abs(first[i]) > std::abs(second[i]);
    return false;
}

} // namespace

kernel::Vec3 kernel::pointing_up(const Vec3 &axis) {
    const auto parts = list(axis);
    std::size_t largest = 0;
    for (std::size_t i = 1; i < 3; ++i)
        if (std::abs(parts[i]) > std::abs(parts[largest]) + SAME)
            largest = i;
    // Adding 0 makes -0 a plain 0, which files and messages would show as "-0".
    const double sign = parts[largest] < 0 ? -1 : 1;
    return {sign * axis.x + 0.0, sign * axis.y + 0.0, sign * axis.z + 0.0};
}

kernel::Vec3 kernel::level_axis(const Vec3 &normal) {
    const gp_XYZ up = xyz(normal).Normalized();
    for (const gp_XYZ &axis : {gp_XYZ(1, 0, 0), gp_XYZ(0, 1, 0)}) {
        const gp_XYZ seen = axis - up * axis.Dot(up);
        if (seen.Modulus() > 1e-6)
            return pointing_up(vec(seen.Normalized()));
    }
    return {1, 0, 0}; // not reached: no direction runs along both X and Y
}

kernel::Result<kernel::FlatFace> kernel::flat_face(const Shape &shape, std::uint32_t number) {
    return flat_face(shape, std::vector{number});
}

kernel::Result<kernel::FlatFace> kernel::flat_face(const Shape &shape, const std::vector<std::uint32_t> &numbers) {
    return guarded([&]() -> Result<FlatFace> {
        std::vector<TopoDS_Face> faces;
        for (const auto number : numbers) {
            faces.push_back(face_of(shape, number));
            if (faces.back().IsNull())
                return no_face(number);
            if (BRepAdaptor_Surface(faces.back()).GetType() != GeomAbs_Plane)
                return Failure{Error::bad_input, "The face is not flat."};
        }
        if (faces.empty())
            return no_face(0);

        FlatFace result;
        GProp_GProps surface;
        for (const auto &face : faces)
            BRepGProp::SurfaceProperties(face, surface); // adds to what is there
        result.plane.origin = vec(surface.CentreOfMass().XYZ());
        double u1 = 0, u2 = 0, v1 = 0, v2 = 0;
        BRepTools::UVBounds(faces.front(), u1, u2, v1, v2);
        const gp_XYZ normal = outward(faces.front(), (u1 + u2) / 2, (v1 + v2) / 2);
        result.plane.normal = {normal.X() + 0.0, normal.Y() + 0.0, normal.Z() + 0.0};

        double longest = 0;
        Vec3 along;
        for (const auto &face : faces) {
            const auto edges = parts(face, TopAbs_EDGE);
            for (int i = 1; i <= edges.Extent(); ++i) {
                const TopoDS_Edge &edge = TopoDS::Edge(edges(i));
                if (BRep_Tool::Degenerated(edge))
                    continue;
                const BRepAdaptor_Curve curve(edge);
                if (curve.GetType() != GeomAbs_Line)
                    continue;
                const double length = std::abs(curve.LastParameter() - curve.FirstParameter());
                const Vec3 direction = vec(curve.Line().Direction().XYZ());
                if (length > longest + 1e-6 || (length > longest - 1e-6 && more_level(direction, along))) {
                    longest = std::max(length, longest);
                    along = direction;
                }
            }
        }
        result.plane.x_axis = longest > 0 ? pointing_up(along) : level_axis(result.plane.normal);

        gp_Trsf onto_plane;
        onto_plane.SetTransformation(
            gp_Ax3(gp_Pnt(xyz(result.plane.origin)), gp_Dir(normal), gp_Dir(xyz(result.plane.x_axis))));
        Bnd_Box box;
        for (const auto &face : faces)
            BRepBndLib::AddOptimal(face.Moved(TopLoc_Location(onto_plane)), box, false, false);
        box.SetGap(0);
        double x1 = 0, y1 = 0, z1 = 0, x2 = 0, y2 = 0, z2 = 0;
        box.Get(x1, y1, z1, x2, y2, z2);
        result.width = x2 - x1;
        result.height = y2 - y1;
        return result;
    });
}

kernel::Result<kernel::Plane> kernel::tangent_plane(const Shape &shape, std::uint32_t number, const Vec3 &at) {
    return guarded([&]() -> Result<Plane> {
        const TopoDS_Face face = face_of(shape, number);
        if (face.IsNull())
            return no_face(number);
        if (!usable(at.x) || !usable(at.y) || !usable(at.z))
            return Failure{Error::bad_input, "The point is too far away."};
        double u1 = 0, u2 = 0, v1 = 0, v2 = 0;
        BRepTools::UVBounds(face, u1, u2, v1, v2);
        const GeomAPI_ProjectPointOnSurf closest(gp_Pnt(xyz(at)), BRep_Tool::Surface(face), u1, u2, v1, v2);
        if (closest.NbPoints() == 0)
            return Failure{Error::bad_input, "The face has no plane that touches it there."};
        double u = 0, v = 0;
        closest.LowerDistanceParameters(u, v);
        const gp_XYZ normal = outward(face, u, v);
        if (normal.Modulus() < 0.5)
            return Failure{Error::bad_input, "The face has no plane that touches it there."};
        Plane result;
        result.origin = vec(closest.NearestPoint().XYZ());
        result.normal = {normal.X() + 0.0, normal.Y() + 0.0, normal.Z() + 0.0};
        result.x_axis = level_axis(result.normal);
        return result;
    });
}
