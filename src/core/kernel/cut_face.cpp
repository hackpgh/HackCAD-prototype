#include "core/kernel/cut_face.h"

#include "core/kernel/inside.h"
#include "core/kernel/shadows.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepTools.hxx>
#include <BRep_Tool.hxx>
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <TopExp.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_List.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Iterator.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Pln.hxx>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {

/** How far the points of a curve may be from it, in mm: well within what R-XCH-010 C4 allows for the whole file. */
constexpr double DEFLECTION = 0.002;
/** Two normals look the same way when the cosine between them is above this. */
constexpr double SAME_WAY = 0.999;

gp_XYZ xyz(const kernel::Vec3 &v) { return {v.x, v.y, v.z}; }

/** The way a flat face looks out of the solid; a zero vector for one that is not flat. */
gp_XYZ looks(const TopoDS_Face &face) {
    const BRepAdaptor_Surface surface(face);
    if (surface.GetType() != GeomAbs_Plane)
        return {0, 0, 0};
    const gp_Ax3 axes = surface.Plane().Position();
    gp_XYZ normal = axes.Direction().XYZ();
    if (!axes.Direct())
        normal.Reverse();
    if (face.Orientation() == TopAbs_REVERSED)
        normal.Reverse();
    return normal;
}

using Ancestors = NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>;

/** Whether the walls of an inner loop end at a face that looks the same way as the face: a recess or a boss. */
bool recessed(const TopoDS_Shape &wire, const TopoDS_Face &face, const gp_XYZ &normal, const Ancestors &faces_of) {
    for (TopoDS_Iterator edges(wire); edges.More(); edges.Next())
        for (const auto &wall : faces_of.FindFromKey(edges.Value())) {
            if (wall.IsSame(face))
                continue;
            const auto wall_edges = kernel::parts(wall, TopAbs_EDGE);
            for (int e = 1; e <= wall_edges.Extent(); ++e)
                for (const auto &beyond : faces_of.FindFromKey(wall_edges(e)))
                    if (!beyond.IsSame(wall) && !beyond.IsSame(face) && looks(TopoDS::Face(beyond)).Dot(normal) > SAME_WAY)
                        return true;
        }
    return false;
}

} // namespace

kernel::Result<std::vector<kernel::FaceEdge>> kernel::face_edges(const Shape &shape, std::uint32_t number, const Plane &plane) {
    return guarded([&]() -> Result<std::vector<FaceEdge>> {
        const auto &solid = shape.content().shape;
        const auto faces = parts(solid, TopAbs_FACE), edges = parts(solid, TopAbs_EDGE);
        if (number < 1 || number > static_cast<std::uint32_t>(faces.Extent()))
            return Failure{Error::bad_input, "The shape has no face " + std::to_string(number) + "."};
        const TopoDS_Face &face = TopoDS::Face(faces(static_cast<int>(number)));
        const gp_XYZ normal = looks(face);
        if (normal.Modulus() < 0.5)
            return Failure{Error::bad_input, "The face is not flat."};
        Ancestors faces_of;
        TopExp::MapShapesAndAncestors(solid, TopAbs_EDGE, TopAbs_FACE, faces_of);
        const gp_XYZ origin = xyz(plane.origin), x = xyz(plane.x_axis).Normalized(), y = xyz(plane.normal).Normalized().Crossed(x);
        const TopoDS_Wire outer = BRepTools::OuterWire(face);
        std::vector<FaceEdge> out;
        for (TopoDS_Iterator wires(face); wires.More(); wires.Next()) {
            const bool engraved = !wires.Value().IsSame(outer) && recessed(wires.Value(), face, normal, faces_of);
            for (TopoDS_Iterator it(wires.Value()); it.More(); it.Next()) {
                const TopoDS_Edge &edge = TopoDS::Edge(it.Value());
                if (BRep_Tool::Degenerated(edge))
                    continue;
                FaceEdge one{.shadow = shadow_of(edge, plane), .edge = static_cast<std::uint32_t>(edges.FindIndex(edge)), .engraved = engraved};
                if (one.shadow.form == Shadow::Form::curve) { // as many points as it needs
                    const BRepAdaptor_Curve curve(edge);
                    const GCPnts_QuasiUniformDeflection fine(curve, DEFLECTION);
                    one.shadow.numbers.clear();
                    for (int i = 1; fine.IsDone() && i <= fine.NbPoints(); ++i) {
                        const gp_XYZ p = fine.Value(i).XYZ() - origin;
                        one.shadow.numbers.insert(one.shadow.numbers.end(), {p.Dot(x), p.Dot(y)});
                    }
                }
                if (one.shadow.form != Shadow::Form::point)
                    out.push_back(std::move(one));
            }
        }
        return out;
    });
}
