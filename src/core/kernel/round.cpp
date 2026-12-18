/**
 * @file
 * Rounding and bevelling edges, and copies at another place.
 */
#include "core/kernel/history.h"
#include "core/kernel/inside.h"
#include "core/kernel/rounds.h"
#include "core/kernel/trace.h"

#include <BRepFilletAPI_MakeChamfer.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <TopExp.hxx>
#include <TopLoc_Location.hxx>
#include <NCollection_IndexedDataMap.hxx>
#include <NCollection_List.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <numbers>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

using kernel::EdgeSize;
using kernel::Error;
using kernel::Failure;

/** How many edges are tried one by one to find the one that fails. */
constexpr std::size_t TRIED_ALONE = 64;

/** A length as people read it: `1.5 mm`. */
std::string mm(double length) {
    char text[32];
    std::snprintf(text, sizeof text, "%.4g mm", length);
    return text;
}

/** Puts one edge into a fillet. */
void add(BRepFilletAPI_MakeFillet &work, const EdgeSize &size, const TopoDS_Edge &edge, const TopoDS_Face &) {
    if (work.Contour(edge) == 0) // not taken in already by one that it continues
        work.Add(size.size, edge);
}

/** Puts one edge into a chamfer, with the face that carries the first distance. */
void add(BRepFilletAPI_MakeChamfer &work, const EdgeSize &size, const TopoDS_Edge &edge, const TopoDS_Face &face) {
    if (work.Contour(edge) != 0)
        return;
    if (size.angle > 0)
        work.AddDA(size.size, size.angle * std::numbers::pi / 180, edge, face);
    else if (size.size2 > 0)
        work.Add(size.size, size.size2, edge, face);
    else
        work.Add(size.size, edge);
}

/** Why the sizes cannot be used; empty when they can. */
std::string wrong_size(const EdgeSize &size, bool chamfer) {
    if (!kernel::usable(size.size) || size.size <= 0.001)
        return "The size must be more than 0.001 mm.";
    if (!chamfer)
        return {};
    if (!kernel::usable(size.size2) || size.size2 < 0 || (size.size2 > 0 && size.size2 <= 0.001))
        return "The second distance must be more than 0.001 mm.";
    if (!(size.angle >= 0 && size.angle < 90))
        return "The angle must be more than 0° and less than 90°.";
    return {};
}

/** Runs one operation on the edges, and reads off what it did. */
template <typename Work> kernel::Result<kernel::Made> build(const TopoDS_Shape &solid, const std::vector<EdgeSize> &edges) {
    const auto all = kernel::parts(solid, TopAbs_EDGE);
    const auto faces = kernel::parts(solid, TopAbs_FACE);
    NCollection_IndexedDataMap<TopoDS_Shape, NCollection_List<TopoDS_Shape>, TopTools_ShapeMapHasher> sides;
    TopExp::MapShapesAndAncestors(solid, TopAbs_EDGE, TopAbs_FACE, sides);
    Work work(solid);
    for (const auto &size : edges) {
        if (size.edge < 1 || size.edge > static_cast<std::uint32_t>(all.Extent()))
            return Failure{Error::bad_input, "The shape has no edge " + std::to_string(size.edge) + "."};
        const TopoDS_Edge &edge = TopoDS::Edge(all(static_cast<int>(size.edge)));
        const auto &around = sides.FindFromKey(edge);
        if (around.IsEmpty())
            return Failure{Error::bad_input, "Edge " + std::to_string(size.edge) + " has no face."};
        TopoDS_Face face = TopoDS::Face(around.First());
        if (size.face > 0 && size.face <= static_cast<std::uint32_t>(faces.Extent()))
            for (const auto &side : around)
                if (side.IsSame(faces(static_cast<int>(size.face))))
                    face = TopoDS::Face(side);
        add(work, size, edge, face);
    }
    work.Build();
    if (!work.IsDone())
        return Failure{Error::kernel_failure, "The size does not fit on these edges."};
    const auto solids = kernel::parts(work.Shape(), TopAbs_SOLID);
    const auto made = kernel::checked(solids.Extent() == 1 ? solids(1) : work.Shape());
    if (!made)
        return made.failure();
    kernel::Trace trace(made->content().shape);
    trace.follow(work, solid, 0);
    trace.generated(work, solid, 0);
    return kernel::Made{*made, std::move(trace).faces()};
}

/** The edge that fails on its own, and whether it is too large for its room (R-FEAT-012 C3); `failure` when none fails alone. */
template <typename Work>
Failure explained(const kernel::Shape &shape, const std::vector<EdgeSize> &edges, Failure failure) {
    for (std::size_t i = 0; i < edges.size() && i < TRIED_ALONE; ++i) {
        if (build<Work>(shape.content().shape, {edges[i]}))
            continue;
        const auto room = kernel::room_beside(shape, edges[i].edge);
        const double size = std::max(edges[i].size, edges[i].size2);
        if (room && size >= *room - 1e-6)
            return Failure{Error::too_large, "Too large for this edge: " + mm(size) + " where there is room for " + mm(*room) + ".",
                           *room, edges[i].edge};
        return Failure{Error::cannot_round, "This edge cannot be rounded with " + mm(size) + ".", room ? std::optional(*room) : std::nullopt,
                       edges[i].edge};
    }
    return failure;
}

/** Runs one of the two, and reads off what it did. */
template <typename Work> kernel::Result<kernel::Made> on_edges(const kernel::Shape &shape, const std::vector<EdgeSize> &edges) {
    constexpr bool chamfer = std::is_same_v<Work, BRepFilletAPI_MakeChamfer>;
    if (edges.empty())
        return Failure{Error::bad_input, "No edge is chosen."};
    for (const auto &size : edges)
        if (const auto wrong = wrong_size(size, chamfer); !wrong.empty())
            return Failure{Error::bad_input, wrong};
    return kernel::guarded([&]() -> kernel::Result<kernel::Made> {
        auto made = build<Work>(shape.content().shape, edges);
        if (!made && made.failure().error == Error::kernel_failure)
            return explained<Work>(shape, edges, made.failure());
        return made;
    });
}

/** The same size on every edge. */
std::vector<EdgeSize> all_at(const std::vector<std::uint32_t> &edges, double size) {
    std::vector<EdgeSize> sized;
    for (const auto edge : edges)
        sized.push_back({.edge = edge, .size = size, .size2 = 0, .angle = 0, .face = 0});
    return sized;
}

} // namespace

kernel::Result<kernel::Made> kernel::round_sized(const Shape &shape, const std::vector<EdgeSize> &edges) {
    return on_edges<BRepFilletAPI_MakeFillet>(shape, edges);
}

kernel::Result<kernel::Made> kernel::bevel_sized(const Shape &shape, const std::vector<EdgeSize> &edges) {
    return on_edges<BRepFilletAPI_MakeChamfer>(shape, edges);
}

kernel::Result<kernel::Made> kernel::round_edges(const Shape &shape, const std::vector<std::uint32_t> &edges, double radius) {
    return round_sized(shape, all_at(edges, radius));
}

kernel::Result<kernel::Made> kernel::bevel_edges(const Shape &shape, const std::vector<std::uint32_t> &edges, double distance) {
    return bevel_sized(shape, all_at(edges, distance));
}

kernel::Result<kernel::Shape> kernel::moved(const Shape &shape, const Vec3 &by) {
    return guarded([&]() -> Result<Shape> {
        if (!usable(by.x) || !usable(by.y) || !usable(by.z))
            return Failure{Error::bad_input, "The copy would be too far away."};
        gp_Trsf way;
        way.SetTranslation(gp_Vec(by.x, by.y, by.z));
        return checked(shape.content().shape.Moved(TopLoc_Location(way)));
    });
}
