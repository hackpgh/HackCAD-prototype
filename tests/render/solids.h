// Shapes of the kernel as meshes for the view, for tests of features that no command makes yet, such as holes and slots.
#pragma once

#include "core/kernel/kernel.h"
#include "meshes.h"

#include <cstdint>
#include <stdexcept>
#include <string>

namespace solids {

template <typename T> T need(const kernel::Result<T> &result) {
    if (!result)
        throw std::runtime_error(result.failure().reason);
    return *result;
}

// A block with its low corner anywhere.
inline kernel::Shape block(double x, double y, double z, double width, double depth, double height) {
    using kernel::Line;
    const kernel::Profile profile{{Line{{x, y}, {x + width, y}}, Line{{x + width, y}, {x + width, y + depth}},
                                   Line{{x + width, y + depth}, {x, y + depth}}, Line{{x, y + depth}, {x, y}}}, {}, {{0, 0, z}}};
    return need(kernel::extrude(profile, {0, 0, 1}, height));
}

inline kernel::Shape cylinder(double x, double y, double z, double radius, double height) {
    return need(kernel::extrude({{kernel::Circle{{x, y}, radius}}, {}, {{0, 0, z}}}, {0, 0, 1}, height));
}

inline kernel::Shape join(const kernel::Shape &a, const kernel::Shape &b) { return need(kernel::combine(kernel::Boolean::join, a, b)); }
inline kernel::Shape cut(const kernel::Shape &a, const kernel::Shape &b) { return need(kernel::combine(kernel::Boolean::cut, a, b)); }

// As exact as the app shows a body.
inline meshes::Mesh mesh(const kernel::Shape &shape) {
    const auto made = need(kernel::tessellate(shape, 0.05, 12));
    meshes::Mesh mesh;
    const auto add = [](std::vector<float> &to, const kernel::Vec3 &v) {
        for (const double number : {v.x, v.y, v.z})
            to.push_back(static_cast<float>(number));
    };
    for (const auto &point : made.points) {
        add(mesh.positions, point.position);
        add(mesh.normals, point.normal);
    }
    for (const auto &triangle : made.triangles) {
        mesh.triangles.insert(mesh.triangles.end(), triangle.points.begin(), triangle.points.end());
        mesh.faces.push_back(triangle.face);
    }
    for (const auto &line : made.edges) {
        for (const auto &point : line.points)
            add(mesh.lines, point);
        mesh.line_starts.push_back(static_cast<std::uint32_t>(mesh.lines.size() / 3));
        mesh.line_edges.push_back(line.edge);
    }
    return mesh;
}

} // namespace solids
