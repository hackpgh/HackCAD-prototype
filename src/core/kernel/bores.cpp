#include "core/kernel/bores.h"

#include "core/kernel/inside.h"

#include <BRepAdaptor_Surface.hxx>
#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepTools.hxx>
#include <IntCurvesFace_ShapeIntersector.hxx>
#include <TopoDS.hxx>
#include <gp_Cone.hxx>
#include <gp_Cylinder.hxx>
#include <gp_Lin.hxx>

#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace {

using namespace kernel;

/** How close a place is to a face to count as on it (mm). */
constexpr double NEAR = 1e-6;

Vec3 vec(const gp_XYZ &v) { return {v.X() + 0.0, v.Y() + 0.0, v.Z() + 0.0}; } // adding 0 makes -0 a plain 0

std::optional<HollowWall> wall_of(const TopoDS_Face &face) {
    const BRepAdaptor_Surface form(face);
    const bool cone = form.GetType() == GeomAbs_Cone;
    if (!cone && form.GetType() != GeomAbs_Cylinder)
        return std::nullopt;
    const gp_Ax3 position = cone ? form.Cone().Position() : form.Cylinder().Position();
    // The surface looks away from its axis when its axes are right-handed, and the face looks the other way when it is reversed.
    if ((face.Orientation() == TopAbs_REVERSED) != position.Direct())
        return std::nullopt;
    double u1 = 0, u2 = 0, v1 = 0, v2 = 0;
    BRepTools::UVBounds(face, u1, u2, v1, v2);
    HollowWall wall{.cone = cone, .at = vec(position.Location().XYZ()), .axis = vec(position.Direction().XYZ()), .sweep = u2 - u1};
    if (cone) {
        const double angle = form.Cone().SemiAngle(), radius = form.Cone().RefRadius();
        wall.from = v1 * std::cos(angle);
        wall.to = v2 * std::cos(angle);
        wall.radius = std::abs(radius + v1 * std::sin(angle));
        wall.other = std::abs(radius + v2 * std::sin(angle));
        if (wall.from > wall.to) {
            std::swap(wall.from, wall.to);
            std::swap(wall.radius, wall.other);
        }
    } else {
        wall.from = v1;
        wall.to = v2;
        wall.radius = wall.other = form.Cylinder().Radius();
    }
    return wall;
}

} // namespace

Result<std::vector<HollowWall>> kernel::hollow_walls(const Shape &shape) {
    return guarded([&]() -> Result<std::vector<HollowWall>> {
        const auto faces = parts(shape.content().shape, TopAbs_FACE);
        std::vector<HollowWall> walls;
        for (int f = 1; f <= faces.Extent(); ++f)
            if (auto wall = wall_of(TopoDS::Face(faces(f)))) {
                wall->face = static_cast<std::uint32_t>(f);
                walls.push_back(*wall);
            }
        return walls;
    });
}

Result<std::vector<bool>> kernel::filled(const Shape &shape, const std::vector<Vec3> &points) {
    return guarded([&]() -> Result<std::vector<bool>> {
        BRepClass3d_SolidClassifier where(shape.content().shape);
        std::vector<bool> found;
        for (const auto &point : points) {
            where.Perform({point.x, point.y, point.z}, NEAR);
            found.push_back(where.State() == TopAbs_IN);
        }
        return found;
    });
}

Result<std::vector<bool>> kernel::meets(const Shape &shape, const std::vector<Vec3> &points, const Vec3 &way) {
    return guarded([&]() -> Result<std::vector<bool>> {
        IntCurvesFace_ShapeIntersector ray;
        ray.Load(shape.content().shape, NEAR);
        std::vector<bool> found;
        for (const auto &point : points) {
            ray.Perform(gp_Lin(gp_Pnt(point.x, point.y, point.z), gp_Dir(way.x, way.y, way.z)), NEAR, std::numeric_limits<double>::max());
            found.push_back(ray.IsDone() && ray.NbPnt() > 0);
        }
        return found;
    });
}
