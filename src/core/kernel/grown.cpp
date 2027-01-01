/**
 * @file
 * An outline at a distance from another, by the kernel's own offset of a flat face.
 */
#include "core/kernel/grown.h"

#include "core/kernel/inside.h"
#include "core/kernel/outline.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepOffsetAPI_MakeOffset.hxx>
#include <BRepTools_WireExplorer.hxx>
#include <NCollection_List.hxx>
#include <TopAbs_Orientation.hxx>
#include <TopExp.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>

#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace kernel {
namespace {

/** Lines that a curve is cut into that is neither a line nor an arc. */
constexpr int PIECES = 32;

Point2 at(const BRepAdaptor_Curve &curve, double parameter) {
    const auto point = curve.Value(parameter);
    return {point.X(), point.Y()};
}

/** An edge in the direction in which the wire runs, as pieces of an outline. */
std::vector<Curve> curves_of(const TopoDS_Edge &edge) {
    const BRepAdaptor_Curve curve(edge);
    double first = curve.FirstParameter(), last = curve.LastParameter();
    if (edge.Orientation() == TopAbs_REVERSED)
        std::swap(first, last);
    if (curve.GetType() == GeomAbs_Line)
        return {Line{at(curve, first), at(curve, last)}};
    if (curve.GetType() == GeomAbs_Circle) {
        if (curve.IsClosed()) {
            const auto circle = curve.Circle();
            return {Circle{{circle.Location().X(), circle.Location().Y()}, circle.Radius()}};
        }
        return {Arc{at(curve, first), at(curve, (first + last) / 2), at(curve, last)}};
    }
    std::vector<Curve> lines;
    for (int i = 0; i < PIECES; ++i)
        lines.emplace_back(Line{at(curve, first + (last - first) * i / PIECES), at(curve, first + (last - first) * (i + 1) / PIECES)});
    return lines;
}

} // namespace

Result<Grown> grown(const Outline &outline, double distance) {
    return guarded([&]() -> Result<Grown> {
        if (!usable(distance))
            return Failure{Error::bad_input, "The distance cannot be used."};
        std::vector<std::vector<TopoDS_Edge>> pieces;
        const Profile profile{.outer = outline, .holes = {}, .plane = {.origin = {0, 0, 0}, .x_axis = {1, 0, 0}, .normal = {0, 0, 1}}};
        const auto flat = plane_and_face(profile, pieces);
        if (!flat)
            return flat.failure();
        Grown result;
        if (std::abs(distance) < JOINED) {
            result.line = outline;
            for (std::size_t i = 0; i < outline.size(); ++i)
                result.from.push_back({i, false});
            return result;
        }
        BRepOffsetAPI_MakeOffset offset(flat->face, GeomAbs_Arc);
        offset.Perform(distance);
        if (!offset.IsDone() || offset.Shape().IsNull())
            return Failure{Error::empty_result, "Nothing is left of the outline at this distance."};
        const auto wires = parts(offset.Shape(), TopAbs_WIRE);
        if (wires.Extent() != 1)
            return Failure{wires.Extent() == 0 ? Error::empty_result : Error::kernel_failure, "The outline does not stay in one piece at this distance."};
        const auto source = [&](const TopoDS_Edge &edge) -> GrownFrom {
            const auto made = [&](const TopoDS_Shape &from) {
                for (const auto &one : offset.Generated(from))
                    if (one.IsSame(edge))
                        return true;
                return false;
            };
            const auto &edges = pieces.front();
            for (std::size_t i = 0; i < edges.size(); ++i)
                if (made(edges[i]))
                    return {i, false};
            for (std::size_t i = 0; i < edges.size(); ++i)
                if (made(TopExp::LastVertex(edges[i], true)) || (edges.size() > 1 && made(TopExp::LastVertex(edges[i], false))))
                    return {i, true};
            return {edges.size(), false}; // none of them; its number in the result names it
        };
        for (BRepTools_WireExplorer each(TopoDS::Wire(wires(1))); each.More(); each.Next()) {
            const auto &edge = each.Current();
            const auto from = source(edge);
            for (auto &curve : curves_of(edge)) {
                result.line.push_back(std::move(curve));
                result.from.push_back(from);
            }
        }
        if (result.line.empty())
            return Failure{Error::empty_result, "Nothing is left of the outline at this distance."};
        return result;
    });
}

} // namespace kernel
