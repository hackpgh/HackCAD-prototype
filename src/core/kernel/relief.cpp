#include "core/kernel/relief.h"

#include "core/kernel/inside.h"
#include "core/kernel/outline.h"
#include "core/kernel/relief_direct.h"
#include "core/kernel/retry.h"
#include "core/kernel/trace.h"

#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_BooleanOperation.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeSolid.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_Sewing.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepClass_FaceClassifier.hxx>
#include <BRepFill.hxx>
#include <BRepGProp_Face.hxx>
#include <BRepLib.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRep_Builder.hxx>
#include <Bnd_Box.hxx>
#include <ElCLib.hxx>
#include <ElSLib.hxx>
#include <Geom2dAPI_Interpolate.hxx>
#include <Geom2d_BezierCurve.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom_ConicalSurface.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_HArray1.hxx>
#include <NCollection_List.hxx>
#include <Precision.hxx>
#include <ShapeFix_Face.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <gp_Cone.hxx>
#include <gp_Cylinder.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace kernel {
namespace {

constexpr double PI = std::numbers::pi;
/** How far a tool reaches past a curved face on the side it does not work on, so that no two curved faces lie in one another, in mm. */
constexpr double LAP = 0.05;
/** Just past the floor of a sunk shape, in mm. */
constexpr double PAST = 0.01;

using Tool = ReliefTool;

/** The surface that artwork is wrapped round: a cylinder or a cone, and where a point of the artwork comes to on it. */
struct Round {
    std::variant<gp_Cylinder, gp_Cone> surface;
    double u = 0, v = 0;       ///< Where the origin of the artwork is.
    double cx = 0, cy = 0;     ///< How much of its x and y runs round the axis.
    double ax = 0, ay = 0;     ///< And along it.
    double out = 1;            ///< 1 when the face looks away from the axis, -1 inside a hole.

    [[nodiscard]] gp_Pnt2d at(const Point2 &p) const {
        const double across = p.x * cx + p.y * cy, along = p.x * ax + p.y * ay;
        if (const auto *cylinder = std::get_if<gp_Cylinder>(&surface))
            return {u + across / cylinder->Radius(), v + along};
        const auto &cone = std::get<gp_Cone>(surface);
        // On the flat sheet that the cone unrolls to, its tip is the middle of a circle.
        const double lean = std::sin(cone.SemiAngle()), start = v + cone.RefRadius() / lean, side = start < 0 ? -1 : 1;
        const double from_tip = side * std::hypot(along + start, across), turn = std::atan2(side * across, side * (along + start));
        return {u + turn / lean, from_tip - cone.RefRadius() / lean};
    }

    /** The surface at a distance outwards from the body. */
    [[nodiscard]] Handle(Geom_Surface) lifted(double by) const {
        by *= out;
        if (const auto *cylinder = std::get_if<gp_Cylinder>(&surface))
            return new Geom_CylindricalSurface(cylinder->Position(), cylinder->Radius() + by);
        const auto &cone = std::get<gp_Cone>(surface);
        auto place = cone.Position();
        place.SetLocation(place.Location().Translated(gp_Vec(place.Direction()) * (-by * std::sin(cone.SemiAngle()))));
        return new Geom_ConicalSurface(place, cone.SemiAngle(), cone.RefRadius() + by * std::cos(cone.SemiAngle()));
    }

    /** The least radius that is left when the surface is moved by `by`, about where the artwork is. */
    [[nodiscard]] double radius(double by) const {
        by *= out;
        if (const auto *cylinder = std::get_if<gp_Cylinder>(&surface))
            return cylinder->Radius() + by;
        const auto &cone = std::get<gp_Cone>(surface);
        return cone.RefRadius() + v * std::sin(cone.SemiAngle()) + by;
    }
};

/** The face as something to wrap round; nothing when it is no cylinder or cone. */
std::optional<Round> round_of(const TopoDS_Face &face, const gp_Pln &plane) {
    const BRepAdaptor_Surface surface(face);
    Round round;
    gp_Ax3 place;
    if (surface.GetType() == GeomAbs_Cylinder) {
        round.surface = surface.Cylinder();
        place = surface.Cylinder().Position();
        ElSLib::Parameters(surface.Cylinder(), plane.Location(), round.u, round.v);
    } else if (surface.GetType() == GeomAbs_Cone) {
        round.surface = surface.Cone();
        place = surface.Cone().Position();
        ElSLib::Parameters(surface.Cone(), plane.Location(), round.u, round.v);
    } else {
        return std::nullopt;
    }
    gp_Pnt point;
    gp_Vec along_u, along_v;
    surface.D1(round.u, round.v, point, along_u, along_v);
    along_u.Normalize();
    along_v.Normalize();
    const gp_Vec x(plane.XAxis().Direction()), y(plane.YAxis().Direction());
    round.cx = x.Dot(along_u);
    round.cy = y.Dot(along_u);
    round.ax = x.Dot(along_v);
    round.ay = y.Dot(along_v);
    const gp_Vec from_axis(gp_Lin(place.Axis()).Location().Translated(gp_Vec(place.Direction()) *
                               gp_Vec(place.Location(), point).Dot(gp_Vec(place.Direction()))), point);
    round.out = from_axis.Dot(gp_Vec(plane.Axis().Direction())) < 0 ? -1 : 1;
    return round;
}

/** A curve of the artwork in the parameters of the surface it is wrapped round. */
Handle(Geom2d_Curve) on_round(const Bezier &curve, const Round &round) {
    if (std::holds_alternative<gp_Cylinder>(round.surface)) { // the same curve, only stretched
        NCollection_Array1<gp_Pnt2d> poles(1, 4);
        NCollection_Array1<double> weights(1, 4);
        for (int i = 0; i < 4; ++i) {
            poles(i + 1) = round.at(curve.poles[static_cast<std::size_t>(i)]);
            weights(i + 1) = curve.weights[static_cast<std::size_t>(i)];
        }
        return new Geom2d_BezierCurve(poles, weights);
    }
    constexpr int POINTS = 33;
    const Handle(NCollection_HArray1<gp_Pnt2d>) points = new NCollection_HArray1<gp_Pnt2d>(1, POINTS);
    for (int i = 0; i < POINTS; ++i)
        points->SetValue(i + 1, round.at(point_on(curve, static_cast<double>(i) / (POINTS - 1))));
    Geom2dAPI_Interpolate through(points, false, 1e-9);
    through.Perform();
    return through.Curve();
}

/** A closed outline on a surface, each edge at the place of its curve. */
std::vector<TopoDS_Edge> edges_on(const std::vector<Handle(Geom2d_Curve)> &curves, const Handle(Geom_Surface) &surface) {
    std::vector<TopoDS_Vertex> corners;
    for (const auto &curve : curves) {
        const auto at = curve->Value(curve->FirstParameter());
        corners.push_back(BRepBuilderAPI_MakeVertex(surface->Value(at.X(), at.Y())));
    }
    std::vector<TopoDS_Edge> edges;
    for (std::size_t i = 0; i < curves.size(); ++i) {
        BRepBuilderAPI_MakeEdge edge(curves[i], surface, corners[i], corners[(i + 1) % corners.size()], curves[i]->FirstParameter(),
                                     curves[i]->LastParameter());
        edges.push_back(edge.Edge());
        BRepLib::BuildCurve3d(edges.back(), 1e-5);
    }
    return edges;
}

/** Everything that shapes are made into tools with. */
struct Work {
    const Shape &body;
    const Relief &how;
    gp_Pln plane;
    double low, high; ///< From where to where the tools reach along the normal.
};

/** The outlines of a shape, the outer one first. */
std::vector<const Outline *> outlines_of(const Profile &shape) {
    std::vector<const Outline *> all{&shape.outer};
    for (const auto &hole : shape.holes)
        all.push_back(&hole);
    return all;
}

/** The flat shape pushed along the normal, from `low` to `high`. */
Result<Tool> straight(const Profile &shape, const gp_Pln &plane, double low, double high, bool raise, std::uint32_t first_outline,
                      std::uint32_t number) {
    std::vector<std::vector<TopoDS_Edge>> pieces;
    const gp_Vec normal(plane.Axis().Direction());
    const auto flat = face_of(shape, plane.Translated(normal * low), pieces);
    if (!flat)
        return flat.failure();
    BRepPrimAPI_MakePrism prism(*flat, normal * (high - low));
    Tool tool{oriented_solid(prism.Shape()), {}, raise ? prism.FirstShape() : prism.LastShape()};
    tool.faces.emplace_back(tool.lid, From{From::What::start, number, 0}); // seen from below where it hangs over an edge
    tool.faces.emplace_back(raise ? prism.LastShape() : prism.FirstShape(), From{From::What::end, number, 0});
    for (std::size_t i = 0; i < pieces.size(); ++i)
        for (std::size_t k = 0; k < pieces[i].size(); ++k)
            for (const auto &side : prism.Generated(pieces[i][k]))
                tool.faces.emplace_back(side, From{From::What::piece, first_outline + static_cast<std::uint32_t>(i), static_cast<std::uint32_t>(k)});
    return tool;
}

/** The shape wrapped round a cylinder or a cone, from `low` to `high` outwards of it. */
Result<Tool> wrapped(const Profile &shape, const Round &round, double low, double high, bool raise, std::uint32_t first_outline,
                     std::uint32_t number) {
    if (round.radius(low) <= 0.01 || round.radius(high) <= 0.01)
        return Failure{Error::bad_input, "This is deeper than the part is round."};
    const auto inner = round.lifted(low), outer = round.lifted(high);
    BRepBuilderAPI_Sewing sewing(1e-4);
    std::vector<std::pair<TopoDS_Shape, From>> parts_made;
    std::vector<std::pair<std::vector<TopoDS_Edge>, std::vector<TopoDS_Edge>>> rings;
    double least = 1e9, most = -1e9;
    std::uint32_t outline = first_outline;
    for (const auto *one : outlines_of(shape)) {
        std::vector<Handle(Geom2d_Curve)> curves;
        std::vector<std::uint32_t> from;
        for (std::size_t i = 0; i < one->size(); ++i)
            for (const auto &free : as_beziers((*one)[i])) {
                curves.push_back(on_round(std::get<Bezier>(free), round));
                from.push_back(static_cast<std::uint32_t>(i));
                for (int k = 0; k <= 8; ++k) {
                    const double u = round.at(point_on(std::get<Bezier>(free), k / 8.0)).X();
                    least = std::min(least, u);
                    most = std::max(most, u);
                }
            }
        rings.emplace_back(edges_on(curves, inner), edges_on(curves, outer));
        for (std::size_t i = 0; i < curves.size(); ++i)
            parts_made.emplace_back(BRepFill::Face(rings.back().first[i], rings.back().second[i]), From{From::What::piece, outline, from[i]});
        ++outline;
    }
    if (most - least >= 2 * PI)
        return Failure{Error::bad_input, "This is longer than the way round the part."};
    for (const bool top : {false, true}) {
        const auto &surface = top ? outer : inner;
        std::optional<BRepBuilderAPI_MakeFace> face;
        for (const auto &ring : rings) {
            BRepBuilderAPI_MakeWire wire;
            for (const auto &edge : top ? ring.second : ring.first)
                wire.Add(edge);
            if (!wire.IsDone())
                return Failure{Error::kernel_failure, "The outline could not be wrapped round the part."};
            if (!face)
                face.emplace(surface, wire.Wire(), false);
            else
                face->Add(wire.Wire());
        }
        ShapeFix_Face right(face->Face()); // the outer outline round the surface, the holes the other way
        right.FixOrientation();
        const TopoDS_Face cap = right.Face();
        parts_made.emplace_back(cap, top == raise ? From{From::What::end, number, 0} : From{From::What::start, number, 0});
    }
    for (const auto &[made, from] : parts_made)
        sewing.Add(made);
    sewing.Perform();
    const auto shells = parts(sewing.SewedShape(), TopAbs_SHELL);
    if (shells.Extent() != 1 || sewing.NbFreeEdges() != 0)
        return Failure{Error::kernel_failure, "The outline could not be wrapped round the part."};
    TopoDS_Solid solid = BRepBuilderAPI_MakeSolid(TopoDS::Shell(shells(1)));
    BRepLib::OrientClosedSolid(solid);
    Tool tool{solid, {}, {}};
    for (const auto &[made, from] : parts_made)
        tool.faces.emplace_back(sewing.IsModified(made) ? sewing.Modified(made) : made, from);
    return tool;
}

/** The shape projected onto a face along the normal of the plane: its raised or sunk face is that face, moved. */
Result<std::vector<Tool>> projected(const Profile &shape, const TopoDS_Face &face, const Work &work, double reach, std::uint32_t first_outline,
                                    std::uint32_t number) {
    const auto pushed = straight(shape, work.plane, -reach, reach, true, first_outline, number);
    if (!pushed)
        return pushed.failure();
    BRepAlgoAPI_Common patch(face, pushed->solid);
    if (patch.HasErrors())
        return Failure{Error::kernel_failure, "The outline could not be projected onto the face."};
    const gp_Vec normal(work.plane.Axis().Direction());
    const double start = work.how.raise ? work.low : work.high, way = work.how.raise ? work.high - work.low : work.low - work.high;
    std::vector<Tool> tools;
    const auto found = parts(patch.Shape(), TopAbs_FACE);
    for (int i = 1; i <= found.Extent(); ++i) {
        const auto one = TopoDS::Face(found(i));
        double u1 = 0, u2 = 0, v1 = 0, v2 = 0;
        const BRepGProp_Face sides(one);
        sides.Bounds(u1, u2, v1, v2);
        gp_Pnt at;
        gp_Vec looks;
        sides.Normal((u1 + u2) / 2, (v1 + v2) / 2, at, looks);
        if (looks.Dot(normal) <= 0)
            continue; // the far side of the part
        gp_Trsf lift;
        lift.SetTranslation(normal * start);
        const auto own = parts(one, TopAbs_EDGE); // a face can be in several patches, as where a round one closes on itself
        BRepBuilderAPI_Transform moved(one, lift, true);
        BRepPrimAPI_MakePrism prism(moved.Shape(), normal * way);
        Tool tool{oriented_solid(prism.Shape()), {{prism.LastShape(), From{From::What::end, number, 0}}}, {}};
        for (const auto &[side, from] : pushed->faces) {
            if (from.what != From::What::piece)
                continue;
            for (const auto &edge : patch.Generated(side))
                if (own.Contains(edge))
                    for (const auto &swept : prism.Generated(moved.ModifiedShape(edge)))
                        tool.faces.emplace_back(swept, from);
        }
        tools.push_back(std::move(tool));
    }
    if (tools.empty())
        return Failure{Error::touches_nothing, "The outline does not lie on the face."};
    return tools;
}

/** Whether a sunk shape comes out on the other side: beside its outlines there is material at the top and none under the floor. */
bool goes_through(const Shape::Content &body, const std::vector<Profile> &shapes, const Work &work, const std::optional<Round> &round) {
    BRepClass3d_SolidClassifier inside(body.shape);
    const gp_Vec normal(work.plane.Axis().Direction());
    const auto here = [&](const Point2 &p, double down) {
        gp_Pnt at = ElSLib::Value(p.x, p.y, work.plane).Translated(normal * -down);
        if (round) {
            const auto uv = round->at(p);
            at = round->lifted(-down)->Value(uv.X(), uv.Y());
        }
        inside.Perform(at, Precision::Confusion());
        return inside.State() == TopAbs_IN;
    };
    std::size_t pieces = 0;
    for (const auto &shape : shapes)
        for (const auto *outline : outlines_of(shape))
            pieces += outline->size();
    const std::size_t every = pieces / 400 + 1;
    std::size_t count = 0;
    for (const auto &shape : shapes)
        for (const auto *outline : outlines_of(shape))
            for (const auto &piece : *outline)
                if (count++ % every == 0) {
                    const auto middle = point_on(std::get<Bezier>(as_beziers(piece).front()), 0.5);
                    if (here(middle, PAST) && !here(middle, work.how.depth + PAST))
                        return true;
                }
    return false;
}

/** Whether part of an outline is beside the faces it is meant for. Looks at no more than some 2,000 points. */
bool runs_over(const Shape::Content &body, const std::vector<Profile> &shapes, const Work &work, const std::optional<Round> &round,
               const TopoDS_Face &face) {
    std::size_t pieces = 0;
    for (const auto &shape : shapes)
        pieces += shape.outer.size();
    const std::size_t every = pieces / 1000 + 1;
    std::size_t count = 0;
    BRepClass3d_SolidClassifier inside(body.shape);
    const gp_Vec normal(work.plane.Axis().Direction());
    for (const auto &shape : shapes)
        for (const auto &piece : shape.outer) {
            if (count++ % every != 0)
                continue;
            for (const auto &part : as_beziers(piece))
                for (const double along : {0.0, 0.5}) {
                    const auto p = point_on(std::get<Bezier>(part), along);
                    if (!round) { // just under a flat face there is material, whichever of its pieces is there
                        inside.Perform(ElSLib::Value(p.x, p.y, work.plane).Translated(normal * -PAST), Precision::Confusion());
                        if (inside.State() != TopAbs_IN)
                            return true;
                        continue;
                    }
                    const auto uv = round->at(p);
                    const BRepClass_FaceClassifier on(face, round->lifted(0)->Value(uv.X(), uv.Y()), 1e-4);
                    if (on.State() != TopAbs_IN && on.State() != TopAbs_ON)
                        return true;
                }
        }
    return false;
}

/** Whether the boxes round two shapes overlap, so that the shapes may. */
bool any_overlap(const std::vector<Tool> &tools) {
    std::vector<Bnd_Box> boxes;
    for (const auto &tool : tools) {
        Bnd_Box box;
        BRepBndLib::Add(tool.solid, box);
        if (std::ranges::any_of(boxes, [&](const Bnd_Box &other) { return !box.IsOut(other); }))
            return true;
        boxes.push_back(box);
    }
    return false;
}

/** The body with the tools joined to it or cut from it. */
Result<Made> together(const TopoDS_Shape &body, const std::vector<Tool> &tools, bool raise, bool overlap, double fuzzy) {
    NCollection_List<TopoDS_Shape> arguments, all;
    arguments.Append(body);
    for (const auto &tool : tools)
        all.Append(tool.solid);
    BRepAlgoAPI_BooleanOperation work;
    work.SetOperation(raise ? BOPAlgo_FUSE : BOPAlgo_CUT);
    work.SetArguments(arguments);
    work.SetTools(all);
    work.SetNonDestructive(true);
    work.SetRunParallel(tools.size() > 8);
    if (fuzzy > 0)
        work.SetFuzzyValue(fuzzy);
    work.Build();
    if (work.HasErrors())
        return Failure{Error::kernel_failure, "The geometry kernel could not combine the artwork and the part."};
    if (raise || overlap)
        work.SimplifyResult();
    const auto solids = parts(work.Shape(), TopAbs_SOLID);
    if (solids.IsEmpty())
        return Failure{Error::empty_result, "The cut removes the whole shape."};
    const auto good = checked(solids.Extent() == 1 ? solids(1) : work.Shape());
    if (!good)
        return good.failure();
    Trace trace(good->content().shape);
    trace.follow(work, body, 0);
    for (const auto &tool : tools)
        for (const auto &[face, from] : tool.faces) {
            if (!work.IsDeleted(face))
                trace.add(face, from);
            for (const auto &now : work.Modified(face))
                trace.add(now, from);
        }
    return Made{*good, std::move(trace).faces()};
}

/** What the faces come from when the body of the second step is the result of the first. */
Made after(const Made &first, const Made &second) {
    Made made{second.shape, {}};
    for (const auto &face : second.faces) {
        std::vector<From> all;
        for (const auto &from : face)
            if (from.what == From::What::face && from.operand == 0)
                all.insert(all.end(), first.faces[from.number - 1].begin(), first.faces[from.number - 1].end());
            else
                all.push_back(from);
        std::ranges::sort(all);
        all.erase(std::ranges::unique(all).begin(), all.end());
        made.faces.push_back(std::move(all));
    }
    return made;
}

} // namespace

Outline as_beziers(const Curve &curve) {
    if (const auto *line = std::get_if<Line>(&curve)) {
        const auto on = [&](double t) { return Point2{line->from.x + (line->to.x - line->from.x) * t, line->from.y + (line->to.y - line->from.y) * t}; };
        return {Bezier{{line->from, on(1.0 / 3), on(2.0 / 3), line->to}}};
    }
    if (std::holds_alternative<Bezier>(curve))
        return {curve};
    Point2 centre;
    double radius = 0, start = 0, span = 2 * PI;
    Point2 first, last;
    if (const auto *circle = std::get_if<Circle>(&curve)) {
        centre = circle->centre;
        radius = circle->radius;
        first = last = {centre.x + radius, centre.y};
    } else {
        const auto &arc = std::get<Arc>(curve);
        const double bx = arc.through.x - arc.from.x, by = arc.through.y - arc.from.y, cx = arc.to.x - arc.from.x, cy = arc.to.y - arc.from.y;
        const double d = 2 * (bx * cy - by * cx);
        if (std::abs(d) < 1e-12)
            return as_beziers(Line{arc.from, arc.to});
        const double b2 = bx * bx + by * by, c2 = cx * cx + cy * cy;
        const double x = (cy * b2 - by * c2) / d, y = (bx * c2 - cx * b2) / d;
        centre = {arc.from.x + x, arc.from.y + y};
        radius = std::hypot(x, y);
        start = std::atan2(-y, -x);
        const auto ahead = [&](const Point2 &p) {
            const double turn = std::atan2(p.y - centre.y, p.x - centre.x) - start;
            return turn < 0 ? turn + 2 * PI : turn;
        };
        span = ahead(arc.to);
        if (ahead(arc.through) > span)
            span -= 2 * PI;
        first = arc.from;
        last = arc.to;
    }
    const int count = std::max(1, static_cast<int>(std::ceil(std::abs(span) / (PI / 2) - 1e-9)));
    Outline all;
    for (int i = 0; i < count; ++i) {
        const double a = start + span * i / count, b = start + span * (i + 1) / count, half = (b - a) / 2, weight = std::cos(half);
        const auto on = [&](double angle, double r) { return Point2{centre.x + r * std::cos(angle), centre.y + r * std::sin(angle)}; };
        const Point2 from = i == 0 ? first : on(a, radius), to = i + 1 == count ? last : on(b, radius), top = on(a + half, radius / weight);
        // The exact quadratic with weights 1, w, 1, raised to a cubic.
        const double raised = (1 + 2 * weight) / 3;
        const auto between_them = [&](const Point2 &end) {
            return Point2{(end.x + 2 * weight * top.x) / (3 * raised), (end.y + 2 * weight * top.y) / (3 * raised)};
        };
        all.emplace_back(Bezier{{from, between_them(from), between_them(to), to}, {1, raised, raised, 1}});
    }
    return all;
}

Result<Relieved> relief(const Shape &body, const std::vector<Profile> &shapes, const Relief &how) {
    return guarded([&]() -> Result<Relieved> {
        const auto plane = plane_of(how.plane);
        const auto faces = parts(body.content().shape, TopAbs_FACE);
        if (!plane || how.face < 1 || how.face > static_cast<std::uint32_t>(faces.Extent()))
            return Failure{Error::bad_input, "The face for the artwork cannot be used."};
        if (shapes.empty())
            return Failure{Error::bad_input, "There is nothing to raise or engrave."};
        if (!how.through && (!usable(how.depth) || how.depth <= 0.001))
            return Failure{Error::zero_distance, "The height or depth must be more than 0.001 mm."};
        const auto face = TopoDS::Face(faces(static_cast<int>(how.face)));
        const bool flat = BRepAdaptor_Surface(face).GetType() == GeomAbs_Plane;
        const auto round = flat ? std::nullopt : round_of(face, *plane);
        Bnd_Box box;
        BRepBndLib::Add(body.content().shape, box);
        const double size = std::sqrt(box.SquareExtent()) + 1;
        double depth = how.depth;
        if (how.through && !how.raise)
            depth = round ? std::min(size, round->out > 0 ? round->radius(0) - 0.02 : size) : size;
        const double lap = flat ? 0 : LAP;
        const Work work{body, how, *plane, how.raise ? -lap : -depth, how.raise ? depth : lap};
        if (!how.raise && !how.through && goes_through(body.content(), shapes, work, round))
            return Failure{Error::bad_input, "This goes through the part."};

        std::vector<Tool> tools;
        std::uint32_t outline = 0, number = 0;
        for (const auto &shape : shapes) {
            if (!flat && !round) {
                const auto made = projected(shape, face, work, size, outline, number);
                if (!made)
                    return made.failure();
                tools.insert(tools.end(), made->begin(), made->end());
            } else {
                auto made = round ? wrapped(shape, *round, work.low, work.high, how.raise, outline, number)
                                  : straight(shape, *plane, work.low, work.high, how.raise, outline, number);
                if (!made)
                    return made.failure();
                tools.push_back(*made);
            }
            outline += static_cast<std::uint32_t>(1 + shape.holes.size());
            ++number;
        }
        const bool over = (flat || round) && runs_over(body.content(), shapes, work, round, face);
        // What stands alone on a flat face is set into it as it is; only the rest has to be compared with the part.
        std::optional<Made> start;
        if (flat && !how.through) {
            auto set = set_into(body.content().shape, face, *plane, shapes, tools, how.raise, depth);
            if (!set)
                return set.failure();
            if (set->rest.empty())
                return Relieved{std::move(*set->made), 0, over};
            if (set->made) {
                std::vector<Tool> rest;
                for (const auto number_left : set->rest)
                    rest.push_back(tools[number_left]);
                tools = std::move(rest);
                start = std::move(set->made);
            }
        }
        const auto &solid = start ? start->shape.content().shape : body.content().shape;
        const bool overlap = any_overlap(tools);
        double tolerance = 0;
        auto made = with_tolerances([&](double fuzzy) { return guarded([&] { return together(solid, tools, how.raise, overlap, fuzzy); }); }, &tolerance);
        if (!made)
            return made.failure();
        return Relieved{start ? after(*start, *made) : *made, tolerance, over};
    });
}

Result<Extent> extent_of(const Shape &body, const std::vector<std::uint32_t> &faces, const Plane &plane) {
    return guarded([&]() -> Result<Extent> {
        const auto level = plane_of(plane);
        const auto all = parts(body.content().shape, TopAbs_FACE);
        if (!level)
            return Failure{Error::bad_input, "The face for the artwork cannot be used."};
        gp_Trsf to_plane;
        to_plane.SetTransformation(gp_Ax3(level->Position()));
        Bnd_Box box;
        for (const auto number : faces)
            if (number >= 1 && number <= static_cast<std::uint32_t>(all.Extent()))
                BRepBndLib::AddOptimal(all(static_cast<int>(number)).Moved(TopLoc_Location(to_plane)), box, false, false);
        if (box.IsVoid())
            return Failure{Error::bad_input, "The face for the artwork cannot be used."};
        double x0 = 0, y0 = 0, z0 = 0, x1 = 0, y1 = 0, z1 = 0;
        box.Get(x0, y0, z0, x1, y1, z1);
        return Extent{{x0, y0}, {x1, y1}};
    });
}

} // namespace kernel
