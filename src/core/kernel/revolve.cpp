/**
 * @file
 * A profile turned about an axis (R-FEAT-005).
 */
#include "core/kernel/history.h"
#include "core/kernel/inside.h"
#include "core/kernel/outline.h"
#include "core/kernel/trace.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepLib.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <ElSLib.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Shape.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Solid.hxx>
#include <gp_Ax1.hxx>
#include <gp_Lin.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pln.hxx>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <utility>
#include <variant>
#include <vector>

namespace kernel {
namespace {

/** Further than this from the axis is beside it, in mm. */
constexpr double BESIDE = 1e-6;

/** Points of an outline close enough together to tell on which sides of a line it lies. */
std::vector<Point2> samples(const Outline &outline) {
    constexpr int STEPS = 64;
    std::vector<Point2> points;
    for (const Curve &curve : outline) {
        if (const auto *line = std::get_if<Line>(&curve)) {
            points.push_back(line->from);
            points.push_back(line->to);
        } else if (const auto *circle = std::get_if<Circle>(&curve)) {
            for (int i = 0; i < STEPS; ++i) {
                const double turn = 2 * std::numbers::pi * i / STEPS;
                points.push_back({circle->centre.x + circle->radius * std::cos(turn),
                                  circle->centre.y + circle->radius * std::sin(turn)});
            }
        } else {
            // The arc through three points: its centre, then the way from `from` past `through` to `to`.
            const auto &arc = std::get<Arc>(curve);
            const double ax = arc.from.x, ay = arc.from.y, bx = arc.through.x, by = arc.through.y, cx = arc.to.x,
                         cy = arc.to.y;
            const double d = 2 * (ax * (by - cy) + bx * (cy - ay) + cx * (ay - by));
            if (std::abs(d) < 1e-12) {
                points.push_back(arc.from);
                points.push_back(arc.to);
                continue;
            }
            const double ux = ((ax * ax + ay * ay) * (by - cy) + (bx * bx + by * by) * (cy - ay) +
                               (cx * cx + cy * cy) * (ay - by)) / d;
            const double uy = ((ax * ax + ay * ay) * (cx - bx) + (bx * bx + by * by) * (ax - cx) +
                               (cx * cx + cy * cy) * (bx - ax)) / d;
            const double radius = std::hypot(ax - ux, ay - uy);
            const auto angle = [&](const Point2 &p) { return std::atan2(p.y - uy, p.x - ux); };
            const auto ahead = [](double from, double to) {
                const double turn = std::fmod(to - from, 2 * std::numbers::pi);
                return turn < 0 ? turn + 2 * std::numbers::pi : turn;
            };
            const double start = angle(arc.from), sweep_to = ahead(start, angle(arc.to));
            const bool forward = ahead(start, angle(arc.through)) <= sweep_to;
            const double span = forward ? sweep_to : sweep_to - 2 * std::numbers::pi;
            for (int i = 0; i <= STEPS; ++i) {
                const double at = start + span * i / STEPS;
                points.push_back({ux + radius * std::cos(at), uy + radius * std::sin(at)});
            }
        }
    }
    return points;
}

/**
 * The face a full turn made of a piece that touches the axis at one end: the kernel does not say which (it says it of
 * the other pieces), so it is the face through the middle of the piece. A piece on the axis makes none.
 */
std::vector<TopoDS_Shape> swept_by(const TopoDS_Shape &made, const TopoDS_Edge &piece, const gp_Pnt &origin,
                                   const gp_Dir &along) {
    const BRepAdaptor_Curve curve(piece);
    const gp_Pnt middle = curve.Value((curve.FirstParameter() + curve.LastParameter()) / 2);
    if (gp_Lin(origin, along).Distance(middle) < BESIDE)
        return {};
    const TopoDS_Vertex there = BRepBuilderAPI_MakeVertex(middle);
    std::vector<TopoDS_Shape> faces;
    for (TopExp_Explorer face(made, TopAbs_FACE); face.More(); face.Next()) {
        const BRepExtrema_DistShapeShape gap(there, face.Current());
        if (gap.IsDone() && gap.Value() < BESIDE)
            faces.push_back(face.Current());
    }
    return faces;
}

} // namespace

Result<Made> revolve_traced(const Profile &profile, const Axis &axis, double angle) {
    return guarded([&]() -> Result<Made> {
        const auto plane = plane_of(profile.plane);
        if (!plane)
            return Failure{Error::bad_input, "The plane of the profile needs an x axis and a normal that differ."};
        if (!is_direction(axis.direction) || !usable(axis.origin.x) || !usable(axis.origin.y) || !usable(axis.origin.z))
            return Failure{Error::bad_input, "The axis cannot be used."};
        if (!(angle > 0 && angle <= 360) || angle < 1e-6)
            return Failure{Error::bad_input, "The angle must be more than 0° and at most 360°."};

        const gp_Pnt origin(axis.origin.x, axis.origin.y, axis.origin.z);
        const gp_Dir along(axis.direction.x, axis.direction.y, axis.direction.z);
        const gp_Dir normal = plane->Axis().Direction();
        if (std::abs(along.Dot(normal)) > 1e-9 || std::abs(plane->Distance(origin)) > BESIDE)
            return Failure{Error::axis_not_in_plane, "The axis does not lie in the plane of the profile."};

        // Which side of the axis each point lies on, in the plane.
        const gp_Dir across = normal.Crossed(along);
        bool left = false, right = false;
        for (const Point2 &p : samples(profile.outer)) { // the holes lie inside it
            const double side = gp_Vec(origin, ElSLib::Value(p.x, p.y, *plane)).Dot(gp_Vec(across));
            left = left || side > BESIDE;
            right = right || side < -BESIDE;
        }
        if (left && right)
            return Failure{Error::profile_crosses_axis, "The profile lies on both sides of the axis."};

        std::vector<std::vector<TopoDS_Edge>> pieces;
        const auto face = face_of(profile, *plane, pieces);
        if (!face)
            return face.failure();
        const bool full = angle >= 360 - 1e-9;
        BRepPrimAPI_MakeRevol turn = full ? BRepPrimAPI_MakeRevol(*face, gp_Ax1(origin, along))
                                          : BRepPrimAPI_MakeRevol(*face, gp_Ax1(origin, along),
                                                                  angle * std::numbers::pi / 180);
        turn.Build();
        if (!turn.IsDone())
            return Failure{Error::kernel_failure, "The geometry kernel could not turn the profile."};
        TopoDS_Shape made = turn.Shape();
        if (made.ShapeType() == TopAbs_SOLID) {
            TopoDS_Solid solid = TopoDS::Solid(made);
            BRepLib::OrientClosedSolid(solid);
            made = solid;
        }
        const auto good = checked(made);
        if (!good)
            return good.failure();

        Trace trace(good->content().shape);
        for (std::size_t outline = 0; outline < pieces.size(); ++outline)
            for (std::size_t i = 0; i < pieces[outline].size(); ++i)
            {
                const From from{From::What::piece, static_cast<std::uint32_t>(outline), static_cast<std::uint32_t>(i)};
                const auto &sides = turn.Generated(pieces[outline][i]);
                for (const auto &side : sides)
                    trace.add(side, from);
                if (sides.IsEmpty() && full)
                    for (const TopoDS_Shape &side : swept_by(good->content().shape, pieces[outline][i], origin, along))
                        trace.add(side, from);
            }
        if (!full) {
            trace.add(turn.FirstShape(), {From::What::start, 0, 0});
            trace.add(turn.LastShape(), {From::What::end, 0, 0});
        }
        return Made{*good, std::move(trace).faces()};
    });
}

} // namespace kernel
