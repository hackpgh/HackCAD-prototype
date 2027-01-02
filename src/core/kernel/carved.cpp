#include "core/kernel/carved.h"

#include "core/kernel/inside.h"
#include "core/kernel/outline.h"
#include "core/kernel/spline_grid.h"
#include "core/kernel/wrapped_round.h"

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeSolid.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_Sewing.hxx>
#include <BRepLib.hxx>
#include <BRep_Builder.hxx>
#include <BRep_Tool.hxx>
#include <GeomConvert.hxx>
#include <GeomFill.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_Array2.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Solid.hxx>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace kernel {
namespace {

using Surface = Handle(Geom_BSplineSurface);
using Curve = Handle(Geom_BSplineCurve);

/** About as many poles along a patch: one face with all of them takes many times longer to cut and to draw. */
constexpr int PATCH = 50;
/** The step round an axis, in radians, below which a curve between poles is less than 0.002 percent of the radius off the round one. */
constexpr double TURN = 0.01;
/** The least radius that stays of a round face, in mm. */
constexpr double LEAST_RADIUS = 0.05;
/** What is left open when a carving goes nearly all the way round, in radians. */
constexpr double GAP = 0.001;
constexpr double TOUCHING = 1e-5;

/** The even knots of a side. */
std::pair<NCollection_Array1<double>, NCollection_Array1<int>> knots(std::size_t poles) {
    const int degree = spline_degree(poles), spans = static_cast<int>(poles) - degree;
    NCollection_Array1<double> at(1, spans + 1);
    NCollection_Array1<int> times(1, spans + 1);
    for (int i = 1; i <= spans + 1; ++i) {
        at(i) = i - 1;
        times(i) = i == 1 || i == spans + 1 ? degree + 1 : 1;
    }
    return {at, times};
}

/** The surface with x, y and the height as its three coordinates, all heights the same when `level` is given. */
Surface flat_surface(const Carving &carving, std::optional<double> level) {
    const auto across = spline_places(carving.columns), up = spline_places(carving.rows);
    NCollection_Array2<gp_Pnt> poles(1, static_cast<int>(carving.columns), 1, static_cast<int>(carving.rows));
    for (std::size_t row = 0; row < carving.rows; ++row)
        for (std::size_t column = 0; column < carving.columns; ++column)
            poles(static_cast<int>(column) + 1, static_cast<int>(row) + 1) =
                gp_Pnt((across[column] - 0.5) * carving.width, (up[row] - 0.5) * carving.height,
                       level.value_or(carving.heights[row * carving.columns + column]));
    const auto [u, u_times] = knots(carving.columns);
    const auto [v, v_times] = knots(carving.rows);
    Surface surface = new Geom_BSplineSurface(poles, u, v, u_times, v_times, spline_degree(carving.columns), spline_degree(carving.rows));
    surface->IncreaseDegree(3, 3);
    return surface;
}

/** Knots between those of a side, so that each span has `parts` of them. */
NCollection_Array1<double> between(int knots, int parts) {
    NCollection_Array1<double> more(1, (knots - 1) * (parts - 1));
    int i = 0;
    for (int span = 0; span < knots - 1; ++span)
        for (int part = 1; part < parts; ++part)
            more(++i) = span + static_cast<double>(part) / parts;
    return more;
}

/** Adds poles without changing the surface. */
void refine(const Surface &surface, int across, int up) {
    if (across > 1) {
        const auto more = between(surface->NbUKnots(), across);
        NCollection_Array1<int> times(1, more.Length());
        times.Init(1);
        surface->InsertUKnots(more, times);
    }
    if (up > 1) {
        const auto more = between(surface->NbVKnots(), up);
        NCollection_Array1<int> times(1, more.Length());
        times.Init(1);
        surface->InsertVKnots(more, times);
    }
}

/** How far apart neighbours are round the axis at most, in radians: along x and along y. */
std::pair<double, double> turns(const Surface &surface, const Round &round) {
    std::pair<double, double> most{0, 0};
    const auto at = [&](int i, int k) { return round.at({surface->Pole(i, k).X(), surface->Pole(i, k).Y()}).X(); };
    for (int i = 1; i <= surface->NbUPoles(); ++i)
        for (int k = 1; k <= surface->NbVPoles(); ++k) {
            if (i > 1)
                most.first = std::max(most.first, std::abs(at(i, k) - at(i - 1, k)));
            if (k > 1)
                most.second = std::max(most.second, std::abs(at(i, k) - at(i, k - 1)));
        }
    return most;
}

/** Why it cannot be wrapped round the face; nothing when it can. */
std::optional<Failure> too_far(const Carving &carving, const Round &round) {
    const auto [low, high] = std::ranges::minmax(carving.heights);
    double from = 1e300, to = -1e300, least = 1e300;
    constexpr int STEPS = 16; // along each edge: what is furthest round a cone need not be a corner
    for (int i = 0; i <= STEPS; ++i)
        for (const double side : {-0.5, 0.5}) {
            const double along = static_cast<double>(i) / STEPS - 0.5;
            for (const auto &at : {Point2{along * carving.width, side * carving.height}, Point2{side * carving.width, along * carving.height}}) {
                const auto there = round.at(at);
                from = std::min(from, there.X());
                to = std::max(to, there.X());
                for (const double by : {carving.base, low, high}) {
                    const auto moved = Round{round.surface, there.X(), there.Y(), 0, 0, 0, 0, round.out};
                    least = std::min(least, moved.radius(by));
                }
            }
        }
    if (least < LEAST_RADIUS)
        return Failure{Error::bad_input, round.out > 0 ? "This is deeper than the part is round." : "This is higher than the hole is wide."};
    if (to - from > 2 * std::numbers::pi - GAP)
        return Failure{Error::bad_input, "This is longer than the way round the part."};
    return std::nullopt;
}

/** Puts a surface of x, y and height where it belongs. */
void place(const Surface &surface, const gp_Ax3 &frame, const std::optional<Round> &round) {
    gp_Trsf to;
    to.SetTransformation(frame, gp_Ax3());
    for (int i = 1; i <= surface->NbUPoles(); ++i)
        for (int k = 1; k <= surface->NbVPoles(); ++k) {
            const auto pole = surface->Pole(i, k);
            surface->SetPole(i, k, round ? round->lifted_point(round->at({pole.X(), pole.Y()}), pole.Z()) : pole.Transformed(to));
        }
}

/** The faces before they are put together, and what each is. */
struct Pieces {
    std::vector<std::pair<TopoDS_Face, CarvedPart>> faces;

    void add(const Handle(Geom_Surface) &surface, CarvedPart part) { faces.emplace_back(BRepBuilderAPI_MakeFace(surface, Precision::Confusion()).Face(), part); }
};

/** The first and last knot of each patch along a side. */
std::vector<std::pair<int, int>> split(int knots) {
    const int spans = knots - 1, parts = std::max(1, (spans + PATCH / 2) / PATCH);
    std::vector<std::pair<int, int>> all;
    for (int i = 0; i < parts; ++i)
        all.emplace_back(1 + spans * i / parts, 1 + spans * (i + 1) / parts);
    return all;
}

/** A surface in patches. */
std::vector<std::vector<Surface>> patches_of(const Surface &surface) {
    std::vector<std::vector<Surface>> all;
    for (const auto &[left, right] : split(surface->NbUKnots())) {
        auto &column = all.emplace_back();
        for (const auto &[front, back] : split(surface->NbVKnots()))
            column.push_back(GeomConvert::SplitBSplineSurface(surface, left, right, front, back, true, true));
    }
    return all;
}

Curve edge_of(const Surface &patch, CarvedPart side) {
    double u1 = 0, u2 = 0, v1 = 0, v2 = 0;
    patch->Bounds(u1, u2, v1, v2);
    const auto curve = side == CarvedPart::left    ? patch->UIso(u1)
                       : side == CarvedPart::right ? patch->UIso(u2)
                       : side == CarvedPart::front ? patch->VIso(v1)
                                                   : patch->VIso(v2);
    return opencascade::handle<Geom_BSplineCurve>::DownCast(curve);
}

/** The edges of the patches along a side, in order. */
std::vector<Curve> border(const std::vector<std::vector<Surface>> &patches, CarvedPart side) {
    std::vector<Curve> all;
    if (side == CarvedPart::left || side == CarvedPart::right)
        for (const auto &patch : side == CarvedPart::left ? patches.front() : patches.back())
            all.push_back(edge_of(patch, side));
    else
        for (const auto &column : patches)
            all.push_back(edge_of(side == CarvedPart::front ? column.front() : column.back(), side));
    return all;
}

constexpr CarvedPart SIDES[] = {CarvedPart::left, CarvedPart::right, CarvedPart::front, CarvedPart::back};

/** One flat face for each side and the base. */
void add_flat_sides(Pieces &pieces, const std::vector<std::vector<Surface>> &top, const Carving &carving, const gp_Trsf &to) {
    const auto corner = [&](double x, double y) { return gp_Pnt(x * carving.width / 2, y * carving.height / 2, carving.base).Transformed(to); };
    for (const auto side : SIDES) {
        BRepBuilderAPI_MakeWire wire;
        const auto curves = border(top, side);
        for (const auto &curve : curves)
            wire.Add(BRepBuilderAPI_MakeEdge(curve).Edge());
        const bool along_y = side == CarvedPart::left || side == CarvedPart::right;
        const double fixed = side == CarvedPart::left || side == CarvedPart::front ? -1 : 1;
        const auto first = along_y ? corner(fixed, -1) : corner(-1, fixed), last = along_y ? corner(fixed, 1) : corner(1, fixed);
        wire.Add(BRepBuilderAPI_MakeEdge(curves.back()->EndPoint(), last).Edge());
        wire.Add(BRepBuilderAPI_MakeEdge(last, first).Edge());
        wire.Add(BRepBuilderAPI_MakeEdge(first, curves.front()->StartPoint()).Edge());
        gp_Pln plane(first, gp_Dir(gp_Vec(first, last) ^ gp_Vec(first, curves.front()->StartPoint())));
        pieces.faces.emplace_back(BRepBuilderAPI_MakeFace(plane, wire.Wire(), true).Face(), side);
    }
    BRepBuilderAPI_MakeWire wire;
    const gp_Pnt corners[] = {corner(-1, -1), corner(1, -1), corner(1, 1), corner(-1, 1)};
    for (int i = 0; i < 4; ++i)
        wire.Add(BRepBuilderAPI_MakeEdge(corners[i], corners[(i + 1) % 4]).Edge());
    pieces.faces.emplace_back(BRepBuilderAPI_MakeFace(wire.Wire(), true).Face(), CarvedPart::base);
}

/** The sides and the base on a round face, in patches like the top. */
void add_round_sides(Pieces &pieces, const std::vector<std::vector<Surface>> &top, const std::vector<std::vector<Surface>> &base) {
    for (const auto side : SIDES) {
        const auto above = border(top, side), below = border(base, side);
        for (std::size_t i = 0; i < above.size(); ++i)
            pieces.add(GeomFill::Surface(above[i], below[i]), side);
    }
    for (const auto &column : base)
        for (const auto &patch : column)
            pieces.add(patch, CarvedPart::base);
}

/** Marks the edges between the patches of a smooth surface, so that they are not drawn (tessellate.cpp). */
void mark_seams(const TopoDS_Shape &solid, const std::vector<CarvedPart> &parts_of) {
    const auto faces = parts(solid, TopAbs_FACE), edges = parts(solid, TopAbs_EDGE);
    std::vector<int> first(static_cast<std::size_t>(edges.Extent()) + 1);
    const BRep_Builder builder;
    for (int f = 1; f <= faces.Extent(); ++f)
        for (TopExp_Explorer it(faces(f), TopAbs_EDGE); it.More(); it.Next()) {
            auto &other = first[static_cast<std::size_t>(edges.FindIndex(it.Current()))];
            if (!other)
                other = f;
            else if (other != f && parts_of[static_cast<std::size_t>(other) - 1] == parts_of[static_cast<std::size_t>(f) - 1])
                builder.Continuity(TopoDS::Edge(it.Current()), TopoDS::Face(faces(other)), TopoDS::Face(faces(f)), GeomAbs_C2);
        }
}

Result<Carved> put_together(const Pieces &pieces) {
    BRepBuilderAPI_Sewing sewing(TOUCHING);
    for (const auto &[face, part] : pieces.faces)
        sewing.Add(face);
    sewing.Perform();
    const auto shells = parts(sewing.SewedShape(), TopAbs_SHELL);
    if (shells.Extent() != 1 || sewing.NbFreeEdges())
        return Failure{Error::kernel_failure, "The geometry kernel could not close the relief."};
    TopoDS_Solid solid = BRepBuilderAPI_MakeSolid(TopoDS::Shell(shells(1))).Solid();
    BRepLib::OrientClosedSolid(solid);
    auto shape = checked(solid);
    if (!shape)
        return shape.failure();
    const auto faces = parts(shape->content().shape, TopAbs_FACE);
    Carved made{*shape, std::vector(static_cast<std::size_t>(faces.Extent()), CarvedPart::top)};
    for (const auto &[face, part] : pieces.faces) {
        const int number = faces.FindIndex(sewing.IsModified(face) ? sewing.Modified(face) : face);
        if (!number)
            return Failure{Error::kernel_failure, "The geometry kernel lost a face of the relief."};
        made.faces[static_cast<std::size_t>(number) - 1] = part;
    }
    mark_seams(shape->content().shape, made.faces);
    return made;
}

} // namespace

// trace: R-CAM-031.C9
Result<Carved> carved(const Carving &carving, const Plane &plane, const std::optional<CarvedRound> &on) {
    const auto side = [](std::size_t poles) { return poles >= 2 && poles <= MOST_POLES; };
    if (!side(carving.columns) || !side(carving.rows) || carving.heights.size() != carving.columns * carving.rows)
        return Failure{Error::bad_input, "A relief needs 2 to 400 points to a side."};
    if (!(carving.width > 0) || !(carving.height > 0) || carving.width > LARGEST || carving.height > LARGEST)
        return Failure{Error::bad_input, "The width and the height of a relief must be more than 0."};
    if (!std::ranges::all_of(carving.heights, usable) || !usable(carving.base) || carving.base >= std::ranges::min(carving.heights))
        return Failure{Error::bad_input, "The base of a relief must be more than 0."};
    return guarded([&]() -> Result<Carved> {
        const auto flat = plane_of(plane);
        if (!flat)
            return Failure{Error::bad_input, "The plane of the relief has no direction."};
        std::optional<Round> round;
        if (on) {
            const auto faces = parts(on->body.content().shape, TopAbs_FACE);
            if (on->face < 1 || static_cast<int>(on->face) > faces.Extent())
                return Failure{Error::bad_input, "The body has no such face."};
            round = round_of(TopoDS::Face(faces(static_cast<int>(on->face))), *flat);
            if (!round)
                return Failure{Error::bad_input, "A relief goes on a flat face, or on one that is round like a cylinder or a cone."};
            if (auto why = too_far(carving, *round))
                return *why;
        }
        const auto top = flat_surface(carving, std::nullopt);
        int across = 1, up = 1;
        if (round) {
            const auto [x, y] = turns(top, *round);
            across = std::max(1, static_cast<int>(std::ceil(x / TURN)));
            up = std::max(1, static_cast<int>(std::ceil(y / TURN)));
            refine(top, across, up);
        }
        place(top, flat->Position(), round);
        const auto patches = patches_of(top);
        Pieces pieces;
        for (const auto &column : patches)
            for (const auto &patch : column)
                pieces.add(patch, CarvedPart::top);
        if (round) {
            const auto base = flat_surface(carving, carving.base);
            refine(base, across, up);
            place(base, flat->Position(), round);
            add_round_sides(pieces, patches, patches_of(base));
        } else {
            gp_Trsf to;
            to.SetTransformation(flat->Position(), gp_Ax3());
            add_flat_sides(pieces, patches, carving, to);
        }
        return put_together(pieces);
    });
}

} // namespace kernel
