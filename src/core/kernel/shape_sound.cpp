#include "core/kernel/shape_sound.h"

#include "core/kernel/inside.h"
#include "core/kernel/shape_words.h"

#include <BRep_Tool.hxx>
#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Curve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_Curve.hxx>
#include <Geom_Plane.hxx>
#include <Geom_RectangularTrimmedSurface.hxx>
#include <Geom_Surface.hxx>
#include <Precision.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Iterator.hxx>
#include <TopoDS_Vertex.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>

#include <algorithm>
#include <cmath>

namespace kernel {
namespace {

/** How far apart, in mm, two descriptions of one place may be beyond what the shape itself allows. */
constexpr double APART = 1e-3;
/** Places on a curve that are compared: the more knots, the more. */
constexpr int MOST_PLACES = 100;

/** The part of a curve that an edge takes lies on it, and goes round it at most once. */
template <typename Curve> void need_within(const Curve &line, double first, double last) {
    const double slack = 1e-6 * (1 + last - first);
    if (line->IsPeriodic()) {
        need(last - first <= line->Period() + slack && std::abs(first) <= 100 * line->Period());
        return;
    }
    need(first >= line->FirstParameter() - slack && last <= line->LastParameter() + slack);
    need(std::abs(first) <= 10 * LARGEST && std::abs(last) <= 10 * LARGEST);
}

/** How many places of a curve say where it runs. */
template <typename Spline, typename Curve> int places(const Curve &line) {
    const auto spline = opencascade::handle<Spline>::DownCast(line);
    return spline.IsNull() ? 4 : std::min(MOST_PLACES, 4 + 2 * spline->NbPoles());
}

/** An edge on a face, against its curve in space and its corners. */
class Side {
  public:
    Side(const TopoDS_Edge &edge, const TopoDS_Face &face, const Handle(Geom_Surface) & surface, bool plane)
        : edge_(edge), surface_(surface), allowed_(APART + 2 * std::max(BRep_Tool::Tolerance(edge), BRep_Tool::Tolerance(face))) {
        double first = 0, last = 0;
        const auto flat = BRep_Tool::CurveOnSurface(edge, face, first, last);
        if (flat.IsNull()) {
            need(plane && !BRep_Tool::Degenerated(edge)); // the kernel finds it for a plane, and for nothing else
            return;
        }
        need_within(flat, first, last);
        compare(flat, first, last);
        double seam_first = 0, seam_last = 0;
        const auto seam = BRep_Tool::CurveOnSurface(TopoDS::Edge(edge.Reversed()), face, seam_first, seam_last);
        if (!seam.IsNull() && seam != flat) {
            need_within(seam, seam_first, seam_last);
            compare(seam, seam_first, seam_last);
        }
    }

  private:
    void compare(const Handle(Geom2d_Curve) & flat, double first, double last) const {
        double from = 0, to = 0;
        const auto line = BRep_Tool::Curve(edge_, from, to);
        const bool shrunk = BRep_Tool::Degenerated(edge_);
        const int count = shrunk ? 4 : std::max(places<Geom2d_BSplineCurve>(flat), places<Geom_BSplineCurve>(line));
        const auto corner = shrunk ? BRep_Tool::Pnt(TopoDS::Vertex(TopoDS_Iterator(edge_).Value())) : gp_Pnt();
        for (int i = 0; i <= count; ++i) {
            const double part = static_cast<double>(i) / count;
            const auto at = flat->Value(first + part * (last - first));
            const auto here = surface_->Value(at.X(), at.Y());
            const auto there = shrunk ? corner : line->Value(from + part * (to - from));
            need(here.Distance(there) <= allowed_);
        }
    }

    const TopoDS_Edge &edge_;
    const Handle(Geom_Surface) & surface_;
    double allowed_;
};

/** An edge by itself: its curve and its corners. */
void need_sound_edge(const TopoDS_Edge &edge) {
    double first = 0, last = 0;
    const auto line = BRep_Tool::Curve(edge, first, last);
    if (!line.IsNull())
        need_within(line, first, last);
    int starts = 0, ends = 0;
    for (TopoDS_Iterator corners(edge); corners.More(); corners.Next()) {
        const auto &corner = TopoDS::Vertex(corners.Value());
        const bool start = corner.Orientation() == TopAbs_FORWARD, end = corner.Orientation() == TopAbs_REVERSED;
        starts += start;
        ends += end;
        if (line.IsNull() || (!start && !end))
            continue;
        const double allowed = APART + 2 * std::max(BRep_Tool::Tolerance(corner), BRep_Tool::Tolerance(edge));
        need(BRep_Tool::Pnt(corner).Distance(line->Value((edge.Orientation() == TopAbs_REVERSED) != start ? first : last)) <= allowed);
    }
    need(starts == 1 && ends == 1);
}

bool is_plane(const Handle(Geom_Surface) & surface) {
    const auto trimmed = opencascade::handle<Geom_RectangularTrimmedSurface>::DownCast(surface);
    return !opencascade::handle<Geom_Plane>::DownCast(trimmed.IsNull() ? surface : trimmed->BasisSurface()).IsNull();
}

} // namespace

void need_sound(const TopoDS_Shape &shape) {
    const auto edges = parts(shape, TopAbs_EDGE), faces = parts(shape, TopAbs_FACE);
    for (int i = 1; i <= edges.Extent(); ++i)
        need_sound_edge(TopoDS::Edge(edges(i).Oriented(TopAbs_FORWARD)));
    for (int i = 1; i <= faces.Extent(); ++i) {
        const auto &face = TopoDS::Face(faces(i));
        const auto surface = BRep_Tool::Surface(face);
        const bool plane = is_plane(surface);
        for (TopExp_Explorer sides(face, TopAbs_EDGE); sides.More(); sides.Next())
            Side(TopoDS::Edge(sides.Current()), face, surface, plane);
    }
}

} // namespace kernel
