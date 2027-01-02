/**
 * @file
 * Making solids, combining them and measuring them.
 */
#include "core/kernel/inside.h"
#include "core/kernel/retry.h"
#include "core/kernel/trace.h"

#include <BOPAlgo_Operation.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_BooleanOperation.hxx>
#include <BRepBndLib.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <BRepLib.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <GProp_GProps.hxx>
#include <Geom_BSplineCurve.hxx>
#include <Geom_BSplineSurface.hxx>
#include <NCollection_List.hxx>
#include <OSD_Parallel.hxx>
#include <Standard_Version.hxx>
#include <TopLoc_Location.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Solid.hxx>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace {

/** The order that a test asked for. */
std::atomic<kernel::Order> &order() {
    static std::atomic<kernel::Order> set = kernel::Order::kernel;
    return set;
}

} // namespace

void kernel::set_order(Order given) { order() = given; }

void kernel::ready() {
    // Other threads wait here until the first one is through. After an exception the next operation tries again.
    static const bool done = [] {
        BRepLib::Plane();                    // The plane of all edges that are made flat, such as the lines of a view.
        OSD_Parallel::NbLogicalProcessors(); // How many threads the kernel's parallel work takes.
        return true;
    }();
    static_cast<void>(done);
}

const char *kernel::name(Error error) {
    switch (error) {
    case Error::open_profile: return "open_profile";
    case Error::self_crossing: return "self_crossing";
    case Error::hole_outside: return "hole_outside";
    case Error::zero_distance: return "zero_distance";
    case Error::direction_in_plane: return "direction_in_plane";
    case Error::bad_input: return "bad_input";
    case Error::empty_result: return "empty_result";
    case Error::out_of_memory: return "out_of_memory";
    case Error::lost_reference: return "lost_reference";
    case Error::taper_closes: return "taper_closes";
    case Error::touches_nothing: return "touches_nothing";
    case Error::end_not_met: return "end_not_met";
    case Error::face_vanishes: return "face_vanishes";
    case Error::profile_crosses_axis: return "profile_crosses_axis";
    case Error::axis_not_in_plane: return "axis_not_in_plane";
    case Error::path_too_tight: return "path_too_tight";
    case Error::path_leaves_face: return "path_leaves_face";
    case Error::guide_misses_profile: return "guide_misses_profile";
    case Error::same_plane: return "same_plane";
    case Error::too_large: return "too_large";
    case Error::cannot_round: return "cannot_round";
    case Error::blend_failed: return "blend_failed";
    case Error::bad_count: return "bad_count";
    case Error::bodies_do_not_touch: return "bodies_do_not_touch";
    case Error::touches_on_edge_only: return "touches_on_edge_only";
    case Error::nothing_left: return "nothing_left";
    case Error::wall_too_thick: return "wall_too_thick";
    case Error::layers_do_not_fit: return "layers_do_not_fit";
    case Error::cannot_draft: return "cannot_draft";
    case Error::corner_too_tight: return "corner_too_tight";
    case Error::not_closed_opening: return "not_closed_opening";
    case Error::no_common_plane: return "no_common_plane";
    case Error::no_wall_on_seam: return "no_wall_on_seam";
    case Error::kernel_failure: break;
    }
    return "kernel_failure";
}

NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> kernel::parts(const TopoDS_Shape &shape,
                                                                           TopAbs_ShapeEnum kind) {
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> map;
    TopExp::MapShapes(shape, kind, map);
    const auto how = order().load();
    if (how == Order::kernel)
        return map;
    // Evenly mixed, the same for every shape with as many parts: each step is prime to all counts that tests have.
    const auto count = static_cast<std::size_t>(map.Extent());
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> other;
    for (std::size_t i = 0; i < count; ++i)
        other.Add(map(static_cast<int>(how == Order::reversed ? count - i : (i * 7919 + count / 2) % count + 1)));
    return other;
}

kernel::Result<kernel::Shape> kernel::checked(const TopoDS_Shape &shape) {
    // On all cores: the check of a body of 200 faces took a fifth of a preview on one (R-FEAT-008 C3).
    bool good = !shape.IsNull() && BRepCheck_Analyzer(shape, true, true).IsValid();
    for (TopExp_Explorer shell(shape, TopAbs_SHELL); good && shell.More(); shell.Next())
        good = BRep_Tool::IsClosed(shell.Current());
    if (!good)
        return Failure{Error::kernel_failure, "The geometry kernel made a shape that is not a proper solid."};
    return Shape(std::make_shared<const Shape::Content>(Shape::Content{shape}));
}

TopoDS_Shape kernel::oriented_solid(const TopoDS_Shape &shape) {
    if (shape.ShapeType() != TopAbs_SOLID)
        return shape;
    TopoDS_Solid solid = TopoDS::Solid(shape);
    BRepLib::OrientClosedSolid(solid);
    return solid;
}

kernel::Result<kernel::Shape> kernel::box(double width, double depth, double height) {
    for (const double size : {width, depth, height})
        if (!usable(size) || size <= 0.001)
            return Failure{Error::bad_input, "The sides of a box must be longer than 0.001 mm and at most 1 km."};
    return guarded([&] { return checked(BRepPrimAPI_MakeBox(width, depth, height).Shape()); });
}

kernel::Result<kernel::Shape> kernel::combine(Boolean operation, const Shape &first, const Shape &second, double *tolerance) {
    const auto made = combine_traced(operation, first, second, tolerance);
    return made ? Result<Shape>(made->shape) : made.failure();
}

kernel::Result<kernel::Made> kernel::combine_traced(Boolean operation, const Shape &first, const Shape &second, double *tolerance) {
    const auto attempt = [&](double fuzzy) -> Result<Made> {
        NCollection_List<TopoDS_Shape> arguments, tools;
        arguments.Append(first.content().shape);
        tools.Append(second.content().shape);

        BRepAlgoAPI_BooleanOperation work;
        work.SetOperation(operation == Boolean::join  ? BOPAlgo_FUSE
                          : operation == Boolean::cut ? BOPAlgo_CUT
                                                      : BOPAlgo_COMMON);
        work.SetArguments(arguments);
        work.SetTools(tools);
        work.SetNonDestructive(true); // otherwise it may widen the tolerances of the shapes it is given
        if (fuzzy > 0)
            work.SetFuzzyValue(fuzzy);
        work.Build();
        if (work.HasErrors())
            return Failure{Error::kernel_failure, "The geometry kernel could not combine the two shapes."};
        if (operation == Boolean::join)
            work.SimplifyResult();

        const auto solids = parts(work.Shape(), TopAbs_SOLID);
        if (solids.IsEmpty())
            return Failure{Error::empty_result, operation == Boolean::cut ? "The cut removes the whole shape."
                                                                          : "The two shapes have nothing in common."};
        const auto good = checked(solids.Extent() == 1 ? solids(1) : work.Shape());
        if (!good)
            return good.failure();
        Trace trace(good->content().shape);
        trace.follow(work, first.content().shape, 0);
        trace.follow(work, second.content().shape, 1);
        return Made{*good, std::move(trace).faces()};
    };
    return with_tolerances([&](double fuzzy) { return guarded([&] { return attempt(fuzzy); }); }, tolerance);
}

std::size_t kernel::bytes_of(const Shape &shape) {
    // Rounded up: a face has a surface, a wire and a curve on it for each edge, an edge a curve and two corners. Only the
    // poles of free surfaces and curves can be many, so those are counted.
    std::size_t bytes = 1024;
    for (const auto &face : parts(shape.content().shape, TopAbs_FACE)) {
        bytes += 2048;
        TopLoc_Location place;
        const auto surface = occ::down_cast<Geom_BSplineSurface>(BRep_Tool::Surface(TopoDS::Face(face), place));
        if (!surface.IsNull())
            bytes += static_cast<std::size_t>(surface->NbUPoles()) * static_cast<std::size_t>(surface->NbVPoles()) * 32;
    }
    for (const auto &edge : parts(shape.content().shape, TopAbs_EDGE)) {
        bytes += 1024;
        double from = 0, to = 0;
        const auto curve = occ::down_cast<Geom_BSplineCurve>(BRep_Tool::Curve(TopoDS::Edge(edge), from, to));
        if (!curve.IsNull())
            bytes += static_cast<std::size_t>(curve->NbPoles()) * 32;
    }
    return bytes;
}

std::uint32_t kernel::face_count(const Shape &shape) {
    return static_cast<std::uint32_t>(parts(shape.content().shape, TopAbs_FACE).Extent());
}

std::string_view kernel::version() { return "adapter 1, Open CASCADE " OCC_VERSION_COMPLETE; }

kernel::Result<kernel::Measures> kernel::bounding_box(const Shape &shape) {
    return guarded([&]() -> Result<Measures> {
        Measures result;
        Bnd_Box box;
        BRepBndLib::AddOptimal(shape.content().shape, box, false, false); // from the surfaces, without the safety margin of Add()
        box.SetGap(0);
        box.Get(result.low.x, result.low.y, result.low.z, result.high.x, result.high.y, result.high.z);
        return result;
    });
}

namespace {

/** Spans of a surface from which on the exact way to find a volume takes too long: 45 s for a relief of 400 x 400 poles. */
constexpr int MANY_SPANS = 100;

bool has_many_spans(const TopoDS_Face &face) {
    TopLoc_Location place;
    const auto surface = occ::down_cast<Geom_BSplineSurface>(BRep_Tool::Surface(face, place));
    return !surface.IsNull() && (surface->NbUKnots() - 1) * (surface->NbVKnots() - 1) > MANY_SPANS;
}

/**
 * The volume of a shape. Of the kernel's ways to find it, VolumePropertiesGK() is exact enough where round faces cut each other:
 * plain VolumeProperties() was off by 16 parts in a million there, this by less than one. A shape with a surface of many spans,
 * as a relief has, is measured in the plain way, which goes span by span: that is far quicker, and those few parts do not matter there.
 */
std::optional<double> volume_of(const TopoDS_Shape &shape) {
    GProp_GProps volume;
    for (TopExp_Explorer it(shape, TopAbs_FACE); it.More(); it.Next())
        if (has_many_spans(TopoDS::Face(it.Current()))) {
            BRepGProp::VolumeProperties(shape, volume);
            return volume.Mass();
        }
    if (BRepGProp::VolumePropertiesGK(shape, volume, 1e-8) < 0)
        return std::nullopt;
    return volume.Mass();
}

} // namespace

kernel::Result<kernel::Measures> kernel::volume_and_box(const Shape &shape) {
    return guarded([&]() -> Result<Measures> {
        const auto box = bounding_box(shape);
        if (!box)
            return box;
        auto result = *box;
        const auto volume = volume_of(shape.content().shape);
        if (!volume)
            return Failure{Error::kernel_failure, "The geometry kernel could not measure the shape."};
        result.volume = *volume;
        return result;
    });
}

kernel::Result<kernel::Measures> kernel::measure(const Shape &shape) {
    return guarded([&]() -> Result<Measures> {
        const TopoDS_Shape &solid = shape.content().shape;
        auto bulk = volume_and_box(shape);
        if (!bulk)
            return bulk;
        auto result = *bulk;
        GProp_GProps surface;
        BRepGProp::SurfaceProperties(solid, surface);
        result.surface = surface.Mass();

        result.faces = parts(solid, TopAbs_FACE).Extent();
        result.edges = parts(solid, TopAbs_EDGE).Extent();
        result.corners = parts(solid, TopAbs_VERTEX).Extent();
        result.solids = parts(solid, TopAbs_SOLID).Extent();
        return result;
    });
}

namespace {

/** The part of a shape with a number, counted from 1; a null shape when there is none. */
TopoDS_Shape part(const kernel::Shape &shape, TopAbs_ShapeEnum kind, std::uint32_t number) {
    const auto all = kernel::parts(shape.content().shape, kind);
    return number >= 1 && number <= static_cast<std::uint32_t>(all.Extent()) ? all(static_cast<int>(number)) : TopoDS_Shape();
}

} // namespace

kernel::Result<kernel::FaceMeasures> kernel::measure_face(const Shape &shape, std::uint32_t face) {
    return guarded([&]() -> Result<FaceMeasures> {
        const auto found = part(shape, TopAbs_FACE, face);
        if (found.IsNull())
            return Failure{Error::bad_input, "The shape has no face " + std::to_string(face) + "."};
        GProp_GProps surface;
        BRepGProp::SurfaceProperties(found, surface);
        return FaceMeasures{surface.Mass(), BRepAdaptor_Surface(TopoDS::Face(found)).GetType() == GeomAbs_Plane};
    });
}

kernel::Result<double> kernel::edge_length(const Shape &shape, std::uint32_t edge) {
    return guarded([&]() -> Result<double> {
        const auto found = part(shape, TopAbs_EDGE, edge);
        if (found.IsNull())
            return Failure{Error::bad_input, "The shape has no edge " + std::to_string(edge) + "."};
        GProp_GProps line;
        BRepGProp::LinearProperties(found, line);
        return line.Mass();
    });
}
