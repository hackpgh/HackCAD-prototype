// Meshes for tests of the view, as hc_fetch_mesh() would give them, for shapes that no command makes yet.
#pragma once

#include "hackcad/hc_api.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

namespace meshes {

// A mesh that owns its arrays.
struct Mesh {
    std::vector<float> positions, normals, lines;
    std::vector<std::uint32_t> triangles, faces, line_starts{0}, line_edges;

    hc_mesh view() const {
        return {positions.size() / 3, positions.data(), normals.data(), faces.size(), triangles.data(), faces.data(),
                line_edges.size(), line_starts.data(), line_edges.data(), lines.data()};
    }
};

// A block that stands on the XY plane, with its four upright edges rounded by a radius; 0 makes a plain box.
// Faces: 1 bottom, 2 top, then the sides going round from the front (-Y), every flat one followed by its round one.
// Edges: 1 to n bottom outline, n + 1 to 2n top outline, then the upright ones; n is 4, or 8 with a radius.
inline Mesh block(double x, double y, double z, double width, double depth, double height, double radius = 0, int steps = 8) {
    struct Side {
        std::vector<double> xs, ys, nxs, nys;
    };
    std::vector<Side> sides;
    const double cx[] = {x + width - radius, x + width - radius, x + radius, x + radius};
    const double cy[] = {y + radius, y + depth - radius, y + depth - radius, y + radius};
    for (int i = 0; i < 4; ++i) {
        const double angle = (i - 1) * std::numbers::pi / 2, c = std::round(std::cos(angle)), s = std::round(std::sin(angle));
        const int before = (i + 3) % 4;
        // Offset by the radius in the direction the side faces.
        sides.push_back({{cx[before] + radius * c, cx[i] + radius * c}, {cy[before] + radius * s, cy[i] + radius * s}, {c, c}, {s, s}});
        if (radius == 0)
            continue;
        Side arc;
        for (int k = 0; k <= steps; ++k) {
            const double a = angle + std::numbers::pi / 2 * k / steps;
            // The same numbers at both ends as the flat sides have.
            const double nx = k == 0 ? c : k == steps ? -s : std::cos(a), ny = k == 0 ? s : k == steps ? c : std::sin(a);
            arc.xs.push_back(cx[i] + radius * nx);
            arc.ys.push_back(cy[i] + radius * ny);
            arc.nxs.push_back(nx);
            arc.nys.push_back(ny);
        }
        sides.push_back(arc);
    }

    Mesh mesh;
    const auto point = [&](double px, double py, double pz, double nx, double ny, double nz) {
        for (const double v : {px, py, pz})
            mesh.positions.push_back(static_cast<float>(v));
        for (const double v : {nx, ny, nz})
            mesh.normals.push_back(static_cast<float>(v));
        return static_cast<std::uint32_t>(mesh.positions.size() / 3 - 1);
    };
    const auto triangle = [&](std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t face) {
        for (const auto i : {a, b, c})
            mesh.triangles.push_back(i);
        mesh.faces.push_back(face);
    };
    for (const bool top : {false, true}) {
        std::vector<std::uint32_t> ring;
        for (const auto &side : sides)
            for (std::size_t k = 0; k + 1 < side.xs.size(); ++k)
                ring.push_back(point(side.xs[k], side.ys[k], top ? z + height : z, 0, 0, top ? 1 : -1));
        for (std::size_t k = 1; k + 1 < ring.size(); ++k)
            triangle(ring[0], ring[top ? k : k + 1], ring[top ? k + 1 : k], top ? 2 : 1);
    }
    std::uint32_t face = 3;
    for (const auto &side : sides) {
        std::uint32_t low = 0, high = 0;
        for (std::size_t k = 0; k < side.xs.size(); ++k) {
            const auto next_low = point(side.xs[k], side.ys[k], z, side.nxs[k], side.nys[k], 0);
            const auto next_high = point(side.xs[k], side.ys[k], z + height, side.nxs[k], side.nys[k], 0);
            if (k > 0) {
                triangle(low, next_low, next_high, face);
                triangle(low, next_high, high, face);
            }
            low = next_low;
            high = next_high;
        }
        ++face;
    }
    std::uint32_t edge = 1;
    const auto line_point = [&](double px, double py, double pz) {
        for (const double v : {px, py, pz})
            mesh.lines.push_back(static_cast<float>(v));
    };
    const auto end_line = [&] {
        mesh.line_starts.push_back(static_cast<std::uint32_t>(mesh.lines.size() / 3));
        mesh.line_edges.push_back(edge++);
    };
    for (const double level : {z, z + height}) {
        for (const auto &side : sides) {
            for (std::size_t k = 0; k < side.xs.size(); ++k)
                line_point(side.xs[k], side.ys[k], level);
            end_line();
        }
    }
    for (const auto &side : sides) {
        line_point(side.xs[0], side.ys[0], z);
        line_point(side.xs[0], side.ys[0], z + height);
        end_line();
    }
    return mesh;
}

// A ball of n * 2n quads, for measuring with many triangles. One face without edges.
inline Mesh ball(double radius, std::uint32_t n) {
    Mesh mesh;
    for (std::uint32_t i = 0; i <= n; ++i) {
        for (std::uint32_t k = 0; k <= 2 * n; ++k) {
            const double down = std::numbers::pi * i / n, round = std::numbers::pi * k / n;
            const double normal[] = {std::sin(down) * std::cos(round), std::sin(down) * std::sin(round), std::cos(down)};
            for (const double v : normal) {
                mesh.normals.push_back(static_cast<float>(v));
                mesh.positions.push_back(static_cast<float>(v * radius));
            }
            if (i == n || k == 2 * n)
                continue;
            const std::uint32_t a = i * (2 * n + 1) + k, b = a + 2 * n + 1;
            for (const auto corner : {a, b, b + 1, a, b + 1, a + 1})
                mesh.triangles.push_back(corner);
            mesh.faces.insert(mesh.faces.end(), 2, 1);
        }
    }
    return mesh;
}

} // namespace meshes
