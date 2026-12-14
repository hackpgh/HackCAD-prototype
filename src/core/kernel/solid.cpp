/**
 * @file
 * Making solids, combining them and measuring them.
 */
#include "core/kernel/inside.h"

#include <BOPAlgo_Operation.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepAlgoAPI_BooleanOperation.hxx>
#include <BRepBndLib.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <GProp_GProps.hxx>
#include <NCollection_List.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>

const char *kernel::name(Error error) {
    switch (error) {
    case Error::open_profile: return "open_profile";
    case Error::self_crossing: return "self_crossing";
    case Error::hole_outside: return "hole_outside";
    case Error::zero_distance: return "zero_distance";
    case Error::direction_in_plane: return "direction_in_plane";
    case Error::bad_input: return "bad_input";
    case Error::empty_result: return "empty_result";
    case Error::kernel_failure: break;
    }
    return "kernel_failure";
}

NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> kernel::parts(const TopoDS_Shape &shape,
                                                                           TopAbs_ShapeEnum kind) {
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> map;
    TopExp::MapShapes(shape, kind, map);
    return map;
}

kernel::Result<kernel::Shape> kernel::checked(const TopoDS_Shape &shape) {
    bool good = !shape.IsNull() && BRepCheck_Analyzer(shape).IsValid();
    for (TopExp_Explorer shell(shape, TopAbs_SHELL); good && shell.More(); shell.Next())
        good = BRep_Tool::IsClosed(shell.Current());
    if (!good)
        return Failure{Error::kernel_failure, "The geometry kernel made a shape that is not a proper solid."};
    return Shape(std::make_shared<const Shape::Content>(Shape::Content{shape}));
}

kernel::Result<kernel::Shape> kernel::box(double width, double depth, double height) {
    for (const double size : {width, depth, height})
        if (!usable(size) || size <= 0.001)
            return Failure{Error::bad_input, "The sides of a box must be longer than 0.001 mm and at most 1 km."};
    return guarded([&] { return checked(BRepPrimAPI_MakeBox(width, depth, height).Shape()); });
}

kernel::Result<kernel::Shape> kernel::combine(Boolean operation, const Shape &first, const Shape &second) {
    return guarded([&]() -> Result<Shape> {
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
        work.Build();
        if (work.HasErrors())
            return Failure{Error::kernel_failure, "The geometry kernel could not combine the two shapes."};
        if (operation == Boolean::join)
            work.SimplifyResult();

        const auto solids = parts(work.Shape(), TopAbs_SOLID);
        if (solids.IsEmpty())
            return Failure{Error::empty_result, operation == Boolean::cut ? "The cut removes the whole shape."
                                                                          : "The two shapes have nothing in common."};
        return checked(solids.Extent() == 1 ? solids(1) : work.Shape());
    });
}

kernel::Result<kernel::Measures> kernel::measure(const Shape &shape) {
    return guarded([&]() -> Result<Measures> {
        const TopoDS_Shape &solid = shape.content().shape;
        Measures result;

        GProp_GProps volume, surface;
        // Of the kernel's ways to find a volume, this one is exact enough where round faces cut each other: plain
        // VolumeProperties() was off by 16 parts in a million there, this by less than one.
        if (BRepGProp::VolumePropertiesGK(solid, volume, 1e-8) < 0)
            return Failure{Error::kernel_failure, "The geometry kernel could not measure the shape."};
        BRepGProp::SurfaceProperties(solid, surface);
        result.volume = volume.Mass();
        result.surface = surface.Mass();

        Bnd_Box box;
        BRepBndLib::AddOptimal(solid, box, false, false); // from the surfaces, without the safety margin of Add()
        box.SetGap(0);
        box.Get(result.low.x, result.low.y, result.low.z, result.high.x, result.high.y, result.high.z);

        result.faces = parts(solid, TopAbs_FACE).Extent();
        result.edges = parts(solid, TopAbs_EDGE).Extent();
        result.corners = parts(solid, TopAbs_VERTEX).Extent();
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
