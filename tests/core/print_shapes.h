// Shapes for the checks of printing (R-PRT-006, R-PRT-007, R-PRT-008): prisms, boxes and a ball as triangles.
#pragma once

#include "core/kernel/kernel.h"
#include "core/print/orient.h"

#include <cmath>
#include <cstdint>
#include <numbers>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace print_shapes {

inline kernel::Shape made(kernel::Result<kernel::Shape> result) {
    EXPECT_TRUE(result) << result.failure().reason;
    return *result;
}

/** A closed polygon of straight sides. */
inline kernel::Outline polygon(const std::vector<kernel::Point2> &corners) {
    kernel::Outline outline;
    for (std::size_t i = 0; i < corners.size(); ++i)
        outline.push_back(kernel::Line{corners[i], corners[(i + 1) % corners.size()]});
    return outline;
}

/** A profile drawn in the XZ plane (its y is z), extruded `depth` along +Y. */
inline kernel::Shape side_prism(const std::vector<kernel::Point2> &corners, double depth) {
    const kernel::Plane plane{.origin = {0, 0, 0}, .x_axis = {1, 0, 0}, .normal = {0, -1, 0}};
    return made(kernel::extrude({.outer = polygon(corners), .holes = {}, .plane = plane}, {0, 1, 0}, depth));
}

/** A box with its low corner at (x, y, z). */
inline kernel::Shape box_at(double x, double y, double z, double width, double depth, double height) {
    const kernel::Plane plane{.origin = {x, y, z}, .x_axis = {1, 0, 0}, .normal = {0, 0, 1}};
    return made(kernel::extrude({.outer = polygon({{0, 0}, {width, 0}, {width, depth}, {0, depth}}), .holes = {}, .plane = plane}, {0, 0, 1}, height));
}

inline kernel::Shape joined(const std::vector<kernel::Shape> &shapes) {
    auto result = shapes.front();
    for (std::size_t i = 1; i < shapes.size(); ++i)
        result = made(kernel::combine(kernel::Boolean::join, result, shapes[i]));
    return result;
}

inline core::print::Solid solid(const kernel::Shape &shape) {
    const auto mesh = kernel::tessellate(shape, 0.05, 12);
    EXPECT_TRUE(mesh) << mesh.failure().reason;
    return core::print::solid_of(*mesh);
}

/** A ball of triangles, as a file would have it: one curved face. */
inline kernel::Mesh ball(double radius, int rings, int segments) {
    kernel::Mesh mesh;
    const auto point = [&](double polar, double around) {
        return kernel::Vec3{radius * std::sin(polar) * std::cos(around), radius * std::sin(polar) * std::sin(around), radius * std::cos(polar)};
    };
    mesh.points.push_back({point(0, 0), {0, 0, 1}});
    for (int ring = 1; ring < rings; ++ring)
        for (int s = 0; s < segments; ++s)
            mesh.points.push_back({point(std::numbers::pi * ring / rings, 2 * std::numbers::pi * s / segments), {}});
    mesh.points.push_back({point(std::numbers::pi, 0), {0, 0, -1}});
    const auto at = [&](int ring, int s) { return static_cast<std::uint32_t>(1 + (ring - 1) * segments + (s % segments)); };
    const auto last = static_cast<std::uint32_t>(mesh.points.size() - 1);
    for (int s = 0; s < segments; ++s) {
        mesh.triangles.push_back({{0, at(1, s), at(1, s + 1)}, 1});
        for (int ring = 1; ring + 1 < rings; ++ring) {
            mesh.triangles.push_back({{at(ring, s), at(ring + 1, s), at(ring + 1, s + 1)}, 1});
            mesh.triangles.push_back({{at(ring, s), at(ring + 1, s + 1), at(ring, s + 1)}, 1});
        }
        mesh.triangles.push_back({{at(rings - 1, s), last, at(rings - 1, s + 1)}, 1});
    }
    return mesh;
}

} // namespace print_shapes
