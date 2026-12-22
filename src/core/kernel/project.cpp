#include "core/kernel/project.h"

#include "core/kernel/inside.h"
#include "core/kernel/shadows.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRep_Tool.hxx>
#include <GCPnts_QuasiUniformAbscissa.hxx>
#include <TopoDS.hxx>
#include <gp_Circ.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Elips.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace {

using kernel::Shadow;

/** Lengths below this are nothing, in mm. Well above the error of the kernel and far below what can be made. */
constexpr double NOTHING = 1e-6;
constexpr double FULL_TURN = 2 * std::numbers::pi;

gp_XYZ xyz(const kernel::Vec3 &v) { return {v.x, v.y, v.z}; }

struct Flat {
    double x, y;
};
double size(Flat v) { return std::hypot(v.x, v.y); }
double cross(Flat a, Flat b) { return a.x * b.y - a.y * b.x; }

/** The plane with both its axes. */
struct Onto {
    gp_XYZ origin, x, y;
    explicit Onto(const kernel::Plane &plane) : origin(xyz(plane.origin)), x(xyz(plane.x_axis).Normalized()), y(xyz(plane.normal).Normalized().Crossed(x)) {}
    Flat way(const gp_XYZ &v) const { return {v.Dot(x), v.Dot(y)}; }
    Flat point(const gp_Pnt &p) const { return way(p.XYZ() - origin); }
};

Shadow line(Flat from, Flat to) {
    if (size({to.x - from.x, to.y - from.y}) <= 10 * NOTHING)
        return {Shadow::Form::point, {(from.x + to.x) / 2, (from.y + to.y) / 2}};
    return {Shadow::Form::line, {from.x, from.y, to.x, to.y}};
}

/** Any other curve, by points along it; a line when they lie on one. */
Shadow sampled(const BRepAdaptor_Curve &curve, const Onto &onto) {
    std::vector<Flat> points;
    const GCPnts_QuasiUniformAbscissa even(curve, kernel::SAMPLES);
    for (int i = 1; i <= even.NbPoints(); ++i)
        points.push_back(onto.point(curve.Value(even.Parameter(i))));
    // The two points that are furthest apart, as seen from the first: the ends when it is straight.
    const auto furthest = [&](Flat from) {
        return *std::max_element(points.begin(), points.end(), [&](Flat a, Flat b) {
            return size({a.x - from.x, a.y - from.y}) < size({b.x - from.x, b.y - from.y});
        });
    };
    const Flat a = furthest(points.front()), b = furthest(a);
    const Flat along{b.x - a.x, b.y - a.y};
    const double length = size(along);
    if (length <= 10 * NOTHING || std::all_of(points.begin(), points.end(), [&](Flat p) {
            return std::abs(cross(along, {p.x - a.x, p.y - a.y})) <= NOTHING * length;
        }))
        return line(b, a);
    Shadow out{Shadow::Form::curve, {}};
    const Flat gap{points.back().x - points.front().x, points.back().y - points.front().y};
    out.closed = size(gap) <= 10 * NOTHING && curve.Value(curve.FirstParameter()).Distance(curve.Value(curve.LastParameter())) <= 10 * NOTHING;
    if (out.closed)
        points.back() = points.front();
    for (const Flat p : points)
        out.numbers.insert(out.numbers.end(), {p.x, p.y});
    return out;
}

/** middle + u cos t + v sin t for t from `from` to `to`: what a circle or an ellipse becomes. */
Shadow round(Flat middle, Flat u, Flat v, double from, double to, const BRepAdaptor_Curve &curve, const Onto &onto) {
    // Its own axes: the long one a at t0, the short one b a quarter of a turn on.
    const double t0 = 0.5 * std::atan2(2 * (u.x * v.x + u.y * v.y), u.x * u.x + u.y * u.y - v.x * v.x - v.y * v.y);
    const double c = std::cos(t0), s = std::sin(t0);
    const Flat a{u.x * c + v.x * s, u.y * c + v.y * s}, b{v.x * c - u.x * s, v.y * c - u.y * s};
    const double longer = size(a), shorter = size(b);
    const bool whole = to - from >= FULL_TURN - 1e-9;
    if (shorter <= NOTHING) { // seen from the side
        double low = std::min(std::cos(from - t0), std::cos(to - t0)), high = std::max(std::cos(from - t0), std::cos(to - t0));
        const auto passes = [&](double angle) { return whole || std::fmod(std::fmod(angle + t0 - from, FULL_TURN) + FULL_TURN, FULL_TURN) <= to - from; };
        high = passes(0) ? 1 : high;
        low = passes(std::numbers::pi) ? -1 : low;
        return line({middle.x + a.x * low, middle.y + a.y * low}, {middle.x + a.x * high, middle.y + a.y * high});
    }
    if (longer - shorter <= NOTHING) {
        const double radius = (longer + shorter) / 2;
        if (whole)
            return {Shadow::Form::circle, {middle.x, middle.y, radius}};
        const auto angle = [&](double t) { return std::atan2(u.y * std::cos(t) + v.y * std::sin(t), u.x * std::cos(t) + v.x * std::sin(t)); };
        const double start = cross(u, v) > 0 ? angle(from) : angle(to);
        return {Shadow::Form::arc, {middle.x, middle.y, radius, start, start + (to - from)}};
    }
    if (!whole)
        return sampled(curve, onto);
    const double focus = std::sqrt(1 - (shorter / longer) * (shorter / longer));
    return {Shadow::Form::ellipse, {middle.x, middle.y, middle.x + a.x * focus, middle.y + a.y * focus, shorter}};
}

Shadow shadow(const TopoDS_Edge &edge, const Onto &onto) {
    const BRepAdaptor_Curve curve(edge);
    const double from = curve.FirstParameter(), to = curve.LastParameter();
    switch (curve.GetType()) {
    case GeomAbs_Line:
        return line(onto.point(curve.Value(from)), onto.point(curve.Value(to)));
    case GeomAbs_Circle: {
        const auto circle = curve.Circle();
        return round(onto.point(circle.Location()), onto.way(circle.XAxis().Direction().XYZ() * circle.Radius()),
                     onto.way(circle.YAxis().Direction().XYZ() * circle.Radius()), from, to, curve, onto);
    }
    case GeomAbs_Ellipse: {
        const auto ellipse = curve.Ellipse();
        return round(onto.point(ellipse.Location()), onto.way(ellipse.XAxis().Direction().XYZ() * ellipse.MajorRadius()),
                     onto.way(ellipse.YAxis().Direction().XYZ() * ellipse.MinorRadius()), from, to, curve, onto);
    }
    default:
        return sampled(curve, onto);
    }
}

} // namespace

kernel::Shadow kernel::shadow_of(const TopoDS_Edge &edge, const Plane &plane) { return shadow(edge, Onto(plane)); }

kernel::Result<std::vector<kernel::Meet>> kernel::meets(const Shape &shape) {
    return guarded([&]() -> Result<std::vector<Meet>> {
        const auto edges = parts(shape.content().shape, TopAbs_EDGE), faces = parts(shape.content().shape, TopAbs_FACE);
        std::vector<std::vector<std::uint32_t>> around(static_cast<std::size_t>(edges.Extent()) + 1);
        for (int f = 1; f <= faces.Extent(); ++f) {
            const auto its = parts(faces(f), TopAbs_EDGE);
            for (int e = 1; e <= its.Extent(); ++e)
                if (!BRep_Tool::Degenerated(TopoDS::Edge(its(e))))
                    around[static_cast<std::size_t>(edges.FindIndex(its(e)))].push_back(static_cast<std::uint32_t>(f));
        }
        std::vector<Meet> all;
        for (std::size_t e = 1; e < around.size(); ++e)
            if (around[e].size() == 2)
                all.push_back({static_cast<std::uint32_t>(e), around[e][0], around[e][1]});
        return all;
    });
}

kernel::Result<std::vector<kernel::Shadow>> kernel::project(const Shape &shape, const std::vector<std::uint32_t> &edges, const Plane &plane) {
    return guarded([&]() -> Result<std::vector<Shadow>> {
        const auto all = parts(shape.content().shape, TopAbs_EDGE), faces = parts(shape.content().shape, TopAbs_FACE);
        // Circles around a hole: a round wall whose outside looks at its own axis ends there.
        std::vector<bool> around_hole(static_cast<std::size_t>(all.Extent()) + 1);
        for (int f = 1; f <= faces.Extent(); ++f) {
            const TopoDS_Face &face = TopoDS::Face(faces(f));
            const BRepAdaptor_Surface surface(face);
            // The axes of a cylinder make a right hand or a left one, and a reversed face looks the other way.
            if (surface.GetType() != GeomAbs_Cylinder || surface.Cylinder().Direct() != (face.Orientation() == TopAbs_REVERSED))
                continue;
            const auto its = parts(face, TopAbs_EDGE);
            for (int e = 1; e <= its.Extent(); ++e)
                around_hole[static_cast<std::size_t>(all.FindIndex(its(e)))] = true;
        }
        const Onto onto(plane);
        std::vector<Shadow> out;
        for (const auto number : edges) {
            if (number < 1 || number > static_cast<std::uint32_t>(all.Extent()))
                return Failure{Error::bad_input, "The shape has no edge " + std::to_string(number) + "."};
            const TopoDS_Edge &edge = TopoDS::Edge(all(static_cast<int>(number)));
            if (BRep_Tool::Degenerated(edge))
                return Failure{Error::bad_input, "The edge has no length."};
            auto one = shadow(edge, onto);
            one.hole = one.form == Shadow::Form::circle && around_hole[number];
            out.push_back(std::move(one));
        }
        return out;
    });
}
