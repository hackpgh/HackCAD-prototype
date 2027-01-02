/**
 * @file
 * From a solid to triangles and lines.
 */
#include "core/kernel/meshing.h"

#include "core/kernel/inside.h"

#include <BRepBuilderAPI_Copy.hxx>
#include <BRep_Builder.hxx>
#include <BRepGProp_Face.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRep_Tool.hxx>
#include <Geom_BSplineSurface.hxx>
#include <Geom_Surface.hxx>
#include <IMeshTools_MeshAlgoType.hxx>
#include <IMeshTools_Parameters.hxx>
#include <Poly_PolygonOnTriangulation.hxx>
#include <Poly_Triangulation.hxx>
#include <Precision.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Face.hxx>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace kernel {
namespace {

using Faces = NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher>;

/** A point of the kernel. */
Vec3 vec(const gp_XYZ &p) { return {p.X(), p.Y(), p.Z()}; }

/** Adds the triangles of a meshed face, with normals from its true surface. */
void add_face(Mesh &mesh, const TopoDS_Face &face, const Poly_Triangulation &net, const gp_Trsf &place,
              std::uint32_t number) {
    const bool reversed = face.Orientation() == TopAbs_REVERSED;
    const auto first = static_cast<std::uint32_t>(mesh.points.size());
    const auto corners = [&](int triangle) {
        std::array<int, 3> nodes{};
        net.Triangle(triangle).Get(nodes[0], nodes[1], nodes[2]);
        if (reversed)
            std::swap(nodes[1], nodes[2]);
        return nodes;
    };

    const BRepGProp_Face surface(face);
    std::vector<gp_XYZ> normals;
    for (int i = 1; i <= net.NbNodes(); ++i) {
        const gp_Pnt2d uv = net.UVNode(i);
        gp_Pnt point;
        gp_Vec normal;
        surface.Normal(uv.X(), uv.Y(), point, normal);
        normals.push_back(normal.XYZ());
        mesh.points.push_back({vec(net.Node(i).Transformed(place).XYZ()), {}});
    }
    for (int i = 1; i <= net.NbTriangles(); ++i) {
        const auto [a, b, c] = corners(i);
        const auto index = [&](int node) { return first + static_cast<std::uint32_t>(node - 1); };
        mesh.triangles.push_back({{index(a), index(b), index(c)}, number});
        // At a tip, such as that of a cone, the surface has no direction: the triangle's has to do.
        for (const int node : {a, b, c}) {
            gp_XYZ &normal = normals[static_cast<std::size_t>(node - 1)];
            if (normal.Modulus() < Precision::Confusion()) {
                const gp_Pnt from = net.Node(a).Transformed(place);
                normal = gp_Vec(from, net.Node(b).Transformed(place))
                             .Crossed(gp_Vec(from, net.Node(c).Transformed(place)))
                             .XYZ();
            }
        }
    }
    for (std::size_t i = 0; i < normals.size(); ++i)
        if (normals[i].Modulus() > 0)
            mesh.points[first + i].normal = vec(normals[i].Normalized());
}

/** The edges between the patches of one smooth surface, as carved.cpp marks them: nobody wants to see them or to pick one. */
std::vector<bool> seams_of(const Faces &edges, const Faces &faces) {
    std::vector<int> first(static_cast<std::size_t>(edges.Extent()) + 1);
    std::vector<bool> seams(first.size());
    for (int f = 1; f <= faces.Extent(); ++f) {
        const auto &face = TopoDS::Face(faces(f));
        TopLoc_Location location;
        if (opencascade::handle<Geom_BSplineSurface>::DownCast(BRep_Tool::Surface(face, location)).IsNull())
            continue;
        for (TopExp_Explorer it(face, TopAbs_EDGE); it.More(); it.Next()) {
            const auto number = static_cast<std::size_t>(edges.FindIndex(it.Current()));
            if (!first[number])
                first[number] = f;
            else if (first[number] != f)
                seams[number] = BRep_Tool::Continuity(TopoDS::Edge(it.Current()), TopoDS::Face(faces(first[number])), face) == GeomAbs_C2;
        }
    }
    return seams;
}

} // namespace

TopoDS_Shape MeshedCopy::face(const TopoDS_Shape &original) const {
    // The copy knows its faces, but not which side of them is outside.
    return maker->ModifiedShape(original).Oriented(original.Orientation());
}

std::optional<Failure> bad_mesh_input(double chord, double angle) {
    if (!usable(chord) || chord < 0.0001 || !(angle >= 1 && angle <= 90))
        return Failure{Error::bad_input,
                       "A mesh needs a tolerance of at least 0.0001 mm and an angle of 1 to 90 degrees."};
    return {};
}

MeshedCopy meshed_copy(const TopoDS_Shape &original, double chord, double angle, bool quick) {
    MeshedCopy copy{std::make_shared<BRepBuilderAPI_Copy>(original, true, false)};
    IMeshTools_Parameters settings;
    settings.Deflection = settings.DeflectionInterior = chord;
    settings.Angle = settings.AngleInterior = angle * std::numbers::pi / 180;
    settings.MinSize = Precision::Confusion(); // by default a tenth of the chord, too coarse for a pin hole
    settings.MeshAlgo = quick ? IMeshTools_MeshAlgoType_Delabella : IMeshTools_MeshAlgoType_Watson;
    BRepMesh_IncrementalMesh(copy.maker->Shape(), settings);
    return copy;
}

Result<Mesh> mesh_from(const TopoDS_Shape &original, const MeshedCopy &copy) {
    Mesh mesh;
    const auto edges = parts(original, TopAbs_EDGE);
    const auto faces = parts(original, TopAbs_FACE);
    auto drawn = seams_of(edges, faces);
    for (int f = 1; f <= faces.Extent(); ++f) {
        const TopoDS_Face face = TopoDS::Face(copy.face(faces(f)));
        TopLoc_Location location;
        const auto net = BRep_Tool::Triangulation(face, location);
        if (net.IsNull())
            return Failure{Error::kernel_failure, "The geometry kernel could not make triangles for a face."};
        const gp_Trsf place = location.Transformation();
        add_face(mesh, face, *net, place, static_cast<std::uint32_t>(f));

        for (TopExp_Explorer it(faces(f), TopAbs_EDGE); it.More(); it.Next()) {
            const int number = edges.FindIndex(it.Current());
            const TopoDS_Edge edge = TopoDS::Edge(copy.maker->ModifiedShape(it.Current()));
            const auto line = BRep_Tool::PolygonOnTriangulation(edge, net, location);
            if (drawn[static_cast<std::size_t>(number)] || BRep_Tool::Degenerated(edge) || line.IsNull())
                continue;
            drawn[static_cast<std::size_t>(number)] = true;
            Polyline polyline{{}, static_cast<std::uint32_t>(number)};
            for (int i = 1; i <= line->NbNodes(); ++i)
                polyline.points.push_back(vec(net->Node(line->Node(i)).Transformed(place).XYZ()));
            mesh.edges.push_back(std::move(polyline));
        }
    }
    return mesh;
}

Result<Mesh> tessellate(const Shape &shape, double chord, double angle) {
    if (const auto bad = bad_mesh_input(chord, angle))
        return *bad;
    return guarded([&]() -> Result<Mesh> {
        const TopoDS_Shape &original = shape.content().shape;
        return mesh_from(original, meshed_copy(original, chord, angle));
    });
}

namespace {

/** The surfaces that the faces of a shape lie in, each with the places it is put at: a prism puts the surface of its base at its top. */
using Surfaces = std::map<const Geom_Surface *, std::vector<TopLoc_Location>>;

/** The surface of a face and where it is put. */
std::pair<const Geom_Surface *, TopLoc_Location> surface_of(const TopoDS_Shape &face) {
    TopLoc_Location location;
    const auto *surface = BRep_Tool::Surface(TopoDS::Face(face), location).get();
    return {surface, location};
}

Surfaces surfaces_of(const Faces &faces) {
    Surfaces surfaces;
    for (int f = 1; f <= faces.Extent(); ++f) {
        auto [surface, location] = surface_of(faces(f));
        surfaces[surface].push_back(location);
    }
    return surfaces;
}

/** Adds the faces of one map that are neither in the other nor in a surface of it: a face that the kernel only cut down or merged keeps
 * the surface it lay in. */
void add_new_faces(const BRep_Builder &builder, TopoDS_Compound &changed, const Faces &faces, const Faces &other) {
    const auto surfaces = surfaces_of(other);
    for (int f = 1; f <= faces.Extent(); ++f) {
        if (other.Contains(faces(f)))
            continue;
        const auto [surface, location] = surface_of(faces(f));
        const auto found = surfaces.find(surface);
        if (found == surfaces.end() || std::ranges::none_of(found->second, [&](const TopLoc_Location &at) { return at.IsEqual(location); }))
            builder.Add(changed, faces(f));
    }
}

} // namespace

Result<Shape> changed_faces(const Shape &before, const Shape &after) {
    return guarded([&]() -> Result<Shape> {
        const auto old = parts(before.content().shape, TopAbs_FACE), faces = parts(after.content().shape, TopAbs_FACE);
        const BRep_Builder builder;
        TopoDS_Compound changed;
        builder.MakeCompound(changed);
        add_new_faces(builder, changed, faces, old);
        add_new_faces(builder, changed, old, faces); // the faces it took away whole, such as the top of a slab that is cut off
        return Shape(std::make_shared<const Shape::Content>(Shape::Content{changed}));
    });
}

} // namespace kernel
