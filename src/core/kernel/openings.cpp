/**
 * @file
 * Filling an opening of a body with a new one: a diffuser (R-FEAT-033).
 *
 * The fill is the slab under the whole face the opening is in, less the body and less a thin slab along each side of the
 * opening: what is left of the slab in the opening follows the surface, and its sides keep the inset from those of the
 * opening, whichever way they run through the wall.
 */
#include "core/kernel/openings.h"

#include "core/kernel/inside.h"
#include "core/kernel/trace.h"

#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepBndLib.hxx>
#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp_Face.hxx>
#include <BRepLib.hxx>
#include <BRepOffsetAPI_MakeThickSolid.hxx>
#include <BRepTools.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <GeomAPI_ProjectPointOnSurf.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom_Surface.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_List.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace {

using kernel::Error;
using kernel::Failure;
using kernel::From;
using Ancestors = NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher>;

/** A point on a face and the way the face looks out of its solid there. */
struct Spot {
    gp_Pnt point;
    gp_Vec normal;
};

/** The face whose opening the edge runs round, and the wire of that opening. */
struct Opening {
    TopoDS_Face wall;
    TopoDS_Wire hole;
};

std::optional<Opening> opening_of(const TopoDS_Shape &edge, const Ancestors &faces_of) {
    for (const auto &one : faces_of.FindFromKey(edge)) {
        const TopoDS_Face face = TopoDS::Face(one);
        const TopoDS_Wire outer = BRepTools::OuterWire(face);
        for (TopExp_Explorer wires(face, TopAbs_WIRE); wires.More(); wires.Next()) {
            if (wires.Current().IsSame(outer))
                continue;
            for (TopExp_Explorer edges(wires.Current(), TopAbs_EDGE); edges.More(); edges.Next())
                if (edges.Current().IsSame(edge))
                    return Opening{face, TopoDS::Wire(wires.Current())};
        }
    }
    return std::nullopt;
}

/** The spot of a face at the parameters, its normal of length 1. */
Spot spot_at(const TopoDS_Face &face, double u, double v) {
    BRepGProp_Face surface(face);
    Spot spot;
    surface.Normal(u, v, spot.point, spot.normal);
    if (spot.normal.Magnitude() > 1e-12)
        spot.normal.Normalize();
    return spot;
}

/** The spot in the middle of the parameters of a face. */
Spot middle(const TopoDS_Face &face) {
    double u0 = 0, u1 = 0, v0 = 0, v1 = 0;
    BRepTools::UVBounds(face, u0, u1, v0, v1);
    return spot_at(face, (u0 + u1) / 2, (v0 + v1) / 2);
}

/** The spot of the wall half way along the edge. */
Spot on_edge(const TopoDS_Edge &edge, const TopoDS_Face &wall) {
    double first = 0, last = 0;
    const auto curve = BRep_Tool::CurveOnSurface(edge, wall, first, last);
    const gp_Pnt2d uv = curve->Value((first + last) / 2);
    return spot_at(wall, uv.X(), uv.Y());
}

bool inside(const TopoDS_Shape &solid, const gp_Pnt &point) {
    BRepClass3d_SolidClassifier classifier(solid, point, 1e-7);
    return classifier.State() == TopAbs_IN;
}

/** The solid with its faces turned outwards: a thickened open face can come out inside out. */
TopoDS_Shape outwards(const TopoDS_Shape &shape) {
    if (shape.ShapeType() != TopAbs_SOLID)
        return shape;
    TopoDS_Solid solid = TopoDS::Solid(shape);
    BRepLib::OrientClosedSolid(solid);
    return solid;
}

/** The face made `distance` thick towards the side `way` of the spot (-1 against its normal, 1 along it). */
std::optional<TopoDS_Shape> thickened(const TopoDS_Face &face, double distance, const Spot &at, double way) {
    const gp_Pnt probe = at.point.Translated(at.normal * (way * distance / 2));
    for (const double sign : {-1.0, 1.0}) {
        BRepOffsetAPI_MakeThickSolid make;
        make.MakeThickSolidBySimple(face, sign * distance);
        if (!make.IsDone())
            continue;
        const auto solid = outwards(make.Shape());
        if (inside(solid, probe))
            return solid;
    }
    return std::nullopt;
}

/** The side face made longer across the wall, which runs along `across`, by `by` at both ends. */
TopoDS_Face lengthened(const TopoDS_Face &side, const gp_Vec &across, double by) {
    double u0 = 0, u1 = 0, v0 = 0, v1 = 0;
    BRepTools::UVBounds(side, u0, u1, v0, v1);
    const BRepAdaptor_Surface surface(side);
    gp_Pnt point;
    gp_Vec du, dv;
    surface.D1((u0 + u1) / 2, (v0 + v1) / 2, point, du, dv);
    const auto along = [&](const gp_Vec &d) { return d.Magnitude() < 1e-12 ? 0.0 : std::abs(d.Dot(across)) / d.Magnitude(); };
    const bool v = along(dv) >= along(du);
    TopoDS_Face longer;
    BRepLib::ExtendFace(side, by, !v, !v, v, v, longer);
    return longer.IsNull() ? side : longer;
}

/** What a face of an operand of the cut became. */
NCollection_List<TopoDS_Shape> images(BRepAlgoAPI_Cut &cut, const TopoDS_Shape &face) {
    NCollection_List<TopoDS_Shape> now;
    if (cut.IsDeleted(face))
        return now;
    now = cut.Modified(face);
    if (now.IsEmpty())
        now.Append(face);
    return now;
}

/** The solid of the cut nearest to the edge, if it is no further than `within`. */
std::optional<TopoDS_Shape> nearest(const TopoDS_Shape &cut, const TopoDS_Shape &edge, double within) {
    std::optional<TopoDS_Shape> best;
    double least = std::numeric_limits<double>::max();
    for (TopExp_Explorer solids(cut, TopAbs_SOLID); solids.More(); solids.Next()) {
        BRepExtrema_DistShapeShape distance(solids.Current(), edge);
        if (distance.IsDone() && distance.Value() < least) {
            least = distance.Value();
            best = solids.Current();
        }
    }
    return least <= within ? best : std::nullopt;
}

double extent(const TopoDS_Shape &shape) {
    Bnd_Box box;
    BRepBndLib::Add(shape, box);
    return box.IsVoid() ? 0 : std::sqrt(box.SquareExtent());
}

} // namespace

kernel::Result<kernel::Made> kernel::filled_opening(const Shape &body, const Fill &how) {
    return guarded([&]() -> Result<Made> {
        if (!(how.thickness > 0) || !(how.inset >= 0) || !usable(how.thickness) || !usable(how.inset))
            return Failure{Error::bad_input, "A diffuser needs a thickness above 0 and an inset of 0 or more."};
        const TopoDS_Shape &solid = body.content().shape;
        const auto edges = parts(solid, TopAbs_EDGE);
        if (how.edge < 1 || how.edge > static_cast<std::uint32_t>(edges.Extent()))
            return Failure{Error::lost_reference, "The edge of the opening is not there."};
        const TopoDS_Edge picked = TopoDS::Edge(edges(static_cast<int>(how.edge)));
        Ancestors faces_of;
        TopExp::MapShapesAndAncestors(solid, TopAbs_EDGE, TopAbs_FACE, faces_of);
        const auto opening = opening_of(picked, faces_of);
        if (!opening)
            return Failure{Error::not_closed_opening, "Pick the edge of a closed opening."};
        const Spot at = on_edge(picked, opening->wall);

        // The slab under the whole face, with the opening filled.
        TopoDS_Face whole = TopoDS::Face(opening->wall.EmptyCopied());
        BRep_Builder().Add(whole, BRepTools::OuterWire(opening->wall));
        const auto slab = thickened(whole, how.thickness, at, -1);
        if (!slab)
            return Failure{Error::kernel_failure, "The surface of the opening cannot be made thick."};

        // A thin slab along each side of the opening, long enough to reach through the slab under the face.
        NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> sides;
        for (TopExp_Explorer round(opening->hole, TopAbs_EDGE); round.More(); round.Next())
            for (const auto &face : faces_of.FindFromKey(round.Current()))
                if (!face.IsSame(opening->wall))
                    sides.Add(face);
        std::vector<TopoDS_Shape> insets;
        if (how.inset > 0)
            for (int i = 1; i <= sides.Extent(); ++i) {
                const TopoDS_Face side = TopoDS::Face(sides(i));
                const auto inset = thickened(lengthened(side, at.normal, how.thickness + 1), how.inset, middle(side), 1);
                if (!inset)
                    return Failure{Error::kernel_failure, "A side of the opening cannot be moved in by the inset."};
                insets.push_back(*inset);
            }

        BRepAlgoAPI_Cut cut;
        NCollection_List<TopoDS_Shape> arguments, tools;
        arguments.Append(*slab);
        tools.Append(solid);
        for (const auto &inset : insets)
            tools.Append(inset);
        cut.SetArguments(arguments);
        cut.SetTools(tools);
        cut.Build();
        if (!cut.IsDone())
            return Failure{Error::kernel_failure, "The diffuser cannot be cut to the opening."};
        const auto piece = nearest(cut.Shape(), picked, how.inset + 0.01);
        if (!piece)
            return Failure{Error::nothing_left, "The inset leaves nothing of the diffuser: make it smaller than half the opening."};
        if (extent(*piece) > extent(opening->hole) + 2 * (how.thickness + 1))
            return Failure{Error::bad_input, "The diffuser is thicker than the wall round the opening: make it thinner."};

        Trace trace(*piece);
        const auto surface = BRep_Tool::Surface(opening->wall);
        const auto slab_faces = parts(*slab, TopAbs_FACE);
        for (int i = 1; i <= slab_faces.Extent(); ++i) {
            const Spot probe = middle(TopoDS::Face(slab_faces(i)));
            GeomAPI_ProjectPointOnSurf onto(probe.point, surface);
            const bool top = onto.NbPoints() > 0 && onto.LowerDistance() < 1e-4;
            for (const auto &face : images(cut, slab_faces(i)))
                trace.add(face, {top ? From::What::start : From::What::end, 0, 0});
        }
        for (std::size_t i = 0; i < insets.size(); ++i) {
            const auto faces = parts(insets[i], TopAbs_FACE);
            for (int f = 1; f <= faces.Extent(); ++f)
                for (const auto &face : images(cut, faces(f)))
                    trace.add(face, {From::What::piece, 0, static_cast<std::uint32_t>(i + 1)});
        }
        const auto body_faces = parts(solid, TopAbs_FACE);
        for (int f = 1; f <= body_faces.Extent(); ++f) {
            const int side = sides.FindIndex(body_faces(f));
            for (const auto &face : images(cut, body_faces(f)))
                trace.add(face, side > 0 ? From{From::What::piece, 0, static_cast<std::uint32_t>(side)}
                                         : From{From::What::face, 0, static_cast<std::uint32_t>(f)});
        }
        const auto made = checked(*piece);
        if (!made)
            return made.failure();
        return Made{*made, std::move(trace).faces()};
    });
}
