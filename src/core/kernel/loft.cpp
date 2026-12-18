/**
 * @file
 * A solid through profiles in order (R-FEAT-007).
 */
#include "core/kernel/history.h"
#include "core/kernel/inside.h"
#include "core/kernel/outline.h"
#include "core/kernel/path.h"
#include "core/kernel/trace.h"

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp.hxx>
#include <BRepLib.hxx>
#include <BRepOffsetAPI_ThruSections.hxx>
#include <GProp_GProps.hxx>
#include <BRepAlgoAPI_Section.hxx>
#include <Geom_Curve.hxx>
#include <Geom_Surface.hxx>
#include <TopoDS_Face.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRep_Tool.hxx>
#include <NCollection_HSequence.hxx>
#include <ShapeAnalysis_FreeBounds.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Pln.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Solid.hxx>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace kernel {
namespace {

/** A guide this close to a profile touches it, in mm. */
constexpr double TOUCHES = 0.01;

/** Sections taken from the plain loft between two neighbouring profiles, where a guide curve can widen it. */
constexpr int STATIONS = 8;

/**
 * The section of the plain loft of two neighbouring profiles a share `t` of the way from one to the other, sized about
 * `middle` so that it touches the guides. A loft of two profiles is straight from one to the other, so the section is
 * the curve of each side at that share of its length.
 */
std::optional<TopoDS_Wire> guided_section(BRepOffsetAPI_ThruSections &pair, double t, const gp_Pnt &middle,
                                          const gp_Dir &normal, const std::vector<TopoDS_Wire> &rails) {
    const gp_Pln plane(middle, normal);
    occ::handle<NCollection_HSequence<TopoDS_Shape>> edges = new NCollection_HSequence<TopoDS_Shape>();
    for (TopExp_Explorer side(pair.Shape(), TopAbs_FACE); side.More(); side.Next()) {
        if (side.Current().IsSame(pair.FirstShape()) || side.Current().IsSame(pair.LastShape()))
            continue;
        const occ::handle<Geom_Surface> surface = BRep_Tool::Surface(TopoDS::Face(side.Current()));
        double u0 = 0, u1 = 0, v0 = 0, v1 = 0;
        surface->Bounds(u0, u1, v0, v1);
        edges->Append(BRepBuilderAPI_MakeEdge(surface->VIso(v0 + t * (v1 - v0)), u0, u1).Edge());
    }
    const occ::handle<NCollection_HSequence<TopoDS_Shape>> wires =
        ShapeAnalysis_FreeBounds::ConnectEdgesToWires(edges, 1e-4, false);
    if (wires.IsNull() || wires->Length() != 1)
        return std::nullopt;
    const TopoDS_Wire section = TopoDS::Wire(wires->Value(1));
    // Several guides: the section grows by the mean of what each asks (a limit of the prototype).
    double scale = 0;
    int counted = 0;
    for (const TopoDS_Wire &rail : rails) {
        BRepAlgoAPI_Section crossing(rail, plane);
        crossing.Build();
        std::optional<gp_Pnt> guide;
        for (TopExp_Explorer corner(crossing.Shape(), TopAbs_VERTEX); corner.More(); corner.Next()) {
            const gp_Pnt point = BRep_Tool::Pnt(TopoDS::Vertex(corner.Current()));
            if (!guide || point.Distance(middle) < guide->Distance(middle))
                guide = point;
        }
        if (!guide || guide->Distance(middle) < JOINED)
            continue;
        const gp_Vec towards(middle, *guide);
        const TopoDS_Edge ray = BRepBuilderAPI_MakeEdge(middle, middle.Translated(towards.Normalized() * 1e5));
        const BRepExtrema_DistShapeShape meet(ray, section);
        if (!meet.IsDone() || meet.NbSolution() < 1)
            continue;
        const double reach = middle.Distance(meet.PointOnShape1(1));
        if (reach < JOINED)
            continue;
        scale += guide->Distance(middle) / reach;
        ++counted;
    }
    if (counted == 0)
        return section;
    gp_Trsf grow;
    grow.SetScale(middle, scale / counted);
    return TopoDS::Wire(BRepBuilderAPI_Transform(section, grow, true).Shape());
}

TopoDS_Shape oriented(const TopoDS_Shape &shape) {
    if (shape.ShapeType() != TopAbs_SOLID)
        return shape;
    TopoDS_Solid solid = TopoDS::Solid(shape);
    BRepLib::OrientClosedSolid(solid);
    return solid;
}

} // namespace

Result<Made> loft_traced(const std::vector<Profile> &profiles, const std::vector<Path> &guides) {
    return guarded([&]() -> Result<Made> {
        if (profiles.size() < 2)
            return Failure{Error::bad_input, "A loft needs two profiles or more."};
        std::vector<gp_Pln> planes;
        std::vector<Drawn> drawn;
        std::vector<gp_Pnt> middles;
        for (const Profile &profile : profiles) {
            const auto plane = plane_of(profile.plane);
            if (!plane)
                return Failure{Error::bad_input, "The plane of a profile needs an x axis and a normal that differ."};
            if (!profile.holes.empty())
                return Failure{Error::bad_input, "A loft takes profiles without holes."};
            const auto outline = wire_of(profile.outer, *plane);
            if (!outline)
                return outline.failure();
            planes.push_back(*plane);
            drawn.push_back(*outline);
            GProp_GProps line;
            BRepGProp::LinearProperties(outline->wire, line);
            middles.push_back(line.CentreOfMass());
        }
        for (std::size_t i = 0; i + 1 < planes.size(); ++i) {
            const gp_Pln &one = planes[i], &next = planes[i + 1];
            if (one.Axis().Direction().IsParallel(next.Axis().Direction(), 1e-9) && one.Distance(next.Location()) < JOINED)
                return Failure{Error::same_plane, "Profiles " + std::to_string(i + 1) + " and " + std::to_string(i + 2) +
                                                      " lie in one plane."};
        }

        std::vector<TopoDS_Wire> rails;
        for (const Path &guide : guides) {
            const auto chain = chain_of(guide, middles.front());
            if (!chain)
                return chain.failure();
            for (std::size_t i = 0; i < drawn.size(); ++i) {
                const BRepExtrema_DistShapeShape gap(chain->wire, drawn[i].wire);
                if (!gap.IsDone() || gap.Value() > TOUCHES)
                    return Failure{Error::guide_misses_profile,
                                   "A guide curve does not touch profile " + std::to_string(i + 1) + ".", gap.Value()};
            }
            rails.push_back(chain->wire);
        }

        if (rails.empty()) {
            BRepOffsetAPI_ThruSections loft(true, false, 1e-6);
            loft.CheckCompatibility(true);
            for (const Drawn &outline : drawn)
                loft.AddWire(outline.wire);
            loft.Build();
            if (!loft.IsDone())
                return Failure{Error::kernel_failure, "The geometry kernel could not loft the profiles."};
            const auto good = checked(oriented(loft.Shape()));
            if (!good)
                return Failure{Error::self_crossing, "The loft runs into itself."};
            Trace trace(good->content().shape);
            for (std::size_t i = 0; i < drawn.front().edges.size(); ++i)
                for (const auto &side : loft.Generated(drawn.front().edges[i]))
                    trace.add(side, {From::What::piece, 0, static_cast<std::uint32_t>(i)});
            trace.add(loft.FirstShape(), {From::What::start, 0, 0});
            trace.add(loft.LastShape(), {From::What::end, 0, 0});
            return Made{*good, std::move(trace).faces()};
        }

        // With guides: the plain loft of each two neighbouring profiles is cut at stations between them, each
        // section grown about the line through the middles of the profiles until it touches the guides, and a loft
        // made through all of them.
        BRepOffsetAPI_ThruSections loft(true, false, 1e-6);
        loft.CheckCompatibility(true);
        for (std::size_t i = 0; i < drawn.size(); ++i) {
            loft.AddWire(drawn[i].wire);
            if (i + 1 == drawn.size())
                break;
            BRepOffsetAPI_ThruSections pair(true, false, 1e-6);
            pair.CheckCompatibility(true);
            pair.AddWire(drawn[i].wire);
            pair.AddWire(drawn[i + 1].wire);
            pair.Build();
            if (!pair.IsDone())
                return Failure{Error::kernel_failure, "The geometry kernel could not loft the profiles."};
            const gp_Vec one(planes[i].Axis().Direction()), next(planes[i + 1].Axis().Direction());
            for (int k = 1; k < STATIONS; ++k) {
                const double t = static_cast<double>(k) / STATIONS;
                const gp_Pnt middle(middles[i].XYZ() * (1 - t) + middles[i + 1].XYZ() * t);
                const gp_Vec normal = one * (1 - t) + next * t;
                if (normal.Magnitude() < 1e-9)
                    continue;
                const auto section = guided_section(pair, t, middle, gp_Dir(normal), rails);
                if (section)
                    loft.AddWire(*section);
            }
        }
        loft.Build();
        if (!loft.IsDone())
            return Failure{Error::kernel_failure, "The geometry kernel could not loft the profiles along the guide."};
        const auto good = checked(oriented(loft.Shape()));
        if (!good)
            return Failure{Error::self_crossing, "The loft runs into itself."};
        Trace trace(good->content().shape);
        for (std::size_t i = 0; i < drawn.front().edges.size(); ++i)
            for (const auto &side : loft.Generated(drawn.front().edges[i]))
                trace.add(side, {From::What::piece, 0, static_cast<std::uint32_t>(i)});
        trace.add(loft.FirstShape(), {From::What::start, 0, 0});
        trace.add(loft.LastShape(), {From::What::end, 0, 0});
        return Made{*good, std::move(trace).faces()};
    });
}

} // namespace kernel
