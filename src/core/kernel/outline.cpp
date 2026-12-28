/**
 * @file
 * Flat outlines as the kernel has them (R-FEAT-004 to R-FEAT-007).
 */
#include "core/kernel/outline.h"
#include "core/kernel/inside.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepCheck_Result.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <ElSLib.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <Geom_BezierCurve.hxx>
#include <NCollection_Array1.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Vertex.hxx>
#include <gp_Circ.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace kernel {

/** The distance between two points. */
double between(const Point2 &a, const Point2 &b) { return std::hypot(b.x - a.x, b.y - a.y); }

Point2 point_on(const Bezier &curve, double along) {
    const double rest = 1 - along;
    const std::array<double, 4> share{rest * rest * rest, 3 * rest * rest * along, 3 * rest * along * along, along * along * along};
    double x = 0, y = 0, weight = 0;
    for (std::size_t i = 0; i < share.size(); ++i) {
        const double part = share[i] * curve.weights[i];
        x += part * curve.poles[i].x;
        y += part * curve.poles[i].y;
        weight += part;
    }
    return {x / weight, y / weight};
}

/** Whether a direction has a length that can be used. */
bool is_direction(const Vec3 &v) {
    const double length = gp_Vec(v.x, v.y, v.z).Magnitude();
    return length > 1e-9 && length < 1e9;
}

/** The plane as the kernel has it, or nothing when its axes do not make one. */
std::optional<gp_Pln> plane_of(const Plane &plane) {
    const auto &[origin, x_axis, normal] = plane;
    if (!usable(origin.x) || !usable(origin.y) || !usable(origin.z) || !is_direction(x_axis) || !is_direction(normal))
        return std::nullopt;
    const gp_Dir up(normal.x, normal.y, normal.z), x(x_axis.x, x_axis.y, x_axis.z);
    if (up.IsParallel(x, 1e-6))
        return std::nullopt;
    return gp_Pln(gp_Ax3(gp_Pnt(origin.x, origin.y, origin.z), up, x));
}

/** The plane of a profile as the kernel has it, or the failure every step that makes a solid of one profile gives. */
Result<gp_Pln> profile_plane(const Profile &profile) {
    const auto plane = plane_of(profile.plane);
    if (!plane)
        return Failure{Error::bad_input, "The plane of the profile needs an x axis and a normal that differ."};
    return *plane;
}

/** A failure when a number of the outline cannot be used. */
std::optional<Failure> bad_number(const Outline &outline) {
    for (const Curve &curve : outline) {
        std::vector<Point2> points;
        double size = 0;
        if (const auto *line = std::get_if<Line>(&curve)) {
            points = {line->from, line->to};
            size = between(line->from, line->to);
        } else if (const auto *arc = std::get_if<Arc>(&curve)) {
            points = {arc->from, arc->through, arc->to};
            size = std::min({between(arc->from, arc->to), between(arc->from, arc->through),
                             between(arc->through, arc->to)});
        } else if (const auto *free = std::get_if<Bezier>(&curve)) {
            points.assign(free->poles.begin(), free->poles.end());
            size = std::max({between(points[0], points[1]), between(points[0], points[2]), between(points[0], points[3])});
            for (const double weight : free->weights)
                if (!(weight > 1e-3) || !(weight < 1e3))
                    return Failure{Error::bad_input, "A weight of a curve cannot be used."};
        } else {
            const auto &circle = std::get<Circle>(curve);
            points = {circle.centre};
            size = circle.radius;
        }
        for (const Point2 &p : points)
            if (!usable(p.x) || !usable(p.y))
                return Failure{Error::bad_input, "A point of the outline is not within 1 km of its origin."};
        if (!usable(size) || size < SHORTEST)
            return Failure{Error::bad_input, "A line, arc or circle of the outline is too small or too large."};
    }
    return std::nullopt;
}

/** Whether two corners of a shape are in the same place. The kernel's check lets outlines touch there. */
bool corners_touch(const TopoDS_Shape &shape) {
    std::vector<gp_Pnt> corners;
    const auto vertices = parts(shape, TopAbs_VERTEX);
    for (int i = 1; i <= vertices.Extent(); ++i)
        corners.push_back(BRep_Tool::Pnt(TopoDS::Vertex(vertices(i))));
    std::sort(corners.begin(), corners.end(), [](const gp_Pnt &a, const gp_Pnt &b) { return a.X() < b.X(); });
    for (std::size_t i = 0; i < corners.size(); ++i)
        for (std::size_t j = i + 1; j < corners.size() && corners[j].X() - corners[i].X() <= JOINED; ++j)
            if (corners[i].Distance(corners[j]) <= JOINED)
                return true;
    return false;
}

/** Whether a piece runs back over the one before it: then the middle of the shorter one lies on the longer. */
bool folds_back(const std::vector<TopoDS_Edge> &edges) {
    const auto middle_on = [](const TopoDS_Edge &one, const TopoDS_Edge &other) {
        const BRepAdaptor_Curve curve(one);
        const gp_Pnt middle = curve.Value((curve.FirstParameter() + curve.LastParameter()) / 2);
        const BRepExtrema_DistShapeShape distance(BRepBuilderAPI_MakeVertex(middle).Vertex(), other);
        return distance.IsDone() && distance.Value() <= JOINED;
    };
    for (std::size_t i = 0; i < edges.size(); ++i) {
        const TopoDS_Edge &next = edges[(i + 1) % edges.size()];
        if (edges.size() > 1 && (middle_on(edges[i], next) || middle_on(next, edges[i])))
            return true;
    }
    return false;
}

/** The outline as a closed wire. */
Result<Drawn> wire_of(const Outline &outline, const gp_Pln &plane) {
    if (outline.empty())
        return Failure{Error::open_profile, "The outline is empty."};
    if (auto failure = bad_number(outline))
        return *failure;
    const auto at = [&](const Point2 &p) { return ElSLib::Value(p.x, p.y, plane); };

    const BRep_Builder builder;
    TopoDS_Wire wire;
    builder.MakeWire(wire);
    std::vector<TopoDS_Edge> edges;
    const auto add = [&](BRepBuilderAPI_MakeEdge edge) {
        edges.push_back(edge.Edge());
        builder.Add(wire, edges.back());
    };
    if (outline.size() == 1 && std::holds_alternative<Circle>(outline.front())) {
        const auto &circle = std::get<Circle>(outline.front());
        add(BRepBuilderAPI_MakeEdge(
            gp_Circ(gp_Ax2(at(circle.centre), plane.Axis().Direction(), plane.XAxis().Direction()), circle.radius)));
    } else {
        // Each piece starts exactly where the one before ended, so that they share that corner.
        const auto ends = [](const Curve &curve) -> std::optional<std::pair<Point2, Point2>> {
            if (const auto *line = std::get_if<Line>(&curve))
                return std::pair{line->from, line->to};
            if (const auto *arc = std::get_if<Arc>(&curve))
                return std::pair{arc->from, arc->to};
            if (const auto *free = std::get_if<Bezier>(&curve))
                return std::pair{free->poles.front(), free->poles.back()};
            return std::nullopt;
        };
        for (std::size_t i = 0; i < outline.size(); ++i) {
            const auto here = ends(outline[i]), next = ends(outline[(i + 1) % outline.size()]);
            if (!here || !next || between(here->second, next->first) > JOINED)
                return Failure{Error::open_profile, "The outline is not closed: a piece does not start where the one "
                                                    "before it ends."};
        }
        std::vector<TopoDS_Vertex> corners;
        for (const Curve &curve : outline)
            corners.push_back(BRepBuilderAPI_MakeVertex(at(ends(curve)->first)));
        for (std::size_t i = 0; i < outline.size(); ++i) {
            const TopoDS_Vertex &from = corners[i], &to = corners[(i + 1) % corners.size()];
            if (const auto *arc = std::get_if<Arc>(&outline[i])) {
                const GC_MakeArcOfCircle bow(BRep_Tool::Pnt(from), at(arc->through), BRep_Tool::Pnt(to));
                if (!bow.IsDone())
                    return Failure{Error::bad_input, "The three points of an arc lie on one line."};
                add(BRepBuilderAPI_MakeEdge(bow.Value(), from, to));
            } else if (const auto *free = std::get_if<Bezier>(&outline[i])) {
                NCollection_Array1<gp_Pnt> poles(1, 4);
                NCollection_Array1<double> weights(1, 4);
                for (int n = 0; n < 4; ++n) {
                    poles(n + 1) = at(free->poles[static_cast<std::size_t>(n)]);
                    weights(n + 1) = free->weights[static_cast<std::size_t>(n)];
                }
                poles(1) = BRep_Tool::Pnt(from);
                poles(4) = BRep_Tool::Pnt(to);
                const bool plain = std::ranges::all_of(free->weights, [](double one) { return one == 1; });
                add(BRepBuilderAPI_MakeEdge(plain ? new Geom_BezierCurve(poles) : new Geom_BezierCurve(poles, weights), from, to));
            } else {
                add(BRepBuilderAPI_MakeEdge(from, to));
            }
        }
    }
    wire.Closed(true);

    // Making a face of it turns the wire the right way round.
    const TopoDS_Face face = BRepBuilderAPI_MakeFace(plane, wire);
    if (corners_touch(wire) || folds_back(edges) || !BRepCheck_Analyzer(face).IsValid())
        return Failure{Error::self_crossing, "The outline crosses or touches itself."};
    return Drawn{TopoDS::Wire(TopExp_Explorer(face, TopAbs_WIRE).Current()), std::move(edges)};
}

/**
 * The flat area inside the outline and outside the holes.
 * @param pieces receives the edges of each outline, the outer one first
 */
Result<TopoDS_Face> face_of(const Profile &profile, const gp_Pln &plane, std::vector<std::vector<TopoDS_Edge>> &pieces) {
    const auto outer = wire_of(profile.outer, plane);
    if (!outer)
        return outer.failure();
    pieces.push_back(outer->edges);
    BRepBuilderAPI_MakeFace face(plane, outer->wire);
    for (const Outline &outline : profile.holes) {
        const auto hole = wire_of(outline, plane);
        if (!hole)
            return hole.failure();
        pieces.push_back(hole->edges);
        face.Add(TopoDS::Wire(hole->wire.Reversed()));
    }
    if (corners_touch(face.Face()))
        return Failure{Error::self_crossing, "A hole touches the outline or another hole."};
    const BRepCheck_Analyzer check(face.Face());
    if (check.IsValid())
        return face.Face();
    // Each outline is good by itself, so what is left is how they lie.
    const auto &found = check.Result(face.Face())->Status();
    if (std::find(found.begin(), found.end(), BRepCheck_IntersectingWires) != found.end())
        return Failure{Error::self_crossing, "A hole crosses or touches the outline or another hole."};
    return Failure{Error::hole_outside, "A hole is outside the outline or inside another hole."};
}

/** The plane of the profile, then its face: the first step of a solid made of one profile. */
Result<Flat> plane_and_face(const Profile &profile, std::vector<std::vector<TopoDS_Edge>> &pieces) {
    const auto plane = profile_plane(profile);
    if (!plane)
        return plane.failure();
    const auto face = face_of(profile, *plane, pieces);
    if (!face)
        return face.failure();
    return Flat{*plane, *face};
}

} // namespace kernel
