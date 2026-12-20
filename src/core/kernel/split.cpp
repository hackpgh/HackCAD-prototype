/**
 * @file
 * Where a plane cuts a body (R-FEAT-021, R-FEAT-022).
 */
#include "core/kernel/inside.h"
#include "core/kernel/outline.h"
#include "core/kernel/splits.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepOffsetAPI_MakeOffset.hxx>
#include <BRepTools.hxx>
#include <BRepTools_WireExplorer.hxx>
#include <Bnd_Box.hxx>
#include <ElSLib.hxx>
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace kernel {
namespace {

/** How far the points of a loop may be from it, in mm. */
constexpr double DEFLECTION = 0.02;

Point2 flat(const gp_Pln &plane, const gp_Pnt &point) {
    double u = 0, v = 0;
    ElSLib::Parameters(plane, point, u, v);
    return {u, v};
}

/** One edge of a loop, in the direction the loop runs. */
void add_edge(const TopoDS_Edge &edge, const gp_Pln &plane, Loop &loop) {
    const BRepAdaptor_Curve curve(edge);
    const double first = curve.FirstParameter(), last = curve.LastParameter();
    const bool reversed = edge.Orientation() == TopAbs_REVERSED;
    std::vector<Point2> points;
    const GCPnts_QuasiUniformDeflection along(curve, DEFLECTION, first, last);
    if (along.IsDone() && along.NbPoints() >= 2)
        for (int i = 1; i <= along.NbPoints(); ++i)
            points.push_back(flat(plane, along.Value(i)));
    else
        points = {flat(plane, curve.Value(first)), flat(plane, curve.Value(last))};
    if (reversed)
        std::reverse(points.begin(), points.end());
    loop.points.insert(loop.points.end(), points.begin(), points.end() - 1);
    const auto from = points.front(), to = points.back();
    switch (curve.GetType()) {
    case GeomAbs_Line: loop.outline.push_back(Line{from, to}); return;
    case GeomAbs_Circle:
        if (std::abs(last - first - 2 * std::numbers::pi) < 1e-9) {
            const auto circle = curve.Circle();
            loop.outline.push_back(Circle{flat(plane, circle.Location()), circle.Radius()});
        } else {
            loop.outline.push_back(Arc{from, flat(plane, curve.Value((first + last) / 2)), to});
        }
        return;
    default:
        for (std::size_t i = 1; i < points.size(); ++i)
            loop.outline.push_back(Line{points[i - 1], points[i]});
    }
}

Loop loop_of(const TopoDS_Wire &wire, const gp_Pln &plane, bool outer) {
    Loop loop{{}, {}, outer};
    for (BRepTools_WireExplorer edge(wire); edge.More(); edge.Next()) {
        auto current = edge.Current();
        current.Orientation(edge.Orientation());
        add_edge(current, plane, loop);
    }
    return loop;
}

/** The area inside the points, positive counter-clockwise. */
double area(const std::vector<Point2> &points) {
    double twice = 0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const auto &a = points[i], &b = points[(i + 1) % points.size()];
        twice += a.x * b.y - b.x * a.y;
    }
    return twice / 2;
}

} // namespace

Result<std::vector<Loop>> section(const Shape &shape, const Plane &plane) {
    return guarded([&]() -> Result<std::vector<Loop>> {
        const auto pln = plane_of(plane);
        if (!pln)
            return Failure{Error::bad_input, "The plane cannot be used."};
        Bnd_Box box;
        BRepBndLib::Add(shape.content().shape, box);
        if (box.IsVoid())
            return std::vector<Loop>{};
        const double size = std::sqrt(box.SquareExtent()) * 2 + 10;
        const auto face = BRepBuilderAPI_MakeFace(*pln, -size, size, -size, size).Face();
        BRepAlgoAPI_Common common(shape.content().shape, face);
        if (!common.IsDone())
            return Failure{Error::kernel_failure, "The kernel could not cut the body with the plane."};
        std::vector<Loop> loops;
        for (TopExp_Explorer piece(common.Shape(), TopAbs_FACE); piece.More(); piece.Next()) {
            const auto &on = TopoDS::Face(piece.Current());
            const auto outer = BRepTools::OuterWire(on);
            loops.push_back(loop_of(outer, *pln, true));
            for (TopExp_Explorer wire(on, TopAbs_WIRE); wire.More(); wire.Next())
                if (!wire.Current().IsSame(outer))
                    loops.push_back(loop_of(TopoDS::Wire(wire.Current()), *pln, false));
        }
        return loops;
    });
}

Result<Outline> grown(const Outline &outline, const Plane &plane, double by) {
    return guarded([&]() -> Result<Outline> {
        const auto pln = plane_of(plane);
        if (!pln)
            return Failure{Error::bad_input, "The plane cannot be used."};
        const auto drawn = wire_of(outline, *pln);
        if (!drawn)
            return drawn.failure();
        const Loop before = loop_of(drawn->wire, *pln, true);
        const auto face = BRepBuilderAPI_MakeFace(*pln, drawn->wire, true).Face();
        const auto offset = [&](double distance) -> std::optional<Loop> {
            BRepOffsetAPI_MakeOffset work(face, GeomAbs_Intersection);
            work.Perform(distance);
            if (!work.IsDone())
                return std::nullopt;
            for (TopExp_Explorer wire(work.Shape(), TopAbs_WIRE); wire.More(); wire.Next())
                return loop_of(TopoDS::Wire(wire.Current()), *pln, true);
            return std::nullopt;
        };
        auto after = offset(by);
        const double was = std::abs(area(before.points));
        if (after && (std::abs(area(after->points)) > was) != (by > 0))
            after = offset(-by); // the kernel's sign is that of the face's side
        if (!after || after->outline.empty())
            return Failure{Error::bad_input, "The outline cannot be grown by this much."};
        return after->outline;
    });
}

} // namespace kernel
