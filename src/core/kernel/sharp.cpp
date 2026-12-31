#include "core/kernel/sharp.h"

#include "core/kernel/inside.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBndLib.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <Geom2d_Curve.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_List.hxx>
#include <TopAbs.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <vector>

namespace kernel {
namespace {

/** A right angle that the kernel gives a little below 90 degrees is none. */
constexpr double SHARPER = 89.5;

/** The outward normal of a face at a place on one of its edges; nothing where the surface has none. */
std::optional<gp_Vec> normal_beside(const TopoDS_Edge &edge, const TopoDS_Face &face, double at) {
    double first = 0, last = 0;
    const auto line = BRep_Tool::CurveOnSurface(edge, face, first, last);
    if (line.IsNull())
        return std::nullopt;
    const gp_Pnt2d there = line->Value(at);
    gp_Pnt point;
    gp_Vec du, dv;
    BRepAdaptor_Surface(face).D1(there.X(), there.Y(), point, du, dv);
    gp_Vec normal = du.Crossed(dv);
    if (normal.Magnitude() < 1e-12)
        return std::nullopt;
    normal.Normalize();
    return face.Orientation() == TopAbs_REVERSED ? -normal : normal;
}

/** The angle of the material between two faces at a place on their edge, in degrees; nothing when it cannot be told. */
std::optional<double> inner_angle(const TopoDS_Edge &edge, const TopoDS_Face &one, const TopoDS_Face &other, double at) {
    const auto first = normal_beside(edge, one, at), second = normal_beside(edge, other, at);
    if (!first || !second)
        return std::nullopt;
    gp_Pnt point;
    gp_Vec way;
    BRepAdaptor_Curve(edge).D1(at, point, way);
    if (way.Magnitude() < 1e-12)
        return std::nullopt;
    way.Normalize();
    // The edge as the face has it runs with the face on its left.
    for (TopExp_Explorer own(one, TopAbs_EDGE); own.More(); own.Next())
        if (own.Current().IsSame(edge)) {
            const bool turned = own.Current().Orientation() != edge.Orientation();
            if ((edge.Orientation() == TopAbs_REVERSED) != turned)
                way.Reverse();
            break;
        }
    const gp_Vec into = first->Crossed(way); // from the edge into the first face
    const double between = std::acos(std::clamp(first->Dot(*second), -1.0, 1.0)) * 180 / std::numbers::pi;
    return into.Dot(*second) < 0 ? 180 - between : 180 + between;
}

} // namespace

Result<std::vector<SharpEdge>> sharp_edges(const Shape &shape, const Shape &soft, double within) {
    return guarded([&]() -> Result<std::vector<SharpEdge>> {
        const TopoDS_Shape &body = shape.content().shape, &other = soft.content().shape;
        Bnd_Box near_by;
        BRepBndLib::Add(other, near_by);
        near_by.Enlarge(within);
        NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher> faces;
        TopExp::MapShapesAndAncestors(body, TopAbs_EDGE, TopAbs_FACE, faces);
        std::vector<SharpEdge> found;
        for (int i = 1; i <= faces.Extent(); ++i) {
            const auto &edge = TopoDS::Edge(faces.FindKey(i));
            const auto &sides = faces.FindFromIndex(i);
            if (sides.Extent() != 2 || sides.First().IsSame(sides.Last()) || BRep_Tool::Degenerated(edge))
                continue;
            Bnd_Box around;
            BRepBndLib::Add(edge, around);
            if (around.IsOut(near_by))
                continue;
            const BRepAdaptor_Curve curve(edge);
            std::optional<double> least;
            for (const double part : {0.02, 0.25, 0.5, 0.75, 0.98}) {
                const auto angle = inner_angle(edge, TopoDS::Face(sides.First()), TopoDS::Face(sides.Last()), curve.FirstParameter() + (curve.LastParameter() - curve.FirstParameter()) * part);
                if (angle && (!least || *angle < *least))
                    least = angle;
            }
            if (!least || *least >= SHARPER)
                continue;
            const BRepExtrema_DistShapeShape distance(edge, other);
            if (!distance.IsDone() || distance.NbSolution() < 1)
                return Failure{Error::kernel_failure, "The kernel could not measure how far an edge is away."};
            if (distance.Value() >= within)
                continue;
            const auto at = distance.PointOnShape1(1);
            found.push_back({{at.X(), at.Y(), at.Z()}, *least, distance.Value()});
        }
        return found;
    });
}

} // namespace kernel
