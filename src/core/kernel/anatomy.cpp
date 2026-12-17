#include "core/kernel/anatomy.h"

#include "core/kernel/inside.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <BRepBndLib.hxx>
#include <BRepGProp.hxx>
#include <BRepGProp_Face.hxx>
#include <BRepTools.hxx>
#include <BRep_Tool.hxx>
#include <Bnd_Box.hxx>
#include <GProp_GProps.hxx>
#include <TopExp.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using kernel::Form;

constexpr std::array<std::pair<Form, std::string_view>, 11> FORMS{{{Form::flat, "flat"},
                                                                   {Form::cylinder, "cylinder"},
                                                                   {Form::cone, "cone"},
                                                                   {Form::sphere, "sphere"},
                                                                   {Form::torus, "torus"},
                                                                   {Form::surface, "surface"},
                                                                   {Form::line, "line"},
                                                                   {Form::circle, "circle"},
                                                                   {Form::ellipse, "ellipse"},
                                                                   {Form::curve, "curve"},
                                                                   {Form::point, "point"}}};

/** Adding 0 makes -0 a plain 0. */
kernel::Vec3 vec(const gp_XYZ &v) { return {v.X() + 0.0, v.Y() + 0.0, v.Z() + 0.0}; }

TopAbs_ShapeEnum kind_of(kernel::Part part) {
    return part == kernel::Part::face ? TopAbs_FACE : part == kernel::Part::edge ? TopAbs_EDGE : TopAbs_VERTEX;
}

kernel::Looks face_looks(const TopoDS_Face &face) {
    kernel::Looks is;
    GProp_GProps surface;
    BRepGProp::SurfaceProperties(face, surface);
    is.size = surface.Mass();
    is.centre = vec(surface.CentreOfMass().XYZ());
    const BRepAdaptor_Surface form(face);
    switch (form.GetType()) {
    case GeomAbs_Plane: {
        is.form = Form::flat;
        is.one_way = true;
        double u1 = 0, u2 = 0, v1 = 0, v2 = 0;
        BRepTools::UVBounds(face, u1, u2, v1, v2);
        gp_Pnt place;
        gp_Vec normal;
        BRepGProp_Face(face).Normal((u1 + u2) / 2, (v1 + v2) / 2, place, normal);
        if (normal.Magnitude() > 1e-12)
            is.direction = vec(normal.Normalized().XYZ());
        break;
    }
    case GeomAbs_Cylinder:
        is.form = Form::cylinder;
        is.direction = vec(form.Cylinder().Axis().Direction().XYZ());
        break;
    case GeomAbs_Cone:
        is.form = Form::cone;
        is.direction = vec(form.Cone().Axis().Direction().XYZ());
        break;
    case GeomAbs_Torus:
        is.form = Form::torus;
        is.direction = vec(form.Torus().Axis().Direction().XYZ());
        break;
    case GeomAbs_Sphere: is.form = Form::sphere; break;
    default: is.form = Form::surface; break;
    }
    return is;
}

kernel::Looks edge_looks(const TopoDS_Edge &edge) {
    kernel::Looks is;
    is.form = Form::curve;
    if (BRep_Tool::Degenerated(edge)) {
        is.centre = vec(BRep_Tool::Pnt(TopExp::FirstVertex(edge)).XYZ());
        return is;
    }
    GProp_GProps line;
    BRepGProp::LinearProperties(edge, line);
    is.size = line.Mass();
    is.centre = vec(line.CentreOfMass().XYZ());
    const BRepAdaptor_Curve form(edge);
    if (form.GetType() == GeomAbs_Line) {
        is.form = Form::line;
        is.direction = vec(form.Line().Direction().XYZ());
    } else if (form.GetType() == GeomAbs_Circle) {
        is.form = Form::circle;
        is.direction = vec(form.Circle().Axis().Direction().XYZ());
    } else if (form.GetType() == GeomAbs_Ellipse) {
        is.form = Form::ellipse;
        is.direction = vec(form.Ellipse().Axis().Direction().XYZ());
    }
    return is;
}

} // namespace

std::string_view kernel::name(Form form) {
    return std::find_if(FORMS.begin(), FORMS.end(), [&](const auto &one) { return one.first == form; })->second;
}

std::optional<kernel::Form> kernel::form_named(std::string_view name) {
    const auto found = std::find_if(FORMS.begin(), FORMS.end(), [&](const auto &one) { return one.second == name; });
    return found == FORMS.end() ? std::nullopt : std::optional(found->first);
}

kernel::Result<kernel::Anatomy> kernel::anatomy(const Shape &shape) {
    return guarded([&]() -> Result<Anatomy> {
        const auto &solid = shape.content().shape;
        const auto faces = parts(solid, TopAbs_FACE), edges = parts(solid, TopAbs_EDGE), corners = parts(solid, TopAbs_VERTEX);
        Anatomy all;
        all.faces.resize(static_cast<std::size_t>(faces.Extent()));
        all.edges.resize(static_cast<std::size_t>(edges.Extent()));
        all.corners.resize(static_cast<std::size_t>(corners.Extent()));
        for (int f = 1; f <= faces.Extent(); ++f) {
            const auto number = static_cast<std::uint32_t>(f);
            for (TopExp_Explorer walk(faces(f), TopAbs_EDGE); walk.More(); walk.Next()) {
                const auto e = static_cast<std::uint32_t>(edges.FindIndex(walk.Current()));
                all.faces[number - 1].push_back(e);
                auto &edge = all.edges[e - 1];
                (edge.first == 0 ? edge.first : edge.second) = number; // a seam is passed twice, and gets its face twice
            }
            for (const auto &corner : parts(faces(f), TopAbs_VERTEX))
                all.corners[static_cast<std::size_t>(corners.FindIndex(corner)) - 1].push_back(number);
        }
        for (auto &list : all.faces) {
            std::sort(list.begin(), list.end());
            list.erase(std::unique(list.begin(), list.end()), list.end());
        }
        for (int e = 1; e <= edges.Extent(); ++e) {
            const TopoDS_Edge &edge = TopoDS::Edge(edges(e));
            auto &is = all.edges[static_cast<std::size_t>(e) - 1];
            TopoDS_Vertex from, to;
            TopExp::Vertices(edge, from, to);
            is.from = from.IsNull() ? 0 : static_cast<std::uint32_t>(corners.FindIndex(from));
            is.to = to.IsNull() ? 0 : static_cast<std::uint32_t>(corners.FindIndex(to));
            is.tip = BRep_Tool::Degenerated(edge);
        }
        return all;
    });
}

kernel::Result<std::vector<kernel::Looks>> kernel::looks(const Shape &shape, Part part, const std::vector<std::uint32_t> &numbers) {
    return guarded([&]() -> Result<std::vector<Looks>> {
        const auto all = parts(shape.content().shape, kind_of(part));
        std::vector<Looks> result;
        result.reserve(numbers.size());
        for (const auto number : numbers) {
            if (number < 1 || number > static_cast<std::uint32_t>(all.Extent()))
                return Failure{Error::bad_input, "The shape has no part " + std::to_string(number) + "."};
            const auto &found = all(static_cast<int>(number));
            if (part == Part::face)
                result.push_back(face_looks(TopoDS::Face(found)));
            else if (part == Part::edge)
                result.push_back(edge_looks(TopoDS::Edge(found)));
            else
                result.push_back({Form::point, vec(BRep_Tool::Pnt(TopoDS::Vertex(found)).XYZ()), {}, false, 0});
        }
        return result;
    });
}

kernel::Result<double> kernel::diagonal(const Shape &shape) {
    return guarded([&]() -> Result<double> {
        Bnd_Box box;
        BRepBndLib::AddOptimal(shape.content().shape, box, false, false);
        box.SetGap(0);
        return std::sqrt(box.SquareExtent());
    });
}
