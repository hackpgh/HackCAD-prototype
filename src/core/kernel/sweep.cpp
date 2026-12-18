/**
 * @file
 * A profile moved along a path (R-FEAT-006).
 */
#include "core/kernel/history.h"
#include "core/kernel/inside.h"
#include "core/kernel/outline.h"
#include "core/kernel/path.h"
#include "core/kernel/trace.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRep_Builder.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp.hxx>
#include <BRepLib.hxx>
#include <BRepLib_FindSurface.hxx>
#include <BRepOffsetAPI_MakePipeShell.hxx>
#include <GProp_GProps.hxx>
#include <GeomAPI_PointsToBSpline.hxx>
#include <Geom_BSplineCurve.hxx>
#include <NCollection_Array1.hxx>
#include <ShapeAnalysis_FreeBounds.hxx>
#include <ShapeBuild_ReShape.hxx>
#include <ShapeFix_Shape.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Solid.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Ax2.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace kernel {
namespace {

/** How far apart the points of a path laid on a face are, in mm. */
constexpr double STEP = 0.5;
/** An end of a sweep this close to a plane lies in it, in mm. */
constexpr double FLAT = 1e-4;

Vec3 vec(const gp_XYZ &p) { return {p.X(), p.Y(), p.Z()}; }

/** The shape and face of a followed face. */
Result<std::pair<TopoDS_Shape, TopoDS_Shape>> surface_of(const Sweep &how) {
    const TopoDS_Shape &body = how.surface->content().shape;
    const auto faces = parts(body, TopAbs_FACE);
    if (how.face < 1 || static_cast<int>(how.face) > faces.Extent())
        return Failure{Error::lost_reference, "The face to follow is not there."};
    return std::pair{body, faces(static_cast<int>(how.face))};
}

/** A smooth curve through points, as a wire. */
Result<TopoDS_Wire> through(const std::vector<gp_Pnt> &points) {
    if (points.size() < 2)
        return Failure{Error::bad_input, "The path is too short."};
    NCollection_Array1<gp_Pnt> array(1, static_cast<int>(points.size()));
    for (std::size_t i = 0; i < points.size(); ++i)
        array(static_cast<int>(i) + 1) = points[i];
    const GeomAPI_PointsToBSpline fit(array, 3, 8, GeomAbs_C2, 1e-4);
    if (!fit.IsDone())
        return Failure{Error::kernel_failure, "The geometry kernel could not lay the path onto the face."};
    return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(fit.Curve())).Wire();
}

/** The path as the sweep follows it, and on a followed face the curve that holds the profile upright on it. */
struct Spine {
    TopoDS_Wire wire;
    std::optional<TopoDS_Wire> normals;
    bool closed = false;
    gp_Pnt start;
    gp_Vec tangent, up;
};

Result<Spine> spine_of(const Path &path, const Sweep &how, const std::optional<gp_Pnt> &nearby) {
    const auto chain = chain_of(path, nearby);
    if (!chain)
        return chain.failure();
    Spine spine;
    spine.closed = chain->closed;
    if (!how.surface) {
        spine.wire = chain->wire;
        const auto first = stations(*chain, chain->length);
        spine.start = first.front().point;
        spine.tangent = first.front().tangent;
        return spine;
    }
    const auto surface = surface_of(how);
    if (!surface)
        return surface.failure();
    const double step = std::max(STEP, chain->length / 2000);
    const auto laid = follow_face(*chain, surface->first, surface->second, step);
    if (!laid)
        return laid.failure();
    std::vector<gp_Pnt> above;
    for (std::size_t i = 0; i < laid->points.size(); ++i)
        above.push_back(laid->points[i].Translated(laid->normals[i] * 10));
    const auto wire = through(laid->points), upper = through(above);
    if (!wire)
        return wire.failure();
    if (!upper)
        return upper.failure();
    spine.wire = *wire;
    spine.normals = *upper;
    spine.start = laid->points.front();
    spine.tangent = gp_Vec(laid->points[0], laid->points[1]).Normalized();
    spine.up = laid->normals.front();
    return spine;
}

/**
 * The ends of a sweep the kernel made but could not close, which happens on a followed face: the faces in the first
 * and last outline of its sides.
 */
std::optional<std::pair<TopoDS_Face, TopoDS_Face>> capped(BRepOffsetAPI_MakePipeShell &pipe, const gp_Pnt &start) {
    const ShapeAnalysis_FreeBounds open(pipe.Shape(), 1e-6);
    std::vector<TopoDS_Face> ends;
    for (TopExp_Explorer wire(open.GetClosedWires(), TopAbs_WIRE); wire.More(); wire.Next()) {
        // Flat to within a few thousandths of a micrometre, which is more than the kernel takes as flat.
        const BRepLib_FindSurface flat(wire.Current(), FLAT, true);
        if (!flat.Found())
            return std::nullopt;
        const BRepBuilderAPI_MakeFace end(flat.Surface(), TopoDS::Wire(wire.Current()), true);
        if (!end.IsDone())
            return std::nullopt;
        ends.push_back(end.Face());
    }
    if (ends.size() != 2)
        return std::nullopt;
    const auto gap = [&](const TopoDS_Face &face) {
        const BRepExtrema_DistShapeShape found(BRepBuilderAPI_MakeVertex(start).Vertex(), face);
        return found.IsDone() ? found.Value() : 1e9;
    };
    if (gap(ends[1]) < gap(ends[0]))
        std::swap(ends[0], ends[1]);
    return std::pair{ends[0], ends[1]};
}

/** The sides of a sweep and its ends, as a solid, healed; `healed` says what became of each face. */
TopoDS_Shape closed(const TopoDS_Shape &sides, const std::pair<TopoDS_Face, TopoDS_Face> &caps,
                    occ::handle<ShapeBuild_ReShape> &healed) {
    BRep_Builder builder;
    TopoDS_Shell shell;
    builder.MakeShell(shell);
    for (TopExp_Explorer face(sides, TopAbs_FACE); face.More(); face.Next())
        builder.Add(shell, face.Current());
    builder.Add(shell, caps.first);
    builder.Add(shell, caps.second);
    shell.Closed(true);
    TopoDS_Solid solid;
    builder.MakeSolid(solid);
    builder.Add(solid, shell);
    // The edges of the ends lie up to FLAT from their plane, and the ends may face the wrong way.
    ShapeFix_Shape fix(solid);
    fix.Perform();
    healed = fix.Context();
    return fix.Shape();
}

/** Sweeps one outline: its sides from its pieces. */
Result<Made> piped(const Spine &spine, const Drawn &outline, std::uint32_t number, const Sweep &how, const gp_Ax2 &held) {
    // On a face the profile is held by the curve above the path; where the kernel cannot do that, it turns with the path.
    const bool by_normals = spine.normals.has_value();
    std::optional<BRepOffsetAPI_MakePipeShell> tried;
    std::optional<std::pair<TopoDS_Face, TopoDS_Face>> caps;
    occ::handle<ShapeBuild_ReShape> healed;
    TopoDS_Shape made;
    for (const bool held_up : {by_normals, false}) {
        tried.emplace(spine.wire);
        BRepOffsetAPI_MakePipeShell &pipe = *tried;
        pipe.SetTransitionMode(BRepBuilderAPI_RightCorner);
        if (held_up)
            pipe.SetMode(*spine.normals, true, BRepFill_NoContact);
        else if (how.upright && !by_normals)
            pipe.SetMode(held);
        else
            pipe.SetMode(false);
        pipe.Add(outline.wire, false, false);
        pipe.Build();
        if (pipe.IsDone() && pipe.MakeSolid()) {
            made = pipe.Shape();
            break;
        }
        if (pipe.IsDone() && !spine.closed && (caps = capped(pipe, spine.start))) {
            made = closed(pipe.Shape(), *caps, healed);
            break;
        }
        tried.reset();
        if (!by_normals)
            break;
    }
    if (!tried)
        return Failure{Error::kernel_failure, "The geometry kernel could not move the profile along the path."};
    BRepOffsetAPI_MakePipeShell &pipe = *tried;
    if (made.ShapeType() == TopAbs_SOLID) {
        TopoDS_Solid solid = TopoDS::Solid(made);
        BRepLib::OrientClosedSolid(solid);
        made = solid;
    }
    const auto good = checked(made);
    if (!good)
        return Failure{Error::self_crossing, "The swept profile runs into itself."};
    const auto now = [&](const TopoDS_Shape &face) { return healed.IsNull() ? face : healed->Value(face); };
    Trace trace(good->content().shape);
    for (std::size_t i = 0; i < outline.edges.size(); ++i)
        for (const auto &side : pipe.Generated(outline.edges[i]))
            trace.add(now(side), {From::What::piece, number, static_cast<std::uint32_t>(i)});
    if (!spine.closed) {
        trace.add(now(caps ? TopoDS_Shape(caps->first) : pipe.FirstShape()), {From::What::start, 0, 0});
        trace.add(now(caps ? TopoDS_Shape(caps->second) : pipe.LastShape()), {From::What::end, 0, 0});
    }
    return Made{*good, std::move(trace).faces()};
}

/** What the faces of a cut come from, in terms of what its operands came from. */
Made through_cut(const Made &cut, const Made &first, const Made &second) {
    Made made{cut.shape, {}};
    for (const auto &froms : cut.faces) {
        std::vector<From> all;
        for (const From &from : froms) {
            const Made &operand = from.operand == 0 ? first : second;
            if (from.what == From::What::face && from.number >= 1 && from.number <= operand.faces.size())
                all.insert(all.end(), operand.faces[from.number - 1].begin(), operand.faces[from.number - 1].end());
        }
        std::sort(all.begin(), all.end());
        all.erase(std::unique(all.begin(), all.end()), all.end());
        made.faces.push_back(std::move(all));
    }
    return made;
}

} // namespace

Result<Made> sweep_traced(const Profile &profile, const Path &path, const Sweep &how) {
    return guarded([&]() -> Result<Made> {
        const auto plane = plane_of(profile.plane);
        if (!plane)
            return Failure{Error::bad_input, "The plane of the profile needs an x axis and a normal that differ."};
        std::vector<std::vector<TopoDS_Edge>> pieces;
        const auto face = face_of(profile, *plane, pieces);
        if (!face)
            return face.failure();
        GProp_GProps area;
        BRepGProp::SurfaceProperties(*face, area);
        const auto spine = spine_of(path, how, area.CentreOfMass());
        if (!spine)
            return spine.failure();

        // How far the profile reaches from the path, across it.
        double reach = 0;
        for (TopExp_Explorer edges(*face, TopAbs_EDGE); edges.More(); edges.Next()) {
            const BRepAdaptor_Curve curve(TopoDS::Edge(edges.Current()));
            for (int i = 0; i <= 32; ++i) {
                const gp_Vec v(spine->start,
                               curve.Value(curve.FirstParameter() + (curve.LastParameter() - curve.FirstParameter()) * i / 32));
                reach = std::max(reach, (v - spine->tangent * v.Dot(spine->tangent)).Magnitude());
            }
        }
        if (!spine->normals) {
            const auto chain = chain_of(path, area.CentreOfMass());
            if (const auto at = too_tight(*chain, reach))
                return Failure{Error::path_too_tight,
                               "The path bends more tightly than the profile allows " +
                                   std::to_string(std::lround(*at * 100) / 100.0) + " mm from its start.",
                               *at};
        }

        const gp_Ax2 held(spine->start, plane->Axis().Direction(), plane->XAxis().Direction());
        const auto outer = wire_of(profile.outer, *plane);
        if (!outer)
            return outer.failure();
        auto made = piped(*spine, *outer, 0, how, held);
        if (!made)
            return made.failure();
        for (std::size_t i = 0; i < profile.holes.size(); ++i) {
            const auto hole = wire_of(profile.holes[i], *plane);
            if (!hole)
                return hole.failure();
            const auto inside = piped(*spine, *hole, static_cast<std::uint32_t>(i + 1), how, held);
            if (!inside)
                return inside.failure();
            const auto cut = combine_traced(Boolean::cut, made->shape, inside->shape);
            if (!cut)
                return cut.failure();
            made = through_cut(*cut, *made, *inside);
        }
        return made;
    });
}

Result<Profile> round_profile(const Path &path, double diameter, const Sweep &how) {
    return guarded([&]() -> Result<Profile> {
        if (!usable(diameter) || diameter <= 2 * SHORTEST)
            return Failure{Error::bad_input, "The diameter must be more than 0."};
        const auto spine = spine_of(path, how, std::nullopt);
        if (!spine)
            return spine.failure();
        gp_Vec x = how.surface ? spine->up : gp_Vec(gp_Dir(spine->tangent.XYZ())).Crossed(gp_Vec(0, 0, 1));
        if (x.Magnitude() < 1e-6)
            x = gp_Vec(1, 0, 0);
        x.Normalize();
        return Profile{{Circle{{0, 0}, diameter / 2}}, {}, Plane{vec(spine->start.XYZ()), vec(x.XYZ()), vec(spine->tangent.XYZ())}};
    });
}

Result<std::vector<Vec3>> followed(const Path &path, const Sweep &how, double step) {
    return guarded([&]() -> Result<std::vector<Vec3>> {
        if (!how.surface)
            return Failure{Error::bad_input, "No face to follow."};
        const auto chain = chain_of(path);
        if (!chain)
            return chain.failure();
        const auto surface = surface_of(how);
        if (!surface)
            return surface.failure();
        const auto laid = follow_face(*chain, surface->first, surface->second, step);
        if (!laid)
            return laid.failure();
        std::vector<Vec3> points;
        for (const gp_Pnt &p : laid->points)
            points.push_back(vec(p.XYZ()));
        return points;
    });
}

Result<double> distance_to(const Shape &shape, const Vec3 &point) {
    return guarded([&]() -> Result<double> {
        const BRepExtrema_DistShapeShape found(BRepBuilderAPI_MakeVertex(gp_Pnt(point.x, point.y, point.z)).Vertex(),
                                               shape.content().shape);
        if (!found.IsDone())
            return Failure{Error::kernel_failure, "The distance could not be measured."};
        return found.Value();
    });
}

} // namespace kernel
