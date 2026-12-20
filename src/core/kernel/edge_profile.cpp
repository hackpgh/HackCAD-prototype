/**
 * @file
 * A profile run round edges of a body (R-FEAT-026).
 */
#include "core/kernel/edge_profiles.h"

#include "core/kernel/anatomy.h"
#include "core/kernel/inside.h"
#include "core/kernel/outline.h"
#include "core/kernel/splits.h"
#include "core/kernel/trace.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp_Face.hxx>
#include <BRepLProp_CLProps.hxx>
#include <BRepOffsetAPI_MakePipeShell.hxx>
#include <BRep_Tool.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom_Curve.hxx>
#include <TopExp.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace kernel {
namespace {

/** A length to 0.01 mm, without the zeros at the end: "5", "2.5", "0.35". */
std::string hundredths(double value) {
    const long long whole = std::llround(std::abs(value) * 100);
    std::string text = (value < 0 && whole ? "-" : "") + std::to_string(whole / 100);
    if (const long long rest = whole % 100; rest) {
        text += "." + std::to_string(rest / 10);
        if (rest % 10)
            text += std::to_string(rest % 10);
    }
    return text;
}

Vec3 vec(const gp_XYZ &p) { return {p.X(), p.Y(), p.Z()}; }

/** An edge of a chain and whether the chain runs along it. */
struct Link {
    std::uint32_t edge = 0;
    bool forward = true; ///< In chains_of(): it enters at its first corner; in laid(): it runs the way its curve does.
};

/** A chain of edges, its wire, where it starts and how the profile lies there. */
struct Chain {
    std::vector<Link> links;
    bool closed = false;
    TopoDS_Wire spine;
    gp_Pnt start;
    gp_Vec tangent, x, y;
    gp_Vec held;         ///< The normal of the flat face the chain lies in, which the profile keeps its angle to.
    bool flat = false;   ///< Whether it lies in that face's plane.
};

/** The edges in chains, each in order: `bad_input` where more than two meet at a corner. */
Result<std::vector<Chain>> chains_of(const Anatomy &anatomy, const std::vector<std::uint32_t> &picked) {
    std::map<std::uint32_t, std::vector<std::uint32_t>> at; // the picked edges at each corner
    for (const auto edge : picked) {
        if (edge < 1 || edge > anatomy.edges.size())
            return Failure{Error::lost_reference, "An edge it runs round is not there."};
        const auto &e = anatomy.edges[edge - 1];
        at[e.from].push_back(edge);
        if (e.to != e.from)
            at[e.to].push_back(edge);
    }
    for (const auto &[corner, edges] : at)
        if (edges.size() > 2)
            return Failure{Error::bad_input, "The edges branch at a corner: pick one line of edges at a time."};
    std::vector<std::uint32_t> left = picked;
    std::sort(left.begin(), left.end());
    left.erase(std::unique(left.begin(), left.end()), left.end());
    std::vector<Chain> chains;
    while (!left.empty()) {
        // An open chain starts at a corner with one edge, the lowest such edge first.
        std::uint32_t first = left.front(), corner = anatomy.edges[first - 1].from;
        for (const auto edge : left) {
            const auto &e = anatomy.edges[edge - 1];
            if (at[e.from].size() == 1 || at[e.to].size() == 1) {
                first = edge;
                corner = at[e.from].size() == 1 ? e.from : e.to;
                break;
            }
        }
        Chain chain;
        for (std::uint32_t edge = first; edge != 0;) {
            const auto &e = anatomy.edges[edge - 1];
            chain.links.push_back({edge, e.from == corner});
            std::erase(left, edge);
            corner = e.from == corner ? e.to : e.from;
            std::uint32_t next = 0;
            for (const auto other : at[corner])
                if (std::find(left.begin(), left.end(), other) != left.end())
                    next = other;
            edge = next;
        }
        const auto &last = anatomy.edges[chain.links.back().edge - 1];
        const auto &head = anatomy.edges[chain.links.front().edge - 1];
        const auto start = chain.links.front().forward ? head.from : head.to;
        chain.closed = (chain.links.back().forward ? last.to : last.from) == start && at[start].size() != 1;
        chains.push_back(std::move(chain));
    }
    return chains;
}

/** The distance from a point to a shape. */
double distance(const gp_Pnt &point, const TopoDS_Shape &shape) {
    const BRepExtrema_DistShapeShape found(BRepBuilderAPI_MakeVertex(point).Vertex(), shape);
    return found.IsDone() ? found.Value() : 1e9;
}

/** The outward normal of a face at a parameter of one of its edges. */
gp_Vec normal_at(const TopoDS_Edge &edge, const TopoDS_Face &face, double at) {
    double first = 0, last = 0;
    const auto curve = BRep_Tool::CurveOnSurface(edge, face, first, last);
    gp_Pnt point;
    gp_Vec normal(0, 0, 1);
    if (curve.IsNull())
        return normal;
    const gp_Pnt2d uv = curve->Value(at);
    BRepGProp_Face(face).Normal(uv.X(), uv.Y(), point, normal);
    return normal.Magnitude() > 1e-12 ? normal.Normalized() : gp_Vec(0, 0, 1);
}

/** The way the chain runs along an edge at a parameter of its curve, of length 1: the way the curve runs when `along`. */
gp_Vec tangent_at(const TopoDS_Edge &edge, double at, bool along) {
    const BRepAdaptor_Curve curve(edge);
    gp_Pnt point;
    gp_Vec tangent;
    curve.D1(at, point, tangent);
    tangent.Normalize();
    return along ? tangent : tangent.Reversed();
}

/** An edge, or a piece of its curve, the way the chain runs: the way the curve runs when `along`. */
TopoDS_Edge piece_of(const TopoDS_Edge &edge, double from, double to, bool along) {
    double first = 0, last = 0;
    const auto curve = BRep_Tool::Curve(edge, first, last);
    TopoDS_Edge made = BRepBuilderAPI_MakeEdge(curve, from, to).Edge();
    return along ? made : TopoDS::Edge(made.Reversed());
}

/** Whether a chain runs along the curve of each of its edges, found from where they meet. */
std::vector<bool> directions(const std::vector<TopoDS_Edge> &edges) {
    const auto ends = [](const TopoDS_Edge &edge) {
        const BRepAdaptor_Curve curve(edge);
        return std::pair{curve.Value(curve.FirstParameter()), curve.Value(curve.LastParameter())};
    };
    std::vector<bool> along(edges.size(), true);
    if (edges.size() < 2)
        return along;
    const auto [a, b] = ends(edges[0]);
    const auto [c, d] = ends(edges[1]);
    along[0] = std::min(b.Distance(c), b.Distance(d)) <= std::min(a.Distance(c), a.Distance(d));
    gp_Pnt at = along[0] ? b : a;
    for (std::size_t i = 1; i < edges.size(); ++i) {
        const auto [from, to] = ends(edges[i]);
        along[i] = from.Distance(at) <= to.Distance(at);
        at = along[i] ? to : from;
    }
    return along;
}

/** The spine of a chain, and the point, tangent and frame of the profile at its start (R-FEAT-026 C2). */
Result<Chain> laid(Chain chain, const TopoDS_Shape &body, const Anatomy &anatomy, const EdgeRun &how) {
    const auto edges = parts(body, TopAbs_EDGE);
    const auto faces = parts(body, TopAbs_FACE);
    const auto edge = [&](std::uint32_t n) { return TopoDS::Edge(edges(static_cast<int>(n))); };
    std::vector<TopoDS_Edge> ordered;
    for (const auto &link : chain.links)
        ordered.push_back(edge(link.edge));
    const auto along = directions(ordered);
    for (std::size_t i = 0; i < chain.links.size(); ++i)
        chain.links[i].forward = along[i];
    const auto &head = chain.links.front();
    const TopoDS_Edge &first = ordered.front();
    const BRepAdaptor_Curve curve(first);
    const double low = curve.FirstParameter(), high = curve.LastParameter(), middle = (low + high) / 2;
    // A closed chain starts in the middle of its first edge, where it runs smoothly; an open one at its free end.
    const double at = chain.closed ? middle : (head.forward ? low : high);
    BRepBuilderAPI_MakeWire wire;
    if (chain.closed)
        wire.Add(head.forward ? piece_of(first, middle, high, true) : piece_of(first, low, middle, false));
    else
        wire.Add(piece_of(first, low, high, head.forward));
    for (std::size_t i = 1; i < chain.links.size(); ++i) {
        const BRepAdaptor_Curve one(ordered[i]);
        wire.Add(piece_of(ordered[i], one.FirstParameter(), one.LastParameter(), chain.links[i].forward));
        if (!wire.IsDone())
            return Failure{Error::bad_input, "The edges do not join up into a line."};
    }
    if (chain.closed)
        wire.Add(head.forward ? piece_of(first, low, middle, true) : piece_of(first, middle, high, false));
    if (!wire.IsDone())
        return Failure{Error::bad_input, "The edges do not join up into a line."};
    chain.spine = wire.Wire();
    chain.start = curve.Value(at);
    chain.tangent = tangent_at(first, at, head.forward);

    // The face the profile's x axis lies in: the one that most edges of the chain bound, else the one facing up most.
    const auto &sides = anatomy.edges[head.edge - 1];
    if (sides.first == 0 || sides.second == 0 || sides.first == sides.second)
        return Failure{Error::bad_input, "An edge it runs round does not lie between two faces."};
    const auto bounds = [&](std::uint32_t face) {
        return std::count_if(chain.links.begin(), chain.links.end(), [&](const Link &link) {
            return anatomy.edges[link.edge - 1].first == face || anatomy.edges[link.edge - 1].second == face;
        });
    };
    const auto face = [&](std::uint32_t n) { return TopoDS::Face(faces(static_cast<int>(n))); };
    std::uint32_t in = sides.first, other = sides.second;
    const auto a = bounds(in), b = bounds(other);
    if (b > a || (b == a && normal_at(first, face(other), at).Z() > normal_at(first, face(in), at).Z() + 1e-9))
        std::swap(in, other);
    const gp_Vec normal = normal_at(first, face(in), at);
    gp_Vec x = chain.tangent.Crossed(normal);
    if (x.Magnitude() < 1e-9)
        return Failure{Error::bad_input, "The edge runs across the face."};
    x.Normalize();
    const auto nearer = [&](const gp_Vec &way, const TopoDS_Face &on) {
        return distance(chain.start.Translated(way * 0.01), on) <= distance(chain.start.Translated(way * -0.01), on) ? way : way.Reversed();
    };
    x = nearer(x, face(in));
    gp_Vec y = nearer(chain.tangent.Crossed(x).Normalized(), face(other));
    if (how.other_side)
        x.Reverse();
    if (how.upside_down)
        y.Reverse();
    chain.x = x;
    chain.y = y;
    chain.held = normal;
    // The chain lies in the plane of a flat face when all its edges do.
    chain.flat = true;
    for (const auto &link : chain.links) {
        const BRepAdaptor_Curve curve(edge(link.edge));
        for (int i = 0; i <= 8 && chain.flat; ++i) {
            const auto p = curve.Value(curve.FirstParameter() + (curve.LastParameter() - curve.FirstParameter()) * i / 8);
            chain.flat = std::abs(gp_Vec(chain.start, p).Dot(normal)) < 1e-6;
        }
    }
    return chain;
}

/** The plane of the profile at the start of a chain, moved by the inset. */
Plane frame_of(const Chain &chain, double inset) {
    const gp_Pnt origin = chain.start.Translated(chain.x * inset);
    return {vec(origin.XYZ()), vec(chain.x.XYZ()), vec(chain.x.Crossed(chain.y).XYZ())};
}

/** Each piece of a grown outline: the piece of the outline it was grown from, the one it runs beside. */
std::vector<std::uint32_t> grown_from(const Outline &grown, const Outline &original) {
    const auto ends = [](const Curve &curve) -> std::pair<Point2, Point2> {
        if (const auto *line = std::get_if<Line>(&curve))
            return {line->from, line->to};
        if (const auto *arc = std::get_if<Arc>(&curve))
            return {arc->from, arc->to};
        const auto &circle = std::get<Circle>(curve);
        return {circle.centre, circle.centre};
    };
    // How far a point is from the line or circle of a piece.
    const auto off = [](const Curve &curve, const Point2 &p) {
        if (const auto *line = std::get_if<Line>(&curve)) {
            const double dx = line->to.x - line->from.x, dy = line->to.y - line->from.y, length = std::hypot(dx, dy);
            return length < 1e-12 ? std::hypot(p.x - line->from.x, p.y - line->from.y)
                                  : std::abs((p.x - line->from.x) * dy - (p.y - line->from.y) * dx) / length;
        }
        const auto [a, b] = std::pair{std::get_if<Arc>(&curve), std::get_if<Circle>(&curve)};
        Point2 centre;
        double radius = 0;
        if (b) {
            centre = b->centre;
            radius = b->radius;
        } else {
            // The centre of the circle through the three points of the arc.
            const double ax = a->from.x, ay = a->from.y, bx = a->through.x, by = a->through.y, cx = a->to.x, cy = a->to.y;
            const double d = 2 * (ax * (by - cy) + bx * (cy - ay) + cx * (ay - by));
            if (std::abs(d) < 1e-12)
                return 1e9;
            centre = {((ax * ax + ay * ay) * (by - cy) + (bx * bx + by * by) * (cy - ay) + (cx * cx + cy * cy) * (ay - by)) / d,
                      ((ax * ax + ay * ay) * (cx - bx) + (bx * bx + by * by) * (ax - cx) + (cx * cx + cy * cy) * (bx - ax)) / d};
            radius = std::hypot(ax - centre.x, ay - centre.y);
        }
        return std::abs(std::hypot(p.x - centre.x, p.y - centre.y) - radius);
    };
    std::vector<std::uint32_t> from;
    for (const auto &piece : grown) {
        const auto [a, b] = ends(piece);
        const Point2 middle{(a.x + b.x) / 2, (a.y + b.y) / 2};
        std::uint32_t best = 0;
        double nearest = 1e18;
        for (std::size_t i = 0; i < original.size(); ++i) {
            // Beside the piece: both ends equally far from its line; then the nearest.
            const auto [c, d] = ends(original[i]);
            const Point2 its{(c.x + d.x) / 2, (c.y + d.y) / 2};
            const double score = std::abs(off(original[i], a) - off(original[i], b)) * 1e3 + off(original[i], middle) +
                                 std::hypot(middle.x - its.x, middle.y - its.y) * 1e-3;
            if (score < nearest) {
                nearest = score;
                best = static_cast<std::uint32_t>(i);
            }
        }
        from.push_back(best);
    }
    return from;
}

/** The profile's points, sampled along its outlines, in the plane of a frame. */
std::vector<Point2> samples(const std::vector<Drawn> &outlines, const gp_Pnt &origin, const gp_Vec &x, const gp_Vec &y) {
    std::vector<Point2> points;
    for (const auto &outline : outlines)
        for (const auto &piece : outline.edges) {
            const BRepAdaptor_Curve curve(piece);
            for (int i = 0; i <= 16; ++i) {
                const gp_Vec v(origin, curve.Value(curve.FirstParameter() + (curve.LastParameter() - curve.FirstParameter()) * i / 16));
                points.push_back({v.Dot(x), v.Dot(y)});
            }
        }
    return points;
}

/** The first curved edge of a chain whose axis the profile reaches (R-FEAT-026 C6), with its radius. */
std::optional<Failure> too_tight(const Chain &chain, const TopoDS_Shape &body, const std::vector<Point2> &profile) {
    if (!chain.flat)
        return std::nullopt;
    const auto edges = parts(body, TopAbs_EDGE);
    const double sx = chain.x.Dot(chain.tangent.Crossed(chain.held)) > 0 ? 1 : -1;
    for (const auto &link : chain.links) {
        const TopoDS_Edge &edge = TopoDS::Edge(edges(static_cast<int>(link.edge)));
        const BRepAdaptor_Curve curve(edge);
        if (curve.GetType() == GeomAbs_Line)
            continue;
        const double at = (curve.FirstParameter() + curve.LastParameter()) / 2;
        BRepLProp_CLProps props(curve, at, 2, 1e-7);
        if (!props.IsTangentDefined() || props.Curvature() < 1e-9)
            continue;
        const double radius = 1 / props.Curvature();
        gp_Dir towards;
        props.Normal(towards);
        const gp_Vec tangent = tangent_at(edge, at, link.forward);
        const gp_Vec x = tangent.Crossed(chain.held).Normalized() * sx;
        // The y axis keeps its angle to the face's normal: it is the one at the start turned with the tangent.
        const double sy = chain.y.Dot(chain.tangent.Crossed(chain.x)) > 0 ? 1 : -1;
        const gp_Vec y = tangent.Crossed(x).Normalized() * sy;
        const double ix = x.Dot(gp_Vec(towards)), iy = y.Dot(gp_Vec(towards));
        double reach = -1e9;
        for (const auto &p : profile)
            reach = std::max(reach, p.x * ix + p.y * iy);
        if (reach >= radius - 1e-6)
            return Failure{Error::corner_too_tight,
                           "The profile reaches " + hundredths(reach) + " mm towards the axis of a corner of " + hundredths(radius) + " mm.",
                           radius, link.edge};
    }
    return std::nullopt;
}

/** The profile swept along a chain: one outline of it. */
Result<Made> piped(const Chain &chain, const Drawn &outline, std::uint32_t number, const std::vector<std::uint32_t> &from) {
    BRepOffsetAPI_MakePipeShell pipe(chain.spine);
    pipe.SetTransitionMode(BRepBuilderAPI_RightCorner);
    if (chain.flat)
        pipe.SetMode(gp_Dir(chain.held));
    else
        pipe.SetMode(false);
    pipe.Add(outline.wire, false, false);
    pipe.Build();
    if (!pipe.IsDone() || !pipe.MakeSolid())
        return Failure{Error::kernel_failure, "The geometry kernel could not run the profile round the edges."};
    const auto good = checked(oriented_solid(pipe.Shape()));
    if (!good)
        return Failure{Error::self_crossing, "The profile runs into itself round the edges."};
    Trace trace(good->content().shape);
    for (std::size_t i = 0; i < outline.edges.size(); ++i)
        for (const auto &side : pipe.Generated(outline.edges[i]))
            trace.add(side, {From::What::piece, number, i < from.size() ? from[i] : static_cast<std::uint32_t>(i)});
    if (!chain.closed) {
        trace.add(pipe.FirstShape(), {From::What::start, 0, 0});
        trace.add(pipe.LastShape(), {From::What::end, 0, 0});
    }
    return Made{*good, std::move(trace).faces()};
}

/** What the faces of a cut come from, in terms of what its operands came from. */
Made through_cut(const Made &cut, const Made &first, const Made &second) {
    Made made{cut.shape, {}};
    for (const auto &froms : cut.faces) {
        std::vector<From> all;
        for (const From &one : froms) {
            const Made &operand = one.operand == 0 ? first : second;
            if (one.what == From::What::face && one.number >= 1 && one.number <= operand.faces.size())
                all.insert(all.end(), operand.faces[one.number - 1].begin(), operand.faces[one.number - 1].end());
        }
        std::sort(all.begin(), all.end());
        all.erase(std::unique(all.begin(), all.end()), all.end());
        made.faces.push_back(std::move(all));
    }
    return made;
}

/** The chains of the edges, laid. */
Result<std::vector<Chain>> laid_chains(const Shape &body, const EdgeRun &how) {
    if (how.edges.empty())
        return Failure{Error::bad_input, "Pick the edges to run the profile round."};
    if (!usable(how.inset) || !usable(how.grow))
        return Failure{Error::bad_input, "The inset cannot be used."};
    const auto anatomy = kernel::anatomy(body);
    if (!anatomy)
        return anatomy.failure();
    const auto chains = chains_of(*anatomy, how.edges);
    if (!chains)
        return chains.failure();
    std::vector<Chain> all;
    for (const auto &chain : *chains) {
        auto one = laid(chain, body.content().shape, *anatomy, how);
        if (!one)
            return one.failure();
        all.push_back(*one);
    }
    return all;
}

} // namespace

Result<std::vector<Plane>> edge_frames(const Shape &body, const EdgeRun &how) {
    return guarded([&]() -> Result<std::vector<Plane>> {
        const auto chains = laid_chains(body, how);
        if (!chains)
            return chains.failure();
        std::vector<Plane> frames;
        for (const auto &chain : *chains)
            frames.push_back(frame_of(chain, how.inset));
        return frames;
    });
}

Result<std::vector<Made>> along_edges(const Shape &body, const Profile &profile, const EdgeRun &how) {
    return guarded([&]() -> Result<std::vector<Made>> {
        const auto chains = laid_chains(body, how);
        if (!chains)
            return chains.failure();
        // The outlines grown by the gap; a hole the other way.
        std::vector<Outline> outlines{profile.outer};
        outlines.insert(outlines.end(), profile.holes.begin(), profile.holes.end());
        std::vector<std::vector<std::uint32_t>> from;
        for (std::size_t i = 0; i < outlines.size(); ++i) {
            if (const auto bad = bad_number(outlines[i]))
                return *bad;
            std::vector<std::uint32_t> same(outlines[i].size());
            for (std::size_t n = 0; n < same.size(); ++n)
                same[n] = static_cast<std::uint32_t>(n);
            if (std::abs(how.grow) > 1e-9) {
                const auto bigger = grown(outlines[i], Plane{}, i == 0 ? how.grow : -how.grow);
                if (!bigger)
                    return Failure{Error::bad_input, "The profile cannot be made " +
                                                         std::string(how.grow > 0 ? "larger" : "smaller") + " by the gap of the fit."};
                same = grown_from(*bigger, outlines[i]);
                outlines[i] = *bigger;
            }
            from.push_back(std::move(same));
        }
        std::vector<Made> made;
        for (const auto &chain : *chains) {
            const auto plane = plane_of(frame_of(chain, how.inset));
            if (!plane)
                return Failure{Error::bad_input, "The profile has no plane on the edge."};
            std::vector<Drawn> drawn;
            for (const auto &outline : outlines) {
                auto one = wire_of(outline, *plane);
                if (!one)
                    return one.failure();
                drawn.push_back(std::move(*one));
            }
            if (const auto tight = too_tight(chain, body.content().shape, samples(drawn, chain.start, chain.x, chain.y)))
                return *tight;
            auto all = piped(chain, drawn[0], 0, from[0]);
            if (!all)
                return all.failure();
            for (std::size_t i = 1; i < drawn.size(); ++i) {
                const auto hole = piped(chain, drawn[i], static_cast<std::uint32_t>(i), from[i]);
                if (!hole)
                    return hole.failure();
                const auto cut = combine_traced(Boolean::cut, all->shape, hole->shape);
                if (!cut)
                    return cut.failure();
                all = through_cut(*cut, *all, *hole);
            }
            made.push_back(*all);
        }
        return made;
    });
}

} // namespace kernel
