#include "core/kernel/hidden_lines.h"

#include "core/kernel/inside.h"
#include "core/kernel/shadows.h"

#include <BRepAdaptor_Surface.hxx>
#include <BRepBuilderAPI_Copy.hxx>
#include <BRepLib.hxx>
#include <BRepTools.hxx>
#include <BRep_Tool.hxx>
#include <HLRAlgo_Projector.hxx>
#include <HLRBRep_Algo.hxx>
#include <HLRBRep_HLRToShape.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <gp_Ax2.hxx>
#include <gp_Cylinder.hxx>

#include <cmath>
#include <mutex>
#include <numbers>
#include <utility>
#include <vector>

namespace {

using kernel::Point2;
using kernel::RoundAxis;
using kernel::SeenEdge;

/** Directions closer than this to being the same, or at right angles, count as such. */
constexpr double ALIGNED = 1e-6;

gp_Dir dir(const kernel::Vec3 &v) { return {v.x, v.y, v.z}; }

/** The view's frame: its normal looks at the eye. */
struct Frame {
    gp_XYZ right, up;
    explicit Frame(const kernel::Look &look) {
        const gp_XYZ toward = dir(look.direction).Reversed().XYZ();
        right = dir(look.right).XYZ();
        up = toward.Crossed(right).Normalized();
    }
    Point2 point(const gp_XYZ &p) const { return {p.Dot(right), p.Dot(up)}; }
};

/** The edges of one of the kinds of lines that the kernel sorts what it sees into. */
void add(const TopoDS_Shape &lines, bool hidden, bool smooth, std::vector<SeenEdge> &to) {
    if (lines.IsNull())
        return;
    BRepLib::BuildCurves3d(lines);
    for (TopExp_Explorer it(lines, TopAbs_EDGE); it.More(); it.Next()) {
        const TopoDS_Edge &edge = TopoDS::Edge(it.Current());
        if (BRep_Tool::Degenerated(edge))
            continue;
        auto shape = kernel::shadow_of(edge, kernel::Plane{});
        if (shape.form != kernel::Shadow::Form::point)
            to.push_back({.shape = std::move(shape), .hidden = hidden, .smooth = smooth});
    }
}

bool same(Point2 a, Point2 b) { return std::hypot(a.x - b.x, a.y - b.y) <= ALIGNED; }

/** The axes of the round faces of a shape that go at least half way round, each once. */
void add_axes(const TopoDS_Shape &shape, const kernel::Look &look, const Frame &frame, std::vector<RoundAxis> &to) {
    const gp_Dir along = dir(look.direction);
    for (TopExp_Explorer it(shape, TopAbs_FACE); it.More(); it.Next()) {
        const TopoDS_Face &face = TopoDS::Face(it.Current());
        const BRepAdaptor_Surface surface(face, false);
        if (surface.GetType() != GeomAbs_Cylinder)
            continue;
        double u_low = 0, u_high = 0, v_low = 0, v_high = 0;
        BRepTools::UVBounds(face, u_low, u_high, v_low, v_high);
        if (u_high - u_low < std::numbers::pi - ALIGNED)
            continue; // a round of an edge
        const auto cylinder = surface.Cylinder();
        const gp_XYZ origin = cylinder.Location().XYZ(), axis = cylinder.Axis().Direction().XYZ();
        const double cosine = std::abs(axis.Dot(along.XYZ()));
        RoundAxis one;
        one.radius = cylinder.Radius();
        if (cosine >= 1 - ALIGNED) {
            one.end_on = true;
            one.centre = frame.point(origin);
        } else if (cosine <= ALIGNED) {
            one.from = frame.point(origin + axis * v_low);
            one.to = frame.point(origin + axis * v_high);
            one.centre = {(one.from.x + one.to.x) / 2, (one.from.y + one.to.y) / 2};
        } else {
            continue; // seen at a slant: no mark and no line
        }
        bool known = false;
        for (auto &other : to) {
            if (other.end_on != one.end_on || std::abs(other.radius - one.radius) > ALIGNED)
                continue;
            if (one.end_on && same(other.centre, one.centre))
                known = true;
            if (!one.end_on && same(other.from, one.from) && same(other.to, one.to))
                known = true;
        }
        if (!known)
            to.push_back(one);
    }
}

/**
 * A copy of a shape in which the edges where faces go on smoothly are marked so, also those where a round face closes on itself: the
 * kernel tells edges apart by the marks, and some of its ways to make a cone or a revolved face leave them out. A copy, as other
 * threads may read the shape.
 */
TopoDS_Shape with_smooth_edges_marked(const TopoDS_Shape &shape) {
    const TopoDS_Shape copy = BRepBuilderAPI_Copy(shape, false).Shape();
    BRepLib::EncodeRegularity(copy, ALIGNED);
    return copy;
}

/**
 * Finds the outlines of the faces, one view at a time: Open CASCADE keeps the limits of the face it samples in variables that all
 * threads share (`Contap_HContTool`), so that two views made together can get lines that differ from those made alone (#419).
 */
void find_outlines(HLRBRep_Algo &algo) {
    static std::mutex mutex;
    const std::lock_guard lock(mutex);
    algo.Update();
}

} // namespace

kernel::Result<kernel::SeenShapes> kernel::hidden_lines(const std::vector<Shape> &shapes, const Look &look, bool smooth) {
    return guarded([&]() -> Result<SeenShapes> {
        const gp_Dir along = dir(look.direction), right = dir(look.right);
        if (std::abs(along.Dot(right)) > ALIGNED)
            return Failure{Error::bad_input, "The right of a view has to be at right angles to where it looks."};
        SeenShapes seen;
        if (shapes.empty())
            return seen;
        const Frame frame(look);
        Handle(HLRBRep_Algo) algo = new HLRBRep_Algo();
        for (const auto &shape : shapes) {
            algo->Add(with_smooth_edges_marked(shape.content().shape));
            add_axes(shape.content().shape, look, frame, seen.axes);
        }
        algo->Projector(HLRAlgo_Projector(gp_Ax2(gp::Origin(), along.Reversed(), right)));
        find_outlines(*algo);
        algo->Hide();
        HLRBRep_HLRToShape lines(algo);
        add(lines.VCompound(), false, false, seen.edges);
        add(lines.OutLineVCompound(), false, false, seen.edges);
        add(lines.HCompound(), true, false, seen.edges);
        add(lines.OutLineHCompound(), true, false, seen.edges);
        if (smooth) {
            add(lines.Rg1LineVCompound(), false, true, seen.edges);
            add(lines.Rg1LineHCompound(), true, true, seen.edges);
        }
        return seen;
    });
}
