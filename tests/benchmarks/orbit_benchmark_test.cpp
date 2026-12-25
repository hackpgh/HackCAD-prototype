// What the view does on the processor for each frame while the camera moves round a large model (R-APP-024 TC-1, R-APP-912
// C2): choosing the lighter meshes of 2 million triangles for 120 frames, and making the levels when the camera first moves. A
// program of its own, so that nothing else runs beside it. The frame itself needs a graphics device and is measured by
// `HackCAD --measure-orbit` (R-APP-912 TC-M1). Also the steps of a section that is dragged (R-VIEW-006 TC-3). These
// cases have no budget and are only compared with the version before.
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <vector>

#include <gtest/gtest.h>

#include "../core/timing.h"
#include "record.h"
#include "render/ball_mesh.h"
#include "render/cut.h"
#include "render/detail.h"

namespace {

constexpr render::Size FULL_HD{1920, 1080};
constexpr int frames = timing::SLOW_BUILD.empty() ? 120 : 12; // a slow build is for the counts only
constexpr int scenes = timing::SLOW_BUILD.empty() ? 5 : 1;  // of the levels, each new
constexpr int orbits = timing::SLOW_BUILD.empty() ? 21 : 1;

/** A grid of balls of `triangles` triangles in all, new bodies whose levels are not made yet. */
render::Scene grid(std::size_t triangles) { return render::ball_scene(triangles / render::GRID_BALL_TRIANGLES); }

/** The camera of `HackCAD --measure-orbit`: the whole grid in view. */
render::Camera overall(std::size_t triangles) { return render::ball_camera(triangles / render::GRID_BALL_TRIANGLES); }

double since(std::chrono::steady_clock::time_point began) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count();
}

void report(const char *name, std::vector<double> ms) {
    std::sort(ms.begin(), ms.end());
    const auto p95 = ms[std::max<std::size_t>(ms.size() * 95 / 100, 1) - 1];
    std::printf("%s: median %.2f ms, 95th %.2f ms, longest %.2f ms\n", name, ms[ms.size() / 2], p95, ms.back());
    if (!timing::SLOW_BUILD.empty() || timing::SIMULATOR || timing::WEBASSEMBLY)
        return; // no time to judge
    bench::record(name, ms[ms.size() / 2], p95);
}

/** How long the choices of an orbit of `frames` steps of 3° take together, once the levels exist; `orbits` times. */
void orbit(const char *name, std::size_t triangles) {
    const auto scene = grid(triangles);
    auto camera = overall(triangles);
    EXPECT_GT(render::lighten(scene, camera, FULL_HD).lighter, 0u); // makes the levels
    std::vector<double> ms;
    for (int run = 0; run < orbits; ++run) {
        std::size_t most = 0;
        const auto began = std::chrono::steady_clock::now();
        for (int i = 0; i < frames; ++i) {
            camera.orbit({0, 0, 0}, 3, i < frames / 2 ? -0.25 : 0.25);
            most = std::max(most, render::lighten(scene, camera, FULL_HD).triangles);
        }
        ms.push_back(since(began));
        EXPECT_LE(most, render::MOVING_LIMIT);
    }
    report(name, ms);
}

} // namespace

// R-APP-024 TC-1, orbit of 2 million triangles. At 500 000 the choice only counts them, too little to time; their frames are
// measured with a graphics device by `HackCAD --measure-orbit 500000`.
TEST(orbit_benchmark, choices_of_2m) { orbit("orbit_choices_2m", 2000000); }

// The first moving frame of 2 million triangles, in which the levels of all bodies are made
TEST(orbit_benchmark, levels_of_2m) {
    std::vector<double> ms;
    for (int i = 0; i < scenes; ++i) {
        const auto scene = grid(2000000);
        const auto began = std::chrono::steady_clock::now();
        const auto frame = render::lighten(scene, overall(2000000), FULL_HD);
        ms.push_back(since(began));
        EXPECT_GT(frame.lighter, 0u);
    }
    report("orbit_levels_2m", ms);
}

// R-VIEW-006 TC-3: the plane of a section goes from end to end through 500 000 triangles in 150 steps, as 5 s at 30 frames per second.
// Each step makes the cut faces and chooses the meshes; together they have to leave time for the frame.
TEST(orbit_benchmark, section_of_500k) {
    constexpr int steps = timing::SLOW_BUILD.empty() ? 150 : 5;
    auto scene = grid(500000);
    const auto camera = overall(500000);
    render::lighten(scene, camera, FULL_HD); // makes the levels
    const auto bounds = *scene.bounds();
    std::vector<double> ms;
    std::size_t most = 0;
    for (int i = 0; i < steps; ++i) {
        const double at = bounds.low.y + (bounds.high.y - bounds.low.y) * (i + 0.5) / steps;
        const auto began = std::chrono::steady_clock::now();
        scene.set_cut(render::Cut::through({0, at, 0}, {0, -1, 0}));
        const auto *slice = scene.slice();
        render::lighten(scene, camera, FULL_HD);
        ms.push_back(since(began));
        ASSERT_TRUE(slice);
        most = std::max(most, slice->caps.size());
    }
    EXPECT_GT(most, 0u);
    report("section_drag_500k", ms);
}
