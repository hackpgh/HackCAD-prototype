/**
 * @file
 * Paths as the kernel has them (R-FEAT-006, R-FEAT-007).
 */
#include "core/kernel/path.h"
#include "core/kernel/inside.h"
#include "core/kernel/outline.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepLProp_CLProps.hxx>
#include <BRep_Tool.hxx>
#include <GCPnts_AbscissaPoint.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <Geom_BezierCurve.hxx>
#include <NCollection_Array1.hxx>
#include <TopExp.hxx>
#include <TopoDS_Vertex.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <deque>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace kernel {
namespace {

gp_Pnt point(const Vec3 &v) { return {v.x, v.y, v.z}; }

/** Where a piece starts and where it ends. */
std::pair<gp_Pnt, gp_Pnt> ends(const Stroke &stroke) {
    if (const auto *segment = std::get_if<Segment>(&stroke))
        return {point(segment->from), point(segment->to)};
    if (const auto *bow = std::get_if<Bow>(&stroke))
        return {point(bow->from), point(bow->to)};
    const auto &cubic = std::get<Cubic>(stroke);
    return {point(cubic.a), point(cubic.d)};
}

/** The same piece the other way round. */
Stroke reversed(const Stroke &stroke) {
    if (const auto *segment = std::get_if<Segment>(&stroke))
        return Segment{segment->to, segment->from};
    if (const auto *bow = std::get_if<Bow>(&stroke))
        return Bow{bow->to, bow->through, bow->from};
    const auto &cubic = std::get<Cubic>(stroke);
    return Cubic{cubic.d, cubic.c, cubic.b, cubic.a};
}

bool usable_point(const Vec3 &v) { return usable(v.x) && usable(v.y) && usable(v.z); }

bool usable_stroke(const Stroke &stroke) {
    if (const auto *segment = std::get_if<Segment>(&stroke))
        return usable_point(segment->from) && usable_point(segment->to);
    if (const auto *bow = std::get_if<Bow>(&stroke))
        return usable_point(bow->from) && usable_point(bow->through) && usable_point(bow->to);
    const auto &cubic = std::get<Cubic>(stroke);
    return usable_point(cubic.a) && usable_point(cubic.b) && usable_point(cubic.c) && usable_point(cubic.d);
}

/** The piece as an edge. */
Result<TopoDS_Edge> edge_of(const Stroke &stroke) {
    const auto [from, to] = ends(stroke);
    if (from.Distance(to) <= SHORTEST && !std::holds_alternative<Cubic>(stroke))
        return Failure{Error::bad_input, "A piece of the path is too short."};
    if (std::holds_alternative<Segment>(stroke))
        return BRepBuilderAPI_MakeEdge(from, to).Edge();
    if (const auto *bow = std::get_if<Bow>(&stroke)) {
        const GC_MakeArcOfCircle arc(from, point(bow->through), to);
        if (!arc.IsDone())
            return Failure{Error::bad_input, "The three points of an arc of the path lie on one line."};
        return BRepBuilderAPI_MakeEdge(arc.Value()).Edge();
    }
    const auto &cubic = std::get<Cubic>(stroke);
    NCollection_Array1<gp_Pnt> poles(1, 4);
    poles(1) = point(cubic.a);
    poles(2) = point(cubic.b);
    poles(3) = point(cubic.c);
    poles(4) = point(cubic.d);
    BRepBuilderAPI_MakeEdge edge(new Geom_BezierCurve(poles));
    if (!edge.IsDone())
        return Failure{Error::bad_input, "A curve of the path cannot be used."};
    return edge.Edge();
}

} // namespace

Result<Chain> chain_of(const Path &path, const std::optional<gp_Pnt> &nearby) {
    if (path.empty())
        return Failure{Error::bad_input, "The path is empty."};
    for (const Stroke &stroke : path)
        if (!usable_stroke(stroke))
            return Failure{Error::bad_input, "A point of the path is not within 1 km of the origin."};

    // From the first piece, add at either end the pieces that meet it, until none is left.
    constexpr double MEETS = 1e-4;
    std::deque<Stroke> chain{path.front()};
    std::vector<bool> used(path.size(), false);
    used[0] = true;
    for (bool grew = true; grew;) {
        grew = false;
        for (std::size_t i = 0; i < path.size(); ++i) {
            if (used[i])
                continue;
            const auto [from, to] = ends(path[i]);
            const gp_Pnt head = ends(chain.front()).first, tail = ends(chain.back()).second;
            if (tail.Distance(from) <= MEETS)
                chain.push_back(path[i]);
            else if (tail.Distance(to) <= MEETS)
                chain.push_back(reversed(path[i]));
            else if (head.Distance(to) <= MEETS)
                chain.push_front(path[i]);
            else if (head.Distance(from) <= MEETS)
                chain.push_front(reversed(path[i]));
            else
                continue;
            used[i] = grew = true;
        }
    }
    if (std::find(used.begin(), used.end(), false) != used.end())
        return Failure{Error::bad_input, "The pieces of the path do not make one line: they do not all meet end to end."};

    const gp_Pnt head = ends(chain.front()).first, tail = ends(chain.back()).second;
    const bool closed = head.Distance(tail) <= MEETS && (chain.size() > 1 || !std::holds_alternative<Segment>(chain[0]));
    if (!closed && nearby && nearby->Distance(tail) < nearby->Distance(head)) {
        std::deque<Stroke> back;
        for (const Stroke &stroke : chain)
            back.push_front(reversed(stroke));
        chain = std::move(back);
    }

    Chain made;
    made.closed = closed;
    BRepBuilderAPI_MakeWire wire;
    for (const Stroke &stroke : chain) {
        const auto edge = edge_of(stroke);
        if (!edge)
            return edge.failure();
        wire.Add(*edge);
        if (!wire.IsDone())
            return Failure{Error::bad_input, "The pieces of the path do not meet end to end."};
        made.edges.push_back(wire.Edge());
        made.length += GCPnts_AbscissaPoint::Length(BRepAdaptor_Curve(wire.Edge()));
    }
    made.wire = wire.Wire();
    if (made.length > LARGEST)
        return Failure{Error::bad_input, "The path is longer than 1 km."};
    return made;
}

std::vector<Station> stations(const Chain &chain, double step) {
    std::vector<Station> found;
    double done = 0;
    for (const TopoDS_Edge &edge : chain.edges) {
        const BRepAdaptor_Curve curve(edge);
        const bool back = edge.Orientation() == TopAbs_REVERSED;
        const double length = GCPnts_AbscissaPoint::Length(curve);
        const int count = std::max(1, static_cast<int>(std::ceil(length / step)));
        for (int i = found.empty() ? 0 : 1; i <= count; ++i) {
            const double share = static_cast<double>(i) / count;
            const auto [p, d] = point_along(curve, back, back ? length * (1 - share) : length * share, share);
            found.push_back({p, d, done + length * share});
        }
        done += length;
    }
    return found;
}

std::pair<gp_Pnt, gp_Vec> point_along(const BRepAdaptor_Curve &curve, bool back, double target, double share) {
    const double first = curve.FirstParameter(), last = curve.LastParameter();
    const GCPnts_AbscissaPoint where(curve, target, first);
    const double u = where.IsDone() ? where.Parameter() : first + (last - first) * (back ? 1 - share : share);
    gp_Pnt p;
    gp_Vec d;
    curve.D1(u, p, d);
    if (back)
        d.Reverse();
    if (d.Magnitude() > 1e-12)
        d.Normalize();
    return {p, d};
}

std::optional<double> too_tight(const Chain &chain, double reach) {
    constexpr double STEP = 0.25;
    double done = 0;
    for (const TopoDS_Edge &edge : chain.edges) {
        const BRepAdaptor_Curve curve(edge);
        const double length = GCPnts_AbscissaPoint::Length(curve);
        if (curve.GetType() == GeomAbs_Line) {
            done += length;
            continue;
        }
        const bool back = edge.Orientation() == TopAbs_REVERSED;
        const int count = std::max(8, static_cast<int>(std::ceil(length / STEP)));
        BRepLProp_CLProps bend(curve, 2, 1e-9);
        for (int i = 0; i <= count; ++i) {
            const double share = static_cast<double>(i) / count;
            const double u = curve.FirstParameter() + (curve.LastParameter() - curve.FirstParameter()) * share;
            bend.SetParameter(u);
            if (bend.IsTangentDefined() && bend.Curvature() * reach >= 1 - 1e-9)
                return done + length * (back ? 1 - share : share);
        }
        done += length;
    }
    return std::nullopt;
}

} // namespace kernel
