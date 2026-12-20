/**
 * @file
 * Hollowing a body to a wall, in one layer or two (R-FEAT-013, R-FEAT-014).
 */
#include "core/kernel/history.h"
#include "core/kernel/inside.h"
#include "core/kernel/shells.h"
#include "core/kernel/trace.h"

#include <BRepAdaptor_Surface.hxx>
#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_MakeShape.hxx>
#include <BRepBuilderAPI_MakeSolid.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepOffsetAPI_MakeOffsetShape.hxx>
#include <BRepOffsetAPI_MakeThickSolid.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRep_Builder.hxx>
#include <Bnd_Box.hxx>
#include <NCollection_List.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <gp_Pnt.hxx>

#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

using kernel::Error;
using kernel::Failure;
using kernel::From;
using kernel::Made;
using kernel::Result;
using History = std::vector<std::vector<From>>;

/** How often, and for how long at most, the largest wall that fits is looked for (R-HIST-010 C2). */
constexpr int TRIES = 8;
constexpr auto SEARCH_TIME = std::chrono::seconds(2);
/** The faces of a body that are looked at for its thinnest place, at most. */
constexpr int MOST_FACES_COMPARED = 400;

/** A length as people read it: `1.5 mm`. */
std::string mm(double length) {
    char text[32];
    std::snprintf(text, sizeof text, "%.4g mm", length);
    return text;
}

/** The faces of the body, and which of them are left open. */
struct Body {
    TopoDS_Shape solid;
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> faces;
    std::vector<bool> open;
    NCollection_List<TopoDS_Shape> open_list;
};

/** The roles of the faces that an offset makes. */
struct Roles {
    std::uint32_t kept, inner, rim;
};

/** Reads off an offset what each face of its result comes from. */
History offset_history(BRepBuilderAPI_MakeShape &work, const Body &body, const TopoDS_Shape &result, Roles roles) {
    kernel::Trace trace(result);
    for (int i = 1; i <= body.faces.Extent(); ++i) {
        const auto &face = body.faces(i);
        const auto number = static_cast<std::uint32_t>(i);
        const bool open = body.open[static_cast<std::size_t>(i - 1)];
        if (!work.IsDeleted(face)) {
            const NCollection_List<TopoDS_Shape> now = work.Modified(face);
            if (now.IsEmpty())
                trace.add(face, {From::What::face, open ? roles.rim : roles.kept, number});
            for (const auto &one : now)
                trace.add(one, {From::What::face, open ? roles.rim : roles.kept, number});
        }
        const NCollection_List<TopoDS_Shape> made = work.Generated(face);
        for (const auto &one : made)
            trace.add(one, {From::What::face, open ? roles.rim : roles.inner, number});
    }
    trace.generated(work, body.solid, 0);
    return std::move(trace).faces();
}

/** The one solid of a result, or the result. */
TopoDS_Shape solid_of(const TopoDS_Shape &shape) {
    const auto solids = kernel::parts(shape, TopAbs_SOLID);
    if (solids.Extent() == 1)
        return solids(1);
    if (solids.IsEmpty()) {
        const auto shells = kernel::parts(shape, TopAbs_SHELL);
        if (shells.Extent() == 1)
            return BRepBuilderAPI_MakeSolid(TopoDS::Shell(shells(1))).Solid();
    }
    return shape;
}

/** A wall `by` mm thick at right angles to the faces of the body, open where it is to be open: inwards below 0. */
Result<Made> thick(const Body &body, double by, Roles roles) {
    BRepOffsetAPI_MakeThickSolid work;
    work.MakeThickSolidByJoin(body.solid, body.open_list, by, 1e-6, BRepOffset_Skin, false, false, GeomAbs_Intersection);
    if (!work.IsDone())
        return Failure{Error::kernel_failure, "The geometry kernel could not make a wall " + mm(std::abs(by)) + " thick here."};
    const auto good = kernel::checked(kernel::oriented_solid(solid_of(work.Shape())));
    if (!good)
        return good.failure();
    return Made{*good, offset_history(work, body, good->content().shape, roles)};
}

/** The whole body grown or shrunk by `by` mm at right angles to its faces; each of its faces is the inner side of the wall. */
Result<Made> offset(const Body &body, double by) {
    BRepOffsetAPI_MakeOffsetShape work;
    work.PerformByJoin(body.solid, by, 1e-6, BRepOffset_Skin, false, false, GeomAbs_Intersection);
    if (!work.IsDone())
        return Failure{Error::kernel_failure, "The geometry kernel could not make a wall " + mm(std::abs(by)) + " thick here."};
    const auto good = kernel::checked(kernel::oriented_solid(solid_of(work.Shape())));
    if (!good)
        return good.failure();
    const auto role = static_cast<std::uint32_t>(kernel::hollow_wall);
    return Made{*good, offset_history(work, body, good->content().shape, {role, role, role})};
}

/** What the faces of a boolean of two made shapes come from, through what the faces of each came from. */
History through(const History &result, const std::array<const History *, 2> &operands) {
    History all(result.size());
    for (std::size_t i = 0; i < result.size(); ++i)
        for (const auto &from : result[i])
            if (from.what == From::What::face && from.operand < operands.size() && from.number >= 1 &&
                from.number <= operands[from.operand]->size()) {
                const auto &before = (*operands[from.operand])[from.number - 1];
                all[i].insert(all[i].end(), before.begin(), before.end());
            }
    return all;
}

/** Combines two made shapes, and keeps what their faces come from. */
Result<Made> combined(kernel::Boolean how, const Made &first, const Made &second) {
    const auto made = kernel::combine_traced(how, first.shape, second.shape);
    if (!made)
        return made.failure();
    return Made{made->shape, through(made->faces, {&first.faces, &second.faces})};
}

/** The body as it is, each face from itself. */
Made as_it_is(const kernel::Shape &shape, const Body &body) {
    History faces;
    for (int i = 1; i <= body.faces.Extent(); ++i)
        faces.push_back({{From::What::face, kernel::hollow_kept, static_cast<std::uint32_t>(i)}});
    return {shape, std::move(faces)};
}

/** A wall of one layer, open or closed. */
Result<Made> single(const kernel::Shape &shape, const Body &body, double wall, bool outside) {
    if (!body.open_list.IsEmpty())
        return thick(body, outside ? wall : -wall, {kernel::hollow_kept, kernel::hollow_wall, kernel::hollow_rim});
    const auto other = offset(body, outside ? wall : -wall);
    if (!other)
        return other.failure();
    // R-FEAT-013 C2: a closed hollow, the body without a smaller copy of itself, or a larger copy without the body.
    return outside ? combined(kernel::Boolean::cut, *other, as_it_is(shape, body)) : combined(kernel::Boolean::cut, as_it_is(shape, body), *other);
}

/** The direction away from the opening, as the axis nearest to it and its sign; up for a closed body. */
std::pair<int, double> away_from_opening(const Body &body) {
    if (body.open_list.IsEmpty())
        return {2, 1};
    const auto face = TopoDS::Face(body.open_list.First());
    const BRepAdaptor_Surface surface(face);
    if (surface.GetType() != GeomAbs_Plane)
        return {2, 1};
    auto normal = surface.Plane().Axis().Direction();
    if (face.Orientation() == TopAbs_REVERSED)
        normal.Reverse();
    const std::array<double, 3> away{-normal.X(), -normal.Y(), -normal.Z()};
    int axis = 0;
    for (int i = 1; i < 3; ++i)
        if (std::abs(away[static_cast<std::size_t>(i)]) > std::abs(away[static_cast<std::size_t>(axis)]))
            axis = i;
    return {axis, away[static_cast<std::size_t>(axis)] >= 0 ? 1.0 : -1.0};
}

/** The ribs as boxes as thick as the liner, evenly along the longest side, in a band under the face opposite the opening. */
Made rib_boxes(const Body &body, const kernel::Hollow &how) {
    Bnd_Box bounds;
    BRepBndLib::AddOptimal(body.solid, bounds, false, false);
    std::array<double, 3> low{}, high{};
    bounds.Get(low[0], low[1], low[2], high[0], high[1], high[2]);
    const auto [up, sign] = away_from_opening(body);
    const int first = (up + 1) % 3, second = (up + 2) % 3;
    const auto u = static_cast<std::size_t>(up);
    const auto along = static_cast<std::size_t>(high[static_cast<std::size_t>(first)] - low[static_cast<std::size_t>(first)] >=
                                                        high[static_cast<std::size_t>(second)] - low[static_cast<std::size_t>(second)]
                                                    ? first
                                                    : second);
    const auto across = 3 - u - along;
    const double depth = how.wall + how.gap + how.liner;
    BRep_Builder builder;
    TopoDS_Compound all;
    builder.MakeCompound(all);
    History faces;
    for (int k = 0; k < how.ribs; ++k) {
        std::array<double, 3> from{}, to{};
        const double centre = low[along] + (high[along] - low[along]) * (k + 0.5) / how.ribs;
        from[along] = centre - how.liner / 2;
        to[along] = centre + how.liner / 2;
        from[across] = low[across] - 1;
        to[across] = high[across] + 1;
        from[u] = sign > 0 ? high[u] - depth : low[u] - 1;
        to[u] = sign > 0 ? high[u] + 1 : low[u] + depth;
        const auto box = BRepPrimAPI_MakeBox(gp_Pnt(from[0], from[1], from[2]), gp_Pnt(to[0], to[1], to[2])).Shape();
        builder.Add(all, box);
        const auto sides = kernel::parts(box, TopAbs_FACE);
        for (int j = 1; j <= sides.Extent(); ++j)
            faces.push_back({{From::What::piece, static_cast<std::uint32_t>(k), static_cast<std::uint32_t>(j)}});
    }
    return {kernel::Shape(std::make_shared<const kernel::Shape::Content>(kernel::Shape::Content{all})), std::move(faces)};
}

/** Two made shapes side by side, as one shape of two solids. */
Result<Made> side_by_side(const Made &first, const Made &second) {
    BRep_Builder builder;
    TopoDS_Compound both;
    builder.MakeCompound(both);
    builder.Add(both, first.shape.content().shape);
    builder.Add(both, second.shape.content().shape);
    const auto good = kernel::checked(both);
    if (!good)
        return good.failure();
    kernel::Trace trace(both);
    for (const auto *made : {&first, &second}) {
        const auto faces = kernel::parts(made->shape.content().shape, TopAbs_FACE);
        for (int i = 1; i <= faces.Extent(); ++i)
            for (const auto &from : made->faces[static_cast<std::size_t>(i - 1)])
                trace.add(faces(i), from);
    }
    return Made{*good, std::move(trace).faces()};
}

/** A wall, a gap and a liner, joined by ribs or two solids (R-FEAT-014). */
Result<Made> layered(const Body &body, const kernel::Hollow &how) {
    const auto outer = thick(body, -how.wall, {kernel::hollow_kept, kernel::hollow_wall, kernel::hollow_rim});
    if (!outer)
        return outer;
    const Roles out{kernel::hollow_kept, kernel::hollow_liner_out, kernel::hollow_liner_rim};
    const Roles in{kernel::hollow_kept, kernel::hollow_liner_in, kernel::hollow_liner_rim};
    const auto to_gap = thick(body, -(how.wall + how.gap), out);
    const auto to_liner = thick(body, -(how.wall + how.gap + how.liner), in);
    if (!to_gap || !to_liner)
        return to_gap ? to_liner.failure() : to_gap.failure();
    const auto liner = combined(kernel::Boolean::cut, *to_liner, *to_gap);
    if (!liner)
        return liner;
    if (how.ribs == 0)
        return side_by_side(*outer, *liner);
    const auto ribs = combined(kernel::Boolean::intersect, *to_gap, rib_boxes(body, how));
    if (!ribs)
        return ribs;
    const auto held = combined(kernel::Boolean::join, *outer, *ribs);
    if (!held)
        return held;
    return combined(kernel::Boolean::join, *held, *liner);
}

/** The thinnest place of a body between two flat faces that face away from each other, and one of them. */
struct Thin {
    double across = 0;
    std::uint32_t face = 0;
};

/** One flat face, with its outward normal. */
struct Flat {
    std::uint32_t number = 0;
    gp_Pnt point;
    gp_Dir normal;
};

std::optional<Thin> thinnest(const Body &body) {
    std::vector<Flat> flats;
    for (int i = 1; i <= body.faces.Extent() && i <= MOST_FACES_COMPARED; ++i) {
        if (body.open[static_cast<std::size_t>(i - 1)])
            continue;
        const auto face = TopoDS::Face(body.faces(i));
        const BRepAdaptor_Surface surface(face);
        if (surface.GetType() != GeomAbs_Plane)
            continue;
        auto normal = surface.Plane().Axis().Direction();
        if (face.Orientation() == TopAbs_REVERSED)
            normal.Reverse();
        flats.push_back({static_cast<std::uint32_t>(i), surface.Plane().Location(), normal});
    }
    std::optional<Thin> found;
    for (std::size_t i = 0; i < flats.size(); ++i)
        for (std::size_t j = i + 1; j < flats.size(); ++j) {
            const auto &a = flats[i], &b = flats[j];
            if (a.normal.Dot(b.normal) > -0.99999)
                continue;
            const double across = -gp_Vec(a.point, b.point).Dot(gp_Vec(a.normal)); // b lies behind a: material between them
            if (across <= 1e-6 || (found && across >= found->across))
                continue;
            BRepExtrema_DistShapeShape distance(body.faces(static_cast<int>(a.number)), body.faces(static_cast<int>(b.number)));
            if (distance.IsDone() && distance.Value() <= across + 1e-6) // they lie across from each other
                found = Thin{across, a.number};
        }
    return found;
}

/**
 * The failure of a wall that does not fit, with the largest that builds: at most TRIES within SEARCH_TIME between 0 and
 * `below`, rounded down to 0.1 mm and built once more (R-HIST-010 C2, C3).
 */
Failure too_thick(const std::function<bool(double)> &builds, double wall, double below, std::optional<Thin> thin) {
    const auto start = std::chrono::steady_clock::now();
    double low = 0, high = below;
    for (int i = 0; i < TRIES && std::chrono::steady_clock::now() - start < SEARCH_TIME; ++i) {
        const double middle = (low + high) / 2;
        (builds(middle) ? low : high) = middle;
    }
    const double fits = std::floor(low * 10 + 1e-9) / 10;
    const bool offered = fits >= 0.1 && builds(fits);
    std::string reason = "Wall too thick here: " + mm(wall) + (thin ? " on both sides needs " + mm(2 * wall) + ", where the body is " +
                                                                           mm(thin->across) + " across."
                                                                     : " does not fit this body.");
    if (offered)
        reason += " Try " + mm(fits) + ".";
    return Failure{Error::wall_too_thick, reason, offered ? std::optional(fits) : std::nullopt, thin ? thin->face : 0};
}

/** Why the settings cannot be used; empty when they can. */
std::string wrong(const kernel::Hollow &how, int faces) {
    if (!kernel::usable(how.wall) || how.wall <= 0.001)
        return "The wall must be more than 0.001 mm.";
    for (const auto face : how.open)
        if (face < 1 || face > static_cast<std::uint32_t>(faces))
            return "The body has no face " + std::to_string(face) + ".";
    if (how.liner == 0)
        return {};
    if (!kernel::usable(how.gap) || how.gap <= 0.001 || !kernel::usable(how.liner) || how.liner <= 0.001)
        return "The gap and the liner must be more than 0.001 mm.";
    if (how.outside)
        return "Two layers are made inside the body.";
    if (how.ribs < 0 || how.ribs > kernel::MOST_RIBS)
        return "A shell has from 0 to " + std::to_string(kernel::MOST_RIBS) + " ribs.";
    return {};
}

} // namespace

kernel::Result<kernel::Made> kernel::hollow(const Shape &shape, const Hollow &how) {
    return guarded([&]() -> Result<Made> {
        Body body{shape.content().shape, parts(shape.content().shape, TopAbs_FACE), {}, {}};
        if (const auto why = wrong(how, body.faces.Extent()); !why.empty())
            return Failure{Error::bad_input, why};
        body.open.assign(static_cast<std::size_t>(body.faces.Extent()), false);
        for (const auto face : how.open) {
            if (!body.open[face - 1])
                body.open_list.Append(body.faces(static_cast<int>(face)));
            body.open[face - 1] = true;
        }
        const bool layers = how.liner > 0;
        const auto thin = how.outside ? std::nullopt : thinnest(body);
        const double need = layers ? how.wall + how.gap + how.liner : how.wall;
        if (thin && 2 * need >= thin->across - 1e-7) {
            if (layers)
                return Failure{Error::layers_do_not_fit,
                               "Wall " + mm(how.wall) + ", gap " + mm(how.gap) + " and liner " + mm(how.liner) + " need " + mm(need) +
                                   " per side, " + mm(2 * need) + " in all, where the body is " + mm(thin->across) + " across here.",
                               need, thin->face};
            const auto builds = [&](double wall) { return static_cast<bool>(single(shape, body, wall, false)); };
            return too_thick(builds, how.wall, thin->across / 2, thin);
        }
        auto made = layers ? layered(body, how) : single(shape, body, how.wall, how.outside);
        if (!made && made.failure().error == Error::kernel_failure && !layers) {
            const auto builds = [&](double wall) { return static_cast<bool>(single(shape, body, wall, how.outside)); };
            return too_thick(builds, how.wall, how.wall, std::nullopt);
        }
        return made;
    });
}
