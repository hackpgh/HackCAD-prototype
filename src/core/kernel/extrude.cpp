/**
 * @file
 * From flat outlines to a solid.
 */
#include "core/kernel/inside.h"
#include "core/kernel/outline.h"
#include "core/kernel/trace.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepLib.hxx>
#include <BRepOffsetAPI_MakeOffset.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <ElSLib.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <LocOpe_DPrism.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Solid.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Circ.hxx>
#include <gp_Pln.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace kernel {
namespace {

/** The distance at which an extrude is no solid, in mm. */
constexpr double FLAT = 0.001;


/** The same profile seen from the other side of its plane: its y is turned round, so that it lies where it was. */
Profile turned_over(Profile profile) {
    const auto flip = [](Point2 &p) { p.y = -p.y; };
    const auto flip_all = [&](Outline &outline) {
        for (Curve &curve : outline)
            std::visit(
                [&](auto &piece) {
                    if constexpr (std::is_same_v<std::decay_t<decltype(piece)>, Line>) {
                        flip(piece.from);
                        flip(piece.to);
                    } else if constexpr (std::is_same_v<std::decay_t<decltype(piece)>, Arc>) {
                        flip(piece.from);
                        flip(piece.through);
                        flip(piece.to);
                    } else {
                        flip(piece.centre);
                    }
                },
                curve);
    };
    flip_all(profile.outer);
    for (auto &hole : profile.holes)
        flip_all(hole);
    auto &normal = profile.plane.normal;
    normal = {-normal.x, -normal.y, -normal.z};
    return profile;
}

/** Whether a face is still there when it is made smaller all round by `inset` mm. */
bool still_there(const TopoDS_Face &face, double inset) {
    BRepOffsetAPI_MakeOffset smaller(face, GeomAbs_Intersection);
    smaller.Perform(-inset);
    return smaller.IsDone() && !smaller.Shape().IsNull() && parts(smaller.Shape(), TopAbs_EDGE).Extent() > 0;
}

/** How far a profile goes with a taper before its sides meet; nothing when they do not meet before `distance`. */
std::optional<double> closing(const TopoDS_Face &face, double distance, double angle) {
    const double slope = std::tan(angle);
    if (still_there(face, distance * slope))
        return std::nullopt;
    double reached = 0, closed = distance;
    while (closed - reached > 1e-5) {
        const double middle = (reached + closed) / 2;
        (still_there(face, middle * slope) ? reached : closed) = middle;
    }
    return reached;
}

/** The extrude of a profile with a taper, straight out of the plane, the direction of its normal. */
Result<Made> tapered(const Profile &profile, double distance, double taper) {
    const auto plane = plane_of(profile.plane);
    if (!plane)
        return Failure{Error::bad_input, "The plane of the profile needs an x axis and a normal that differ."};
    std::vector<std::vector<TopoDS_Edge>> pieces;
    const auto face = face_of(profile, *plane, pieces);
    if (!face)
        return face.failure();
    const double angle = taper * std::numbers::pi / 180;
    if (taper > 0)
        if (const auto closes = closing(*face, distance, angle))
            return Failure{Error::taper_closes, "The sides meet before the end.", std::round(*closes * 1000) / 1000};
    LocOpe_DPrism prism(*face, distance / std::cos(angle), angle);
    if (!prism.IsDone())
        return Failure{Error::kernel_failure, "The kernel could not make the tapered sides."};
    const auto good = checked(prism.Shape());
    if (!good)
        return good.failure();
    Trace trace(good->content().shape);
    for (std::size_t outline = 0; outline < pieces.size(); ++outline)
        for (std::size_t i = 0; i < pieces[outline].size(); ++i)
            for (const auto &side : prism.Shapes(pieces[outline][i]))
                trace.add(side, {From::What::piece, static_cast<std::uint32_t>(outline), static_cast<std::uint32_t>(i)});
    // The caps are the flat faces that lie in the plane of the profile and in that of its end.
    const auto faces = parts(good->content().shape, TopAbs_FACE);
    for (int i = 1; i <= faces.Extent(); ++i) {
        const BRepAdaptor_Surface surface(TopoDS::Face(faces(i)));
        if (surface.GetType() != GeomAbs_Plane || !surface.Plane().Axis().IsParallel(plane->Axis(), 1e-9))
            continue;
        const double height = gp_Vec(plane->Location(), surface.Plane().Location()).Dot(plane->Axis().Direction());
        if (std::abs(height) < 1e-6)
            trace.add(faces(i), {From::What::start, 0, 0});
        else if (std::abs(height - distance) < 1e-6)
            trace.add(faces(i), {From::What::end, 0, 0});
    }
    return Made{*good, std::move(trace).faces()};
}

} // namespace

Result<Shape> extrude(const Profile &profile, const Vec3 &direction, double distance) {
    const auto made = extrude_traced(profile, direction, distance);
    return made ? Result<Shape>(made->shape) : made.failure();
}

Result<Made> extrude_traced(const Profile &profile, const Vec3 &direction, double distance, double taper) {
    return guarded([&]() -> Result<Made> {
        const auto plane = plane_of(profile.plane);
        if (!plane)
            return Failure{Error::bad_input, "The plane of the profile needs an x axis and a normal that differ."};
        if (!is_direction(direction) || !usable(distance))
            return Failure{Error::bad_input, "The direction or the distance cannot be used."};

        const gp_Dir along(direction.x, direction.y, direction.z);
        const double steepness = std::abs(along.Dot(plane->Axis().Direction()));
        if (steepness < 1e-9)
            return Failure{Error::direction_in_plane, "The direction runs along the profile instead of out of it."};
        if (distance <= FLAT || distance * steepness <= FLAT)
            return Failure{Error::zero_distance, "The distance must make a solid thicker than 0.001 mm."};
        if (!(std::abs(taper) <= 45))
            return Failure{Error::bad_input, "The taper must be from -45° to 45°."};
        if (std::abs(taper) > 1e-9) {
            if (steepness < 1 - 1e-9)
                return Failure{Error::bad_input, "A tapered extrude goes straight out of the plane of its profile."};
            return along.Dot(plane->Axis().Direction()) > 0 ? tapered(profile, distance, taper)
                                                            : tapered(turned_over(profile), distance, taper);
        }

        std::vector<std::vector<TopoDS_Edge>> pieces;
        const auto face = face_of(profile, *plane, pieces);
        if (!face)
            return face.failure();
        BRepPrimAPI_MakePrism prism(*face, gp_Vec(along) * distance);
        TopoDS_Solid solid = TopoDS::Solid(prism.Shape());
        BRepLib::OrientClosedSolid(solid); // inside out when the direction goes below the plane
        const auto good = checked(solid);
        if (!good)
            return good.failure();

        Trace trace(good->content().shape);
        for (std::size_t outline = 0; outline < pieces.size(); ++outline)
            for (std::size_t i = 0; i < pieces[outline].size(); ++i)
                for (const auto &side : prism.Generated(pieces[outline][i]))
                    trace.add(side, {From::What::piece, static_cast<std::uint32_t>(outline), static_cast<std::uint32_t>(i)});
        trace.add(prism.FirstShape(), {From::What::start, 0, 0});
        trace.add(prism.LastShape(), {From::What::end, 0, 0});
        return Made{*good, std::move(trace).faces()};
    });
}

} // namespace kernel
