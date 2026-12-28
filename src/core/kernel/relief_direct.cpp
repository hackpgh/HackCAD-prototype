#include "core/kernel/relief_direct.h"

#include "core/kernel/apart.h"
#include "core/kernel/inside.h"
#include "core/kernel/trace.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBndLib.hxx>
#include <BRepTools_WireExplorer.hxx>
#include <BRep_Builder.hxx>
#include <Bnd_Box.hxx>
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Iterator.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Solid.hxx>
#include <TopoDS_Wire.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace kernel {
namespace {

/** Up to so many shapes the whole result is checked once more. */
constexpr std::size_t CHECKED_WHOLE = 200;

using Edges = NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher>;

/** The points of an edge seen on the plane, from its start to its end. */
Ring points_of(const TopoDS_Edge &edge, const gp_Trsf &to_plane) {
    Ring ring;
    if (BRep_Tool::Degenerated(edge))
        return ring;
    const BRepAdaptor_Curve curve(edge);
    const auto add = [&](const gp_Pnt &point) {
        const auto at = point.Transformed(to_plane);
        ring.push_back({at.X(), at.Y()});
    };
    if (curve.GetType() == GeomAbs_Line) {
        add(curve.Value(curve.FirstParameter()));
        add(curve.Value(curve.LastParameter()));
    } else {
        const GCPnts_QuasiUniformDeflection points(curve, APART / 2);
        for (int i = 1; points.IsDone() && i <= points.NbPoints(); ++i)
            add(points.Value(i));
    }
    if (edge.Orientation() == TopAbs_REVERSED)
        std::ranges::reverse(ring);
    return ring;
}

/** What the shapes have to keep away from. */
struct Around {
    std::vector<Ring> face, walls;
    std::vector<Upright> taken;
};

/** Whether a face stands upright on the plane, so that it is seen as a line. */
bool upright(const TopoDS_Face &face, const gp_Dir &normal) {
    const BRepAdaptor_Surface surface(face);
    if (surface.GetType() == GeomAbs_Plane)
        return std::abs(surface.Plane().Axis().Direction().Dot(normal)) < 1e-9;
    return surface.GetType() == GeomAbs_Cylinder && 1 - std::abs(surface.Cylinder().Axis().Direction().Dot(normal)) < 1e-12;
}

/** Looks at the body where the shapes come to: from just beside the face to a little past the depth. */
std::optional<Around> around_of(const TopoDS_Shape &body, const TopoDS_Face &face, const gp_Pln &plane, bool raise, double depth) {
    gp_Trsf to_plane;
    to_plane.SetTransformation(gp_Ax3(plane.Position()));
    Around around;
    for (TopoDS_Iterator wire(face); wire.More(); wire.Next()) {
        if (wire.Value().ShapeType() != TopAbs_WIRE)
            return std::nullopt;
        Ring ring;
        std::size_t edges = 0;
        for (BRepTools_WireExplorer edge(TopoDS::Wire(wire.Value()), face); edge.More(); edge.Next(), ++edges) {
            const auto points = points_of(edge.Current(), to_plane);
            if (points.empty())
                return std::nullopt;
            ring.insert(ring.end(), points.begin(), points.end());
        }
        std::size_t all = 0;
        for (TopoDS_Iterator edge(wire.Value()); edge.More(); edge.Next())
            ++all;
        if (all != edges) // not one simple loop
            return std::nullopt;
        around.face.push_back(std::move(ring));
    }
    const double least = std::min(0.001, depth / 2), from = raise ? least : -depth - APART, to = raise ? depth + APART : -least;
    for (TopExp_Explorer other(body, TopAbs_FACE); other.More(); other.Next()) {
        if (other.Current().IsSame(face))
            continue;
        Bnd_Box box;
        BRepBndLib::AddOptimal(other.Current().Moved(TopLoc_Location(to_plane)), box, false, false);
        double x0 = 0, y0 = 0, z0 = 0, x1 = 0, y1 = 0, z1 = 0;
        box.Get(x0, y0, z0, x1, y1, z1);
        if (z1 < from || z0 > to)
            continue;
        if (!upright(TopoDS::Face(other.Current()), plane.Axis().Direction())) {
            around.taken.push_back({{x0, y0}, {x1, y1}});
            continue;
        }
        for (TopExp_Explorer edge(other.Current(), TopAbs_EDGE); edge.More(); edge.Next())
            if (auto points = points_of(TopoDS::Edge(edge.Current()), to_plane); points.size() >= 2)
                around.walls.push_back(std::move(points));
    }
    return around;
}

/** A face with the same surface as another one and no outlines yet. */
TopoDS_Face bare(const TopoDS_Face &face) {
    auto made = TopoDS::Face(face.EmptyCopied());
    BRep_Builder().NaturalRestriction(made, false);
    return made;
}

/** The body again with faces in the place of one of them. */
TopoDS_Shape rebuilt(const TopoDS_Shape &shape, const TopoDS_Shape &old, const std::vector<TopoDS_Shape> &faces) {
    const BRep_Builder build;
    if (shape.ShapeType() == TopAbs_COMPOUND) {
        TopoDS_Compound all;
        build.MakeCompound(all);
        for (TopoDS_Iterator part(shape); part.More(); part.Next())
            build.Add(all, rebuilt(part.Value(), old, faces));
        return all;
    }
    if (shape.ShapeType() == TopAbs_SOLID) {
        TopoDS_Solid solid;
        build.MakeSolid(solid);
        for (TopoDS_Iterator part(shape); part.More(); part.Next())
            build.Add(solid, rebuilt(part.Value(), old, faces));
        return solid;
    }
    if (shape.ShapeType() != TopAbs_SHELL)
        return shape;
    bool here = false;
    for (TopoDS_Iterator face(shape); face.More() && !here; face.Next())
        here = face.Value().IsSame(old);
    if (!here)
        return shape;
    TopoDS_Shell shell;
    build.MakeShell(shell);
    for (TopoDS_Iterator face(shape); face.More(); face.Next())
        if (!face.Value().IsSame(old))
            build.Add(shell, face.Value());
    for (const auto &face : faces)
        build.Add(shell, face);
    shell.Closed(true);
    return shell;
}

} // namespace

Result<SetIn> set_into(const TopoDS_Shape &body, const TopoDS_Face &face, const gp_Pln &plane, const std::vector<Profile> &shapes,
                       const std::vector<ReliefTool> &tools, bool raise, double depth) {
    SetIn result;
    const auto around = around_of(body, face, plane, raise, depth);
    const auto places = around ? standing(shapes, around->face, around->walls, around->taken) : std::vector<Standing>(shapes.size());
    for (std::size_t i = 0; i < places.size(); ++i)
        if (!places[i].alone)
            result.rest.push_back(i);
    if (result.rest.size() == places.size())
        return result;

    const BRep_Builder build;
    auto main = bare(face);
    for (TopoDS_Iterator wire(face); wire.More(); wire.Next())
        build.Add(main, wire.Value());
    std::vector<TopoDS_Shape> faces;
    std::vector<std::pair<TopoDS_Shape, From>> added;
    std::map<std::pair<std::size_t, std::size_t>, TopoDS_Face> islands; // the ground of each hole
    std::vector<std::vector<TopoDS_Shape>> outlines(shapes.size());     // on the face, the outer one first
    std::uint32_t first = 0;
    for (std::size_t i = 0; i < shapes.size(); ++i) {
        const auto start = first;
        first += static_cast<std::uint32_t>(1 + shapes[i].holes.size());
        if (!places[i].alone)
            continue;
        if (const auto good = checked(tools[i].solid); !good)
            return good.failure();
        std::vector<Edges> sides(1 + shapes[i].holes.size());
        for (const auto &[side, from] : tools[i].faces)
            if (from.what == From::What::piece)
                TopExp::MapShapes(side, TopAbs_EDGE, sides[from.operand - start]);
        outlines[i].resize(sides.size());
        for (TopExp_Explorer one(tools[i].solid, TopAbs_FACE); one.More(); one.Next()) {
            if (!one.Current().IsSame(tools[i].lid)) {
                faces.push_back(raise ? one.Current() : one.Current().Reversed());
                continue;
            }
            for (TopoDS_Iterator wire(one.Current()); wire.More(); wire.Next()) {
                const TopoDS_Iterator edge(wire.Value());
                for (std::size_t k = 0; k < sides.size(); ++k)
                    if (sides[k].Contains(edge.Value()))
                        outlines[i][k] = raise ? wire.Value() : wire.Value().Reversed();
            }
        }
        if (std::ranges::any_of(outlines[i], [](const TopoDS_Shape &wire) { return wire.IsNull(); }))
            return Failure{Error::kernel_failure, "The outline could not be set into the face."};
        for (std::size_t k = 1; k < outlines[i].size(); ++k) {
            auto &island = islands[{i, k - 1}] = bare(face);
            build.Add(island, outlines[i][k]);
        }
        added.insert(added.end(), tools[i].faces.begin(), tools[i].faces.end());
    }
    for (std::size_t i = 0; i < shapes.size(); ++i)
        if (places[i].alone)
            build.Add(places[i].shape == shapes.size() ? main : islands.at({places[i].shape, places[i].hole}), outlines[i].front());
    faces.push_back(main);
    for (const auto &[place, island] : islands)
        faces.push_back(island);

    const auto whole = rebuilt(body, face, faces);
    // The kernel's own check compares each outline of a face with all the others; many are sure from standing() and the checks above.
    if (shapes.size() <= CHECKED_WHOLE)
        if (const auto good = checked(whole); !good)
            return good.failure();
    Trace trace(whole);
    const auto before = parts(body, TopAbs_FACE);
    for (int i = 1; i <= before.Extent(); ++i)
        if (!before(i).IsSame(face))
            trace.add(before(i), {From::What::face, 0, static_cast<std::uint32_t>(i)});
    const From ground{From::What::face, 0, static_cast<std::uint32_t>(before.FindIndex(face))};
    trace.add(main, ground);
    for (const auto &[place, island] : islands)
        trace.add(island, ground);
    for (const auto &[one, from] : added)
        trace.add(one, from);
    result.made = Made{Shape(std::make_shared<const Shape::Content>(Shape::Content{whole})), std::move(trace).faces()};
    return result;
}

} // namespace kernel
