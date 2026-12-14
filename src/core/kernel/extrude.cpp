/**
 * @file
 * From flat outlines to a solid.
 */
#include "core/kernel/inside.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepLib.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <ElSLib.hxx>
#include <GC_MakeArcOfCircle.hxx>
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
#include <optional>
#include <utility>

namespace kernel {
namespace {

/** Ends this close are one point, in mm. */
constexpr double JOINED = 1e-6;
/** The shortest piece of an outline and the smallest radius, in mm. */
constexpr double SHORTEST = 1e-5;
/** The distance at which an extrude is no solid, in mm. */
constexpr double FLAT = 0.001;

/** The distance between two points. */
double between(const Point2 &a, const Point2 &b) { return std::hypot(b.x - a.x, b.y - a.y); }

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

/** The outline as a closed wire that runs counter-clockwise seen from the normal. */
Result<TopoDS_Wire> wire_of(const Outline &outline, const gp_Pln &plane) {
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
    return TopoDS::Wire(TopExp_Explorer(face, TopAbs_WIRE).Current());
}

/** The flat area inside the outline and outside the holes. */
Result<TopoDS_Face> face_of(const Profile &profile, const gp_Pln &plane) {
    const auto outer = wire_of(profile.outer, plane);
    if (!outer)
        return outer.failure();
    BRepBuilderAPI_MakeFace face(plane, *outer);
    for (const Outline &outline : profile.holes) {
        const auto hole = wire_of(outline, plane);
        if (!hole)
            return hole.failure();
        face.Add(TopoDS::Wire(hole->Reversed()));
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

} // namespace

Result<Shape> extrude(const Profile &profile, const Vec3 &direction, double distance) {
    return guarded([&]() -> Result<Shape> {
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

        const auto face = face_of(profile, *plane);
        if (!face)
            return face.failure();
        TopoDS_Shape prism = BRepPrimAPI_MakePrism(*face, gp_Vec(along) * distance).Shape();
        TopoDS_Solid solid = TopoDS::Solid(prism);
        BRepLib::OrientClosedSolid(solid); // inside out when the direction goes below the plane
        return checked(solid);
    });
}

} // namespace kernel
