/**
 * @file
 * A path laid onto faces like a sticker (R-FEAT-006 C4).
 */
#include "core/kernel/inside.h"
#include "core/kernel/path.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepLProp_SLProps.hxx>
#include <BRep_Tool.hxx>
#include <GeomAPI_ProjectPointOnSurf.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_List.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Pln.hxx>

#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace kernel {
namespace {

/** Closer than this to a face is on it, in mm. */
constexpr double ON = 1e-4;
/** Normals closer than this, as the length of their difference, are the same: the faces meet without a bend. */
constexpr double SMOOTH = 2e-3;

/** The outward normal of a face at the point of it closest to `nearby`. */
std::optional<gp_Vec> normal_of(const TopoDS_Face &face, const gp_Pnt &nearby) {
    const auto surface = BRep_Tool::Surface(face);
    GeomAPI_ProjectPointOnSurf onto(nearby, surface);
    if (onto.NbPoints() == 0)
        return std::nullopt;
    double u = 0, v = 0;
    onto.LowerDistanceParameters(u, v);
    const BRepAdaptor_Surface adapted(face, false);
    BRepLProp_SLProps props(adapted, u, v, 1, 1e-9);
    if (!props.IsNormalDefined())
        return std::nullopt;
    gp_Vec normal(props.Normal());
    if (face.Orientation() == TopAbs_REVERSED)
        normal.Reverse();
    return normal;
}

double distance(const TopoDS_Shape &shape, const gp_Pnt &point) {
    const BRepExtrema_DistShapeShape found(BRepBuilderAPI_MakeVertex(point).Vertex(), shape);
    return found.IsDone() ? found.Value() : 1e9;
}

/**
 * One face, unrolled into the plane of the first: a point of that plane is (u, d) from the seam it was entered by, u
 * along the seam and d into the face; on a flat face it lies that far from the seam, on a round one d is the length of
 * the arc.
 */
struct Page {
    TopoDS_Face face;
    bool first = false, round = false;
    gp_Pnt origin; ///< In the plane: where the seam starts.
    gp_Vec a, b;   ///< In the plane: along the seam, and into the face.
    gp_Pnt seam;   ///< On the face: where the seam starts.
    gp_Vec along, into, normal;
    gp_Pnt centre;   ///< Of a round face: its axis where the seam starts.
    double radius = 0;
    gp_Vec out;      ///< Of a round face: from its axis to the seam, of length 1.
    double side = 1; ///< Of a round face: 1 when its normal points away from its axis.

    std::pair<double, double> ud(const gp_Pnt &flat) const {
        const gp_Vec v(origin, flat);
        return {v.Dot(a), v.Dot(b)};
    }

    gp_Pnt place(const gp_Pnt &flat) const {
        if (first)
            return flat;
        const auto [u, d] = ud(flat);
        if (!round)
            return seam.Translated(along * u + into * d);
        const double turn = d / radius;
        return centre.Translated(along * u + (out * std::cos(turn) + into * std::sin(turn)) * radius);
    }

    gp_Vec normal_at(const gp_Pnt &flat) const {
        if (!round)
            return normal;
        const double turn = ud(flat).second / radius;
        return (out * std::cos(turn) + into * std::sin(turn)) * side;
    }

    /** Where a direction of the plane goes on the face. */
    gp_Vec carry(const gp_Pnt &flat, const gp_Vec &v) const {
        if (first)
            return v;
        if (!round)
            return along * v.Dot(a) + into * v.Dot(b);
        const double turn = ud(flat).second / radius;
        return along * v.Dot(a) + (into * std::cos(turn) - out * std::sin(turn)) * v.Dot(b);
    }

    /** Where a point of the face lies in the plane. */
    gp_Pnt unrolled(const gp_Pnt &onto) const {
        if (first)
            return onto;
        double u = 0, d = 0;
        if (!round) {
            const gp_Vec v(seam, onto);
            u = v.Dot(along);
            d = v.Dot(into);
        } else {
            const gp_Vec v(centre, onto);
            u = v.Dot(along);
            d = radius * std::atan2(v.Dot(into), v.Dot(out));
        }
        return origin.Translated(a * u + b * d);
    }
};

/** Where two segments of a plane cross, as the share of the first; nothing when they do not. */
std::optional<double> crossing(const gp_Pnt &p, const gp_Pnt &q, const gp_Pnt &r, const gp_Pnt &s, const gp_Vec &up) {
    const gp_Vec pq(p, q), rs(r, s), pr(p, r);
    const double denominator = pq.Crossed(rs).Dot(up);
    if (std::abs(denominator) < 1e-12)
        return std::nullopt;
    const double t = pr.Crossed(rs).Dot(up) / denominator, w = pr.Crossed(pq).Dot(up) / denominator;
    constexpr double SLACK = 1e-6;
    if (t < -SLACK || t > 1 + SLACK || w < -SLACK || w > 1 + SLACK)
        return std::nullopt;
    return t;
}

} // namespace

Result<Followed> follow_face(const Chain &chain, const TopoDS_Shape &body, const TopoDS_Shape &picked, double step) {
    const TopoDS_Face start = TopoDS::Face(picked);
    const BRepAdaptor_Surface flat(start, false);
    if (flat.GetType() != GeomAbs_Plane)
        return Failure{Error::bad_input, "A path follows a face from a flat one."};
    const gp_Pln plane = flat.Plane();
    gp_Vec up(plane.Axis().Direction());
    if (start.Orientation() == TopAbs_REVERSED)
        up.Reverse();

    NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher> faces_of;
    TopExp::MapShapesAndAncestors(body, TopAbs_EDGE, TopAbs_FACE, faces_of);

    Page whole;
    whole.face = start;
    whole.first = true;
    whole.normal = up;
    std::vector<Page> pages{whole};
    Followed made;
    gp_Pnt before;
    const auto stops = stations(chain, step);
    for (std::size_t k = 0; k < stops.size(); ++k) {
        // The point projected onto the plane of the face.
        const gp_Vec off(plane.Location(), stops[k].point);
        const gp_Pnt here = stops[k].point.Translated(-gp_Vec(plane.Axis().Direction()) *
                                                      off.Dot(gp_Vec(plane.Axis().Direction())));
        const auto leaves = [&] {
            return Failure{Error::path_leaves_face,
                           "The path runs off the face " + std::to_string(std::lround(stops[k].at * 100) / 100.0) +
                               " mm from its start.",
                           stops[k].at};
        };
        gp_Pnt from = k == 0 ? here : before;
        for (int turn = 0; distance(pages.back().face, pages.back().place(here)) > ON; ++turn) {
            if (k == 0 || turn > 8)
                return leaves();
            // Find the straight edge of this face that the path crossed, and the face beyond it.
            const Page &page = pages.back();
            std::optional<Page> next;
            for (TopExp_Explorer edges(page.face, TopAbs_EDGE); edges.More() && !next; edges.Next()) {
                const TopoDS_Edge &edge = TopoDS::Edge(edges.Current());
                const BRepAdaptor_Curve line(edge);
                if (line.GetType() != GeomAbs_Line)
                    continue;
                const gp_Pnt q1 = line.Value(line.FirstParameter()), q2 = line.Value(line.LastParameter());
                const gp_Pnt u1 = page.unrolled(q1), u2 = page.unrolled(q2);
                const auto share = crossing(from, here, u1, u2, up);
                if (!share)
                    continue;
                const gp_Pnt at_seam = from.Translated(gp_Vec(from, here) * *share);
                const int index = faces_of.FindIndex(edge);
                if (index == 0)
                    continue;
                for (const auto &other : faces_of(index)) {
                    if (other.IsSame(page.face))
                        continue;
                    Page beyond;
                    beyond.face = TopoDS::Face(other);
                    beyond.origin = u1;
                    beyond.seam = q1;
                    beyond.a = gp_Vec(u1, u2).Normalized();
                    beyond.b = gp_Vec(up).Crossed(beyond.a);
                    if (gp_Vec(u1, here).Dot(beyond.b) < 0)
                        beyond.b.Reverse();
                    beyond.along = gp_Vec(q1, q2).Normalized();
                    beyond.normal = page.normal_at(u1);
                    beyond.into = page.carry(at_seam, beyond.b).Normalized();
                    const auto theirs = normal_of(beyond.face, page.place(at_seam));
                    if (!theirs || (*theirs - beyond.normal).Magnitude() > SMOOTH)
                        return leaves(); // it bends there
                    const BRepAdaptor_Surface surface(beyond.face, false);
                    if (surface.GetType() == GeomAbs_Cylinder) {
                        const gp_Cylinder cylinder = surface.Cylinder();
                        if (!cylinder.Axis().Direction().IsParallel(beyond.along.XYZ(), 1e-6))
                            return leaves();
                        beyond.round = true;
                        beyond.radius = cylinder.Radius();
                        const gp_Vec v(cylinder.Location(), q1);
                        const gp_Vec axis(cylinder.Axis().Direction());
                        beyond.centre = cylinder.Location().Translated(axis * v.Dot(axis));
                        beyond.out = gp_Vec(beyond.centre, q1).Normalized();
                        beyond.side = beyond.out.Dot(beyond.normal) > 0 ? 1 : -1;
                    } else if (surface.GetType() != GeomAbs_Plane) {
                        return leaves();
                    }
                    next = beyond;
                    from = at_seam;
                    break;
                }
            }
            if (!next)
                return leaves();
            pages.push_back(*next);
        }
        made.points.push_back(pages.back().place(here));
        made.normals.push_back(pages.back().normal_at(here));
        before = here;
    }
    return made;
}

} // namespace kernel
