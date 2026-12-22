/**
 * @file
 * Balls made of triangles, as the core would give their meshes: the built-in scenes of `HackCAD --measure-orbit`
 * (R-APP-912 TC-M1) and of the tests that count triangles. No graphics device and no Qt.
 */
#pragma once

#include "camera.h"
#include "hackcad/hc_api.h"
#include "scene.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

namespace render {

/** A mesh that owns its arrays: one face, no edges. */
struct BallMesh {
    std::vector<float> positions, normals;
    std::vector<std::uint32_t> triangles, faces;
    std::vector<std::uint32_t> line_starts{0};

    hc_mesh view() const {
        return {positions.size() / 3, positions.data(), normals.data(), faces.size(), triangles.data(), faces.data(),
                0, line_starts.data(), nullptr, nullptr};
    }
};

/** A ball of n * 2n quads, 4 n² triangles, round (x, y, z). */
inline BallMesh ball_mesh(double radius, std::uint32_t n, double x = 0, double y = 0, double z = 0) {
    BallMesh mesh;
    const double centre[] = {x, y, z};
    for (std::uint32_t i = 0; i <= n; ++i) {
        for (std::uint32_t k = 0; k <= 2 * n; ++k) {
            const double down = std::numbers::pi * i / n, round = std::numbers::pi * k / n;
            const double normal[] = {std::sin(down) * std::cos(round), std::sin(down) * std::sin(round), std::cos(down)};
            for (int axis = 0; axis < 3; ++axis) {
                mesh.normals.push_back(static_cast<float>(normal[axis]));
                mesh.positions.push_back(static_cast<float>(normal[axis] * radius + centre[axis]));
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

/** How many triangles each ball of ball_grid() has. */
inline constexpr std::size_t GRID_BALL_TRIANGLES = 10000;

/** `count` balls of 10,000 triangles, 8 mm across, 10 mm apart in rows of 20, round the origin on the XY plane. */
inline std::vector<BallMesh> ball_grid(std::size_t count) {
    constexpr std::size_t ROW = 20;
    const std::size_t rows = (count + ROW - 1) / ROW, across = count < ROW ? count : ROW;
    std::vector<BallMesh> balls;
    for (std::size_t i = 0; i < count; ++i) {
        const double x = double(i % ROW) * 10 - double(across - 1) * 5, y = double(i / ROW) * 10 - double(rows - 1) * 5;
        balls.push_back(ball_mesh(4, 50, x, y, 0));
    }
    return balls;
}

/** ball_grid(count) as a scene of new bodies, "ball0", "ball1" and on, whose lighter levels are not made yet. */
inline Scene ball_scene(std::size_t count) {
    Scene scene;
    const auto balls = ball_grid(count);
    for (std::size_t i = 0; i < balls.size(); ++i)
        scene.set("ball" + std::to_string(i), std::make_shared<const Body>(balls[i].view()));
    return scene;
}

/** A camera from above at an angle that has all of ball_grid(count) in a window of 16:9. */
inline Camera ball_camera(std::size_t count) {
    const double width = double(count < 20 ? count : 20) * 10, depth = double((count + 19) / 20) * 10;
    return {{0, 0, 0}, 30, 35, (width * 9 / 16 > depth ? width * 9 / 16 : depth) * 1.2, true};
}

} // namespace render
