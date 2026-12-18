/**
 * @file
 * Modelled threads: a ridge between two helices on two cylinders, lofted with straight flanks (R-FEAT-017 C3, C4).
 */
#include "core/kernel/inside.h"
#include "core/kernel/outline.h"
#include "core/kernel/thread.h"

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepLib.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeSolid.hxx>
#include <BRepBuilderAPI_Sewing.hxx>
#include <BRepFill.hxx>
#include <BRep_Tool.hxx>
#include <TopExp.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Vertex.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <GC_MakeSegment2d.hxx>
#include <Geom_CylindricalSurface.hxx>
#include <IntCurvesFace_Intersector.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <gp_Ax2.hxx>
#include <gp_Ax3.hxx>
#include <gp_Lin.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Trsf.hxx>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>
#include <vector>

namespace kernel {
namespace {

constexpr double TAU = 2 * std::numbers::pi, PHASE = 0.3;
const double TAN30 = std::tan(std::numbers::pi / 6);
const double COS30 = std::cos(std::numbers::pi / 6);

/** A helical piece on a cylinder, from one point of its unrolled surface to another, with its curve in space. */
TopoDS_Edge piece(const Handle(Geom_CylindricalSurface) & surface, const gp_Pnt2d &from, const gp_Pnt2d &to) {
    const Handle(Geom2d_TrimmedCurve) line = GC_MakeSegment2d(from, to).Value();
    TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(line, surface);
    BRepLib::BuildCurves3d(edge, 1e-6, GeomAbs_C1, 14, 200);
    return edge;
}

/** Where the ridge's middle is a pitch a turn along, at a half turn: a point of a cylinder's unrolled surface, `side` of the middle. */
gp_Pnt2d along(int half, double pitch, double start, double width, int side) {
    // Away from the seam of the cylinders, where an end of the ridge would lie in it.
    const double u = PHASE + half * std::numbers::pi;
    return {u, start + pitch * u / TAU + side * width / 2};
}

/** The pieces, a half turn each, of the lower (`side` -1) or upper (+1) edge of the ridge on a cylinder. */
std::vector<TopoDS_Edge> helix(double radius, double width, double pitch, double start, int halves, int side, const gp_Ax3 &frame) {
    const Handle(Geom_CylindricalSurface) surface = new Geom_CylindricalSurface(frame, radius);
    std::vector<TopoDS_Edge> pieces;
    for (int half = 0; half < halves; ++half)
        pieces.push_back(piece(surface, along(half, pitch, start, width, side), along(half + 1, pitch, start, width, side)));
    return pieces;
}

/** A flat end of the ridge through four corners. */
TopoDS_Face end_of(const TopoDS_Edge &a, const TopoDS_Edge &b, const TopoDS_Edge &c, const TopoDS_Edge &d, bool last) {
    const auto corner = [last](const TopoDS_Edge &edge) {
        TopoDS_Vertex first, final;
        TopExp::Vertices(edge, first, final);
        return BRep_Tool::Pnt(last ? final : first);
    };
    return BRepBuilderAPI_MakeFace(BRepBuilderAPI_MakePolygon(corner(a), corner(b), corner(c), corner(d), true).Wire(), true).Face();
}

/**
 * The ridge between two cylinders: its root on the inner one, its crest on the outer one, with straight flanks between.
 * The faces are ruled between helices, a half turn each, and sewn: a face that wraps round its cylinder many times is
 * one the kernel's booleans cannot classify.
 */
TopoDS_Shape ridge_of(double root, double root_width, double top, double top_width, double pitch, double start, int halves,
                      const gp_Ax3 &frame) {
    const auto rl = helix(root, root_width, pitch, start, halves, -1, frame), rh = helix(root, root_width, pitch, start, halves, 1, frame);
    const auto tl = helix(top, top_width, pitch, start, halves, -1, frame), th = helix(top, top_width, pitch, start, halves, 1, frame);
    BRepBuilderAPI_Sewing sewing(1e-5);
    for (int i = 0; i < halves; ++i)
        for (const auto &[one, other] : {std::pair{rl[i], rh[i]}, std::pair{tl[i], th[i]}, std::pair{rl[i], tl[i]}, std::pair{rh[i], th[i]}})
            sewing.Add(BRepFill::Face(one, other));
    sewing.Add(end_of(rl.front(), rh.front(), th.front(), tl.front(), false));
    sewing.Add(end_of(rl.back(), rh.back(), th.back(), tl.back(), true));
    sewing.Perform();
    BRepBuilderAPI_MakeSolid solid;
    for (TopExp_Explorer shell(sewing.SewedShape(), TopAbs_SHELL); shell.More(); shell.Next())
        solid.Add(TopoDS::Shell(shell.Current()));
    return solid.Solid();
}

/** A cylinder on the axis of the frame, from `from` to `to` along it. */
TopoDS_Shape cylinder(const gp_Ax3 &frame, double radius, double from, double to) {
    gp_Ax2 place(frame.Location().Translated(gp_Vec(frame.Direction()) * from), frame.Direction(), frame.XDirection());
    return BRepPrimAPI_MakeCylinder(place, radius, to - from).Shape();
}

} // namespace

Result<Shape> thread_cutter(const Thread &thread) {
    return guarded([&]() -> Result<Shape> {
        const double p = thread.pitch, length = thread.length;
        if (!(p >= FINEST_PITCH - 1e-9 && p <= COARSEST_PITCH + 1e-9))
            return Failure{Error::bad_input, "A modelled thread needs a pitch from 0.4 to 4 mm."};
        if (!(length > 0) || length / p > MOST_TURNS + 1e-9)
            return Failure{Error::bad_input, "A modelled thread can be at most 20 turns long."};
        if (!(thread.major > 2 * p) || !usable(thread.major) || !(thread.clear >= 0 && thread.clear < p / 2))
            return Failure{Error::bad_input, "The sizes of this thread cannot be used."};
        if (!is_direction(thread.axis))
            return Failure{Error::bad_input, "The axis of the thread cannot be used."};

        const gp_Ax3 frame(gp_Pnt(thread.origin.x, thread.origin.y, thread.origin.z),
                           gp_Dir(thread.axis.x, thread.axis.y, thread.axis.z));
        // ISO 68-1: the ridge is p/8 wide at the major diameter and 3p/4 at the minor one, 5H/8 below it. In a hole the
        // cutter is the ridge of the screw that fits it; each flank moves by half the clearance, away from the material.
        const double h = std::sqrt(3.0) / 2 * p, major = thread.major / 2, minor = major - 5 * h / 8;
        const double shift = (thread.inside ? 1 : -1) * thread.clear / 2 / COS30;
        const auto width = [&](double radius) { return p / 8 + 2 * (major - radius) * TAN30 + 2 * shift; };
        const auto radius_of = [&](double wide) { return major - (wide - p / 8 - 2 * shift) / (2 * TAN30); };
        // Its root lies a little inside the core, never so wide that one turn touches the next.
        const double overlap = 0.1 * p * COS30;
        const double root = std::max(minor - overlap, radius_of(0.95 * p));
        const double core = root + overlap;
        // On a shaft the crest goes a little beyond the shaft, so that it does not lie in its surface.
        const double top = thread.inside ? major : std::min(major + 0.1 * p, radius_of(0.02 * p));
        if (!(top > core))
            return Failure{Error::bad_input, "The clearance leaves nothing of this thread."};

        // The ridge runs from a pitch before the start to a pitch past the end, and is cut to length.
        const int halves = 2 * static_cast<int>(std::ceil(length / p + 3));
        const auto ridge = checked(oriented_solid(ridge_of(root, width(root), top, width(top), p, -2 * p, halves, frame)));
        if (!ridge)
            return ridge.failure();
        const auto tube = [&](double radius, double from, double to) { return checked(cylinder(frame, radius, from, to)); };

        // In a hole: the hole to its minor diameter, with the ridge that reaches into the wall, from a pitch before the
        // start. On a shaft: what lies around the ridge, from a pitch before the start of the shaft.
        const auto outer = tube(top + p, -p, length), inner = tube(core, thread.inside ? -p : -2 * p, length + (thread.inside ? 0 : p));
        if (!outer || !inner)
            return Failure{Error::kernel_failure, "The geometry kernel could not make the thread."};
        auto made = thread.inside ? combine(Boolean::intersect, *ridge, *outer) : combine(Boolean::cut, *outer, *inner);
        if (made)
            made = thread.inside ? combine(Boolean::join, *inner, *made) : combine(Boolean::cut, *made, *ridge);
        if (!made)
            return made;
        if (!thread.left)
            return made;
        gp_Trsf mirror;
        mirror.SetMirror(gp_Ax2(frame.Location(), frame.XDirection()));
        return checked(oriented_solid(BRepBuilderAPI_Transform(made->content().shape, mirror, true).Shape()));
    });
}

Result<std::vector<double>> crossings(const Shape &shape, const Vec3 &from, const Vec3 &direction) {
    return guarded([&]() -> Result<std::vector<double>> {
        if (!is_direction(direction))
            return Failure{Error::bad_input, "The direction cannot be used."};
        const gp_Lin line(gp_Pnt(from.x, from.y, from.z), gp_Dir(direction.x, direction.y, direction.z));
        std::vector<double> along;
        for (TopExp_Explorer face(shape.content().shape, TopAbs_FACE); face.More(); face.Next()) {
            IntCurvesFace_Intersector cross(TopoDS::Face(face.Current()), 1e-7);
            cross.Perform(line, -1e4, 1e4);
            for (int i = 1; cross.IsDone() && i <= cross.NbPnt(); ++i)
                along.push_back(cross.WParameter(i));
        }
        std::ranges::sort(along);
        // Where the line passes an edge, both faces of it count it.
        const auto same = std::ranges::unique(along, [](double a, double b) { return b - a < 1e-6; });
        along.erase(same.begin(), same.end());
        return along;
    });
}

} // namespace kernel
