/**
 * @file
 * Rounding and bevelling edges, and copies at another place.
 */
#include "core/kernel/history.h"
#include "core/kernel/inside.h"
#include "core/kernel/trace.h"

#include <BRepFilletAPI_MakeChamfer.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace {

/** Runs one of the two, and reads off what it did. */
template <typename Work>
kernel::Result<kernel::Made> on_edges(const kernel::Shape &shape, const std::vector<std::uint32_t> &edges, double size) {
    using kernel::Error;
    using kernel::Failure;
    if (!kernel::usable(size) || size <= 0.001)
        return Failure{Error::bad_input, "The size must be more than 0.001 mm."};
    if (edges.empty())
        return Failure{Error::bad_input, "No edge is chosen."};
    return kernel::guarded([&]() -> kernel::Result<kernel::Made> {
        const auto &solid = shape.content().shape;
        const auto all = kernel::parts(solid, TopAbs_EDGE);
        Work work(solid);
        for (const auto number : edges) {
            if (number < 1 || number > static_cast<std::uint32_t>(all.Extent()))
                return Failure{Error::bad_input, "The shape has no edge " + std::to_string(number) + "."};
            const TopoDS_Edge &edge = TopoDS::Edge(all(static_cast<int>(number)));
            if (work.Contour(edge) == 0) // not taken in already by one that it continues
                work.Add(size, edge);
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
    });
}

} // namespace

kernel::Result<kernel::Made> kernel::round_edges(const Shape &shape, const std::vector<std::uint32_t> &edges, double radius) {
    return on_edges<BRepFilletAPI_MakeFillet>(shape, edges, radius);
}

kernel::Result<kernel::Made> kernel::bevel_edges(const Shape &shape, const std::vector<std::uint32_t> &edges, double distance) {
    return on_edges<BRepFilletAPI_MakeChamfer>(shape, edges, distance);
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
