/**
 * @file
 * What the tools that pick edges ask of a shape: chains of smoothly joined edges, inside edges, the room beside an edge, and
 * how smoothly a face joins its neighbours.
 */
#include "core/kernel/inside.h"
#include "core/kernel/rounds.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp_Face.hxx>
#include <BRep_Tool.hxx>
#include <ChFi3d.hxx>
#include <Geom2d_Curve.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_List.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

using kernel::Error;
using kernel::Failure;

/** The largest kink between edges of one chain, in radians (R-FEAT-010 C4). */
const double CHAIN_KINK = 0.1 * std::numbers::pi / 180;

/** Where an edge runs away from one of its corners, of length 1; nothing where it has no direction there. */
std::optional<gp_Vec> away_from(const TopoDS_Edge &edge, const TopoDS_Vertex &corner) {
    if (BRep_Tool::Degenerated(edge))
        return std::nullopt;
    const BRepAdaptor_Curve curve(edge);
    const double at = BRep_Tool::Parameter(corner, edge);
    gp_Vec along = curve.DN(at, 1);
    if (along.Magnitude() < 1e-12)
        return std::nullopt;
    along.Normalize();
    const bool at_end = std::abs(at - curve.LastParameter()) < std::abs(at - curve.FirstParameter());
    return at_end ? -along : along;
}

/** Checks a number of an edge. */
std::optional<Failure> no_edge(const NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> &all, std::uint32_t edge) {
    if (edge < 1 || edge > static_cast<std::uint32_t>(all.Extent()))
        return Failure{Error::bad_input, "The shape has no edge " + std::to_string(edge) + "."};
    return std::nullopt;
}

} // namespace

kernel::Result<std::vector<std::uint32_t>> kernel::tangent_chain(const Shape &shape, std::uint32_t edge) {
    return guarded([&]() -> Result<std::vector<std::uint32_t>> {
        const auto &solid = shape.content().shape;
        const auto all = parts(solid, TopAbs_EDGE);
        if (const auto wrong = no_edge(all, edge))
            return *wrong;
        NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher> at;
        TopExp::MapShapesAndAncestors(solid, TopAbs_VERTEX, TopAbs_EDGE, at);
        std::set<std::uint32_t> chain{edge};
        std::vector<std::uint32_t> open{edge};
        while (!open.empty()) {
            const TopoDS_Edge current = TopoDS::Edge(all(static_cast<int>(open.back())));
            open.pop_back();
            for (TopExp_Explorer corners(current, TopAbs_VERTEX); corners.More(); corners.Next()) {
                const TopoDS_Vertex corner = TopoDS::Vertex(corners.Current());
                const auto out = away_from(current, corner);
                if (!out)
                    continue;
                for (const auto &other : at.FindFromKey(corner)) {
                    const auto number = static_cast<std::uint32_t>(all.FindIndex(other));
                    if (number == 0 || chain.contains(number) || other.IsSame(current))
                        continue;
                    const auto on = away_from(TopoDS::Edge(other), corner);
                    if (on && out->Angle(-*on) <= CHAIN_KINK) {
                        chain.insert(number);
                        open.push_back(number);
                    }
                }
            }
        }
        return std::vector<std::uint32_t>(chain.begin(), chain.end());
    });
}

kernel::Result<std::vector<std::uint32_t>> kernel::inside_edges(const Shape &shape) {
    return guarded([&]() -> Result<std::vector<std::uint32_t>> {
        const auto &solid = shape.content().shape;
        const auto all = parts(solid, TopAbs_EDGE);
        NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher> sides;
        TopExp::MapShapesAndAncestors(solid, TopAbs_EDGE, TopAbs_FACE, sides);
        std::vector<std::uint32_t> inside;
        for (int i = 1; i <= all.Extent(); ++i) {
            const TopoDS_Edge &edge = TopoDS::Edge(all(i));
            const auto &faces = sides.FindFromKey(edge);
            if (BRep_Tool::Degenerated(edge) || faces.Size() != 2 || faces.First().IsSame(faces.Last()))
                continue;
            const auto type = ChFi3d::DefineConnectType(edge, TopoDS::Face(faces.First()), TopoDS::Face(faces.Last()),
                                                        std::sin(CHAIN_KINK), false);
            if (type == ChFiDS_Concave)
                inside.push_back(static_cast<std::uint32_t>(i));
        }
        return inside;
    });
}

kernel::Result<double> kernel::room_beside(const Shape &shape, std::uint32_t edge) {
    return guarded([&]() -> Result<double> {
        const auto &solid = shape.content().shape;
        const auto all = parts(solid, TopAbs_EDGE);
        if (const auto wrong = no_edge(all, edge))
            return *wrong;
        const TopoDS_Edge &it = TopoDS::Edge(all(static_cast<int>(edge)));
        NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher> sides;
        TopExp::MapShapesAndAncestors(solid, TopAbs_EDGE, TopAbs_FACE, sides);
        double room = std::numeric_limits<double>::infinity();
        for (const auto &face : sides.FindFromKey(it))
            for (TopExp_Explorer others(face, TopAbs_EDGE); others.More(); others.Next()) {
                const TopoDS_Edge &other = TopoDS::Edge(others.Current());
                TopoDS_Vertex common;
                if (other.IsSame(it) || BRep_Tool::Degenerated(other) || TopExp::CommonVertex(it, other, common))
                    continue;
                BRepExtrema_DistShapeShape distance(it, other);
                if (distance.IsDone())
                    room = std::min(room, distance.Value());
            }
        if (!std::isfinite(room))
            return Failure{Error::bad_input, "Edge " + std::to_string(edge) + " has no other edge beside it."};
        return room;
    });
}

kernel::Result<kernel::Seam> kernel::seam_of(const Shape &shape, std::uint32_t face, int points) {
    return guarded([&]() -> Result<Seam> {
        const auto &solid = shape.content().shape;
        const auto faces = parts(solid, TopAbs_FACE);
        if (face < 1 || face > static_cast<std::uint32_t>(faces.Extent()) || points < 1)
            return Failure{Error::bad_input, "The shape has no face " + std::to_string(face) + "."};
        const TopoDS_Face &it = TopoDS::Face(faces(static_cast<int>(face)));
        NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher> sides;
        TopExp::MapShapesAndAncestors(solid, TopAbs_EDGE, TopAbs_FACE, sides);
        // Where a point of an edge lies on a face, and the outward normal there.
        const auto on = [](const TopoDS_Edge &edge, const TopoDS_Face &side, double at, gp_Pnt &point, gp_Vec &normal) {
            double first = 0, last = 0;
            const auto curve = BRep_Tool::CurveOnSurface(edge, side, first, last);
            const gp_Pnt2d uv = curve->Value(at);
            BRepGProp_Face(side).Normal(uv.X(), uv.Y(), point, normal);
            normal.Normalize();
        };
        Seam seam;
        for (TopExp_Explorer edges(it, TopAbs_EDGE); edges.More(); edges.Next()) {
            const TopoDS_Edge &edge = TopoDS::Edge(edges.Current());
            if (BRep_Tool::Degenerated(edge))
                continue;
            for (const auto &side : sides.FindFromKey(edge)) {
                if (side.IsSame(it))
                    continue;
                double first = 0, last = 0;
                BRep_Tool::Range(edge, first, last);
                for (int i = 0; i < points; ++i) {
                    const double at = first + (last - first) * (i + 0.5) / points;
                    gp_Pnt here, there;
                    gp_Vec mine, theirs;
                    on(edge, it, at, here, mine);
                    on(edge, TopoDS::Face(side), at, there, theirs);
                    seam.angle = std::max(seam.angle, mine.Angle(theirs) * 180 / std::numbers::pi);
                    seam.gap = std::max(seam.gap, here.Distance(there));
                }
            }
        }
        return seam;
    });
}
