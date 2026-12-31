/**
 * @file
 * Where a plane cuts a body, and where two bodies meet (R-FEAT-021, R-FEAT-022, R-FEAT-034).
 */
#include "core/kernel/inside.h"
#include "core/kernel/outline.h"
#include "core/kernel/splits.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp.hxx>
#include <BRepOffsetAPI_MakeOffset.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepTools.hxx>
#include <BRepTools_WireExplorer.hxx>
#include <Bnd_Box.hxx>
#include <ElSLib.hxx>
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <GProp_GProps.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Ax2.hxx>
#include <gp_Ax3.hxx>
#include <gp_Pln.hxx>
#include <gp_Pnt.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace kernel {
namespace {

/** How far the points of a loop may be from it, in mm, unless something else is asked for. */
constexpr double DEFLECTION = 0.02;

Point2 flat(const gp_Pln &plane, const gp_Pnt &point) {
    double u = 0, v = 0;
    ElSLib::Parameters(plane, point, u, v);
    return {u, v};
}

/** One edge of a loop, in the direction the loop runs. */
void add_edge(const TopoDS_Edge &edge, const gp_Pln &plane, double within, Loop &loop) {
    const BRepAdaptor_Curve curve(edge);
    const double first = curve.FirstParameter(), last = curve.LastParameter();
    const bool reversed = edge.Orientation() == TopAbs_REVERSED;
    std::vector<Point2> points;
    const GCPnts_QuasiUniformDeflection along(curve, within, first, last);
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

Loop loop_of(const TopoDS_Wire &wire, const gp_Pln &plane, bool outer, double within = DEFLECTION) {
    Loop loop{{}, {}, outer};
    for (BRepTools_WireExplorer edge(wire); edge.More(); edge.Next()) {
        auto current = edge.Current();
        current.Orientation(edge.Orientation());
        add_edge(current, plane, within, loop);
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

/** Faces this close to one plane lie on it, in mm. */
constexpr double ON_PLANE = 1e-4;

/** A flat face and the plane it lies on, its normal out of the shape. */
struct FlatFace {
    TopoDS_Face face;
    gp_Pln plane;
    gp_Dir out;
};

std::vector<FlatFace> flat_faces(const TopoDS_Shape &shape) {
    std::vector<FlatFace> all;
    for (TopExp_Explorer each(shape, TopAbs_FACE); each.More(); each.Next()) {
        const auto &face = TopoDS::Face(each.Current());
        const BRepAdaptor_Surface surface(face);
        if (surface.GetType() != GeomAbs_Plane)
            continue;
        const auto plane = surface.Plane();
        auto out = plane.Axis().Direction();
        if (face.Orientation() == TopAbs_REVERSED)
            out.Reverse();
        all.push_back({face, plane, out});
    }
    return all;
}

/** The area two faces on one plane share. */
double shared_area(const TopoDS_Face &a, const TopoDS_Face &b) {
    BRepAlgoAPI_Common common(a, b);
    if (!common.IsDone())
        return 0;
    GProp_GProps props;
    BRepGProp::SurfaceProperties(common.Shape(), props);
    return props.Mass();
}

/** A plane a shape is cut with, and the box of the shape: void when the shape is empty. */
struct Cutting {
    gp_Pln plane;
    Bnd_Box box;
};

Result<Cutting> cutting(const Shape &shape, const Plane &plane) {
    const auto pln = plane_of(plane);
    if (!pln)
        return Failure{Error::bad_input, "The plane cannot be used."};
    Cutting cut{*pln, {}};
    BRepBndLib::Add(shape.content().shape, cut.box);
    return cut;
}

/** What the shape shares with a face of the plane or with the space on one side of it. */
Result<TopoDS_Shape> shared_with(const Shape &shape, const TopoDS_Shape &other) {
    BRepAlgoAPI_Common common(shape.content().shape, other);
    if (!common.IsDone())
        return Failure{Error::kernel_failure, "The kernel could not cut the body with the plane."};
    return common.Shape();
}

} // namespace

Result<Plane> seam_of(const Shape &a, const Shape &b) {
    return guarded([&]() -> Result<Plane> {
        const auto ones = flat_faces(a.content().shape), others = flat_faces(b.content().shape);
        double most = 1e-6;
        std::optional<Plane> best;
        for (const auto &one : ones)
            for (const auto &other : others) {
                if (one.out.Dot(other.out) > -1 + 1e-9 || one.plane.Distance(other.plane.Location()) > ON_PLANE)
                    continue;
                if (const double area = shared_area(one.face, other.face); area > most) {
                    most = area;
                    const auto at = one.plane.Location();
                    const auto x = one.plane.Position().XDirection();
                    best = Plane{{at.X(), at.Y(), at.Z()}, {x.X(), x.Y(), x.Z()}, {one.out.X(), one.out.Y(), one.out.Z()}};
                }
            }
        if (!best)
            return Failure{Error::no_common_plane, "The bodies do not meet on a flat plane."};
        return *best;
    });
}

Result<double> thinnest(const std::vector<Loop> &loops, const Plane &plane) {
    return guarded([&]() -> Result<double> {
        const auto pln = plane_of(plane);
        if (!pln)
            return Failure{Error::bad_input, "The plane cannot be used."};
        std::optional<double> least;
        std::optional<TopoDS_Wire> outside;
        for (const auto &loop : loops) {
            const auto drawn = wire_of(loop.outline, *pln);
            if (!drawn)
                return drawn.failure();
            if (loop.outer) {
                outside = drawn->wire;
                continue;
            }
            if (!outside)
                continue;
            BRepExtrema_DistShapeShape distance(*outside, drawn->wire);
            if (distance.IsDone() && (!least || distance.Value() < *least))
                least = distance.Value();
        }
        if (!least)
            return Failure{Error::bad_input, "The section has no wall around a hole."};
        return *least;
    });
}

Result<std::vector<Loop>> section(const Shape &shape, const Plane &plane, double within) {
    return guarded([&]() -> Result<std::vector<Loop>> {
        const auto cut = cutting(shape, plane);
        if (!cut)
            return cut.failure();
        const auto &[pln, box] = *cut;
        if (box.IsVoid())
            return std::vector<Loop>{};
        const double size = std::sqrt(box.SquareExtent()) * 2 + 10;
        const auto face = BRepBuilderAPI_MakeFace(pln, -size, size, -size, size).Face();
        const auto common = shared_with(shape, face);
        if (!common)
            return common.failure();
        std::vector<Loop> loops;
        for (TopExp_Explorer piece(*common, TopAbs_FACE); piece.More(); piece.Next()) {
            const auto &on = TopoDS::Face(piece.Current());
            const auto outer = BRepTools::OuterWire(on);
            loops.push_back(loop_of(outer, pln, true, within));
            for (TopExp_Explorer wire(on, TopAbs_WIRE); wire.More(); wire.Next())
                if (!wire.Current().IsSame(outer))
                    loops.push_back(loop_of(TopoDS::Wire(wire.Current()), pln, false, within));
        }
        return loops;
    });
}

Result<std::optional<Shape>> behind(const Shape &shape, const Plane &plane) {
    return guarded([&]() -> Result<std::optional<Shape>> {
        const auto cut = cutting(shape, plane);
        if (!cut)
            return cut.failure();
        const auto &[pln, box] = *cut;
        if (box.IsVoid())
            return std::optional<Shape>{};
        gp_Trsf onto_plane;
        onto_plane.SetTransformation(gp_Ax3(pln.Position()), gp_Ax3());
        // The box in the coordinates of the plane: along its normal it tells whether the plane cuts at all.
        const auto placed = box.Transformed(onto_plane.Inverted());
        double x0 = 0, y0 = 0, z0 = 0, x1 = 0, y1 = 0, z1 = 0;
        placed.Get(x0, y0, z0, x1, y1, z1);
        if (z1 <= ON_PLANE)
            return std::optional<Shape>(shape);
        if (z0 >= -ON_PLANE)
            return std::optional<Shape>{};
        const gp_Ax2 corner(pln.Location().Translated(gp_Vec(pln.XAxis().Direction()) * (x0 - 1) + gp_Vec(pln.YAxis().Direction()) * (y0 - 1) +
                                                       gp_Vec(pln.Axis().Direction()) * (z0 - 1)),
                            pln.Axis().Direction(), pln.XAxis().Direction());
        const auto common = shared_with(shape, BRepPrimAPI_MakeBox(corner, x1 - x0 + 2, y1 - y0 + 2, 1 - z0).Shape());
        if (!common)
            return common.failure();
        if (!TopExp_Explorer(*common, TopAbs_FACE).More())
            return std::optional<Shape>{};
        return std::optional<Shape>(Shape(std::make_shared<Shape::Content>(Shape::Content{*common})));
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
