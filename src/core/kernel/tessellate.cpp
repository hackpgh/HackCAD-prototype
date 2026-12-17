/**
 * @file
 * From a solid to triangles and lines.
 */
#include "core/kernel/inside.h"

#include <BRepBuilderAPI_Copy.hxx>
#include <BRepGProp_Face.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRep_Tool.hxx>
#include <Poly_PolygonOnTriangulation.hxx>
#include <Poly_Triangulation.hxx>
#include <Precision.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>

#include <array>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <utility>
#include <vector>

namespace kernel {
namespace {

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

} // namespace

Result<Mesh> tessellate(const Shape &shape, double chord, double angle) {
    if (!usable(chord) || chord < 0.0001 || !(angle >= 1 && angle <= 90))
        return Failure{Error::bad_input,
                       "A mesh needs a tolerance of at least 0.0001 mm and an angle of 1 to 90 degrees."};

    return guarded([&]() -> Result<Mesh> {
        // The kernel keeps a mesh inside the shape. A copy keeps ours unchanged, also for other threads.
        const TopoDS_Shape &original = shape.content().shape;
        BRepBuilderAPI_Copy copy(original, true, false);

        IMeshTools_Parameters settings;
        settings.Deflection = settings.DeflectionInterior = chord;
        settings.Angle = settings.AngleInterior = angle * std::numbers::pi / 180;
        settings.MinSize = Precision::Confusion(); // by default a tenth of the chord, too coarse for a pin hole
        BRepMesh_IncrementalMesh(copy.Shape(), settings);

        Mesh mesh;
        const auto edges = parts(original, TopAbs_EDGE);
        std::vector<bool> drawn(static_cast<std::size_t>(edges.Extent()) + 1);
        const auto faces = parts(original, TopAbs_FACE);
        for (int f = 1; f <= faces.Extent(); ++f) {
            // The copy knows its faces, but not which side of them is outside.
            const TopoDS_Face face = TopoDS::Face(copy.ModifiedShape(faces(f)).Oriented(faces(f).Orientation()));
            TopLoc_Location location;
            const auto net = BRep_Tool::Triangulation(face, location);
            if (net.IsNull())
                return Failure{Error::kernel_failure, "The geometry kernel could not make triangles for a face."};
            const gp_Trsf place = location.Transformation();
            add_face(mesh, face, *net, place, static_cast<std::uint32_t>(f));

            for (TopExp_Explorer it(faces(f), TopAbs_EDGE); it.More(); it.Next()) {
                const int number = edges.FindIndex(it.Current());
                const TopoDS_Edge edge = TopoDS::Edge(copy.ModifiedShape(it.Current()));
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
    });
}

} // namespace kernel
