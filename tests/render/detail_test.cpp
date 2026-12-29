// Lighter meshes while the camera moves (R-APP-912 C2, C4; R-APP-024 C3).
#include "ball_mesh.h"
#include "detail.h"
#include "meshes.h"
#include "scene.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <numbers>
#include <set>
#include <string>
#include <vector>

using render::Body;
using render::Camera;
using render::Scene;
using render::Size;
using render::Vec3;

namespace {

constexpr Size FULL_HD{1920, 1080};

std::shared_ptr<const Body> ball_at(double radius, std::uint32_t n, const Vec3 &at) {
    return std::make_shared<const Body>(meshes::ball(radius, n, at.x, at.y, at.z).view());
}

Vec3 at(const Body::Vertex &v) { return {v.position[0], v.position[1], v.position[2]}; }

// R-APP-912 TC-1's 2 million triangles.
Scene two_million() { return render::ball_scene(200); }

// The bodies of which some point is on the screen, in front of the eye.
std::set<std::string> in_view(const Scene &scene, const Camera &camera, const Size &size) {
    std::set<std::string> seen;
    for (const auto &[id, body] : scene.bodies()) {
        for (const auto &v : body->vertices) {
            const auto p = camera.project(at(v), size);
            if ((!camera.perspective || p.depth > 0) && p.at.x >= 0 && p.at.x <= size.width && p.at.y >= 0 && p.at.y <= size.height) {
                seen.insert(id);
                break;
            }
        }
    }
    return seen;
}

} // namespace

TEST(Detail, LighterMeshesKeepTheNumbersOfFacesAndEdges) {
    const auto mesh = meshes::block(0, 0, 0, 40, 30, 20, 5, 16);
    const Body full(mesh.view());
    ASSERT_FALSE(full.levels().empty());
    for (const auto &level : full.levels()) {
        const Body &light = *level.body;
        EXPECT_EQ(light.faces.size(), full.faces.size());
        EXPECT_EQ(light.edges.size(), full.edges.size());
        EXPECT_EQ(light.face_edges, full.face_edges);
        EXPECT_EQ(light.corners.size(), full.corners.size());
        EXPECT_LE(light.triangles.size(), full.triangles.size());
        EXPECT_LE(light.segments.size(), full.segments.size());
        for (const auto &face : light.faces)
            EXPECT_LE(face.first + face.count, light.triangles.size());
        for (const auto &edge : light.edges)
            EXPECT_LE(edge.first + edge.count, light.segments.size());
    }
}

TEST(Detail, EachLevelIsLighterAndAsFarFromTheFullMeshAsItSays) {
    constexpr double RADIUS = 10;
    const auto full = ball_at(RADIUS, 50, {});
    const auto &levels = full->levels();
    ASSERT_GE(levels.size(), 3U);
    std::size_t before = full->triangles.size();
    double error = 0;
    // The full mesh is itself inside the ball by up to the sag of its triangles.
    const double sag = RADIUS * (1 - std::cos(std::numbers::pi / 50));
    for (const auto &level : levels) {
        EXPECT_LT(level.body->triangles.size(), before);
        EXPECT_GE(level.error, error);
        before = level.body->triangles.size();
        error = level.error;
        // Every corner, every middle of a side and every middle of a triangle is within the error of the ball's surface.
        const auto &v = level.body->vertices;
        const auto &t = level.body->triangles;
        for (std::size_t i = 0; i < t.size(); i += 3) {
            const Vec3 a = at(v[t[i]]), b = at(v[t[i + 1]]), c = at(v[t[i + 2]]);
            for (const Vec3 &p : {a, (a + b) * 0.5, (b + c) * 0.5, (a + c) * 0.5, (a + b + c) * (1.0 / 3)})
                ASSERT_LE(std::abs(render::length(p) - RADIUS), level.error + sag) << "level error " << level.error;
        }
    }
}

TEST(Detail, NothingChangesWhileTheFullMeshesAreWithinTheLimit) {
    Scene scene;
    scene.set("a", ball_at(10, 50, {}));
    scene.set("b", ball_at(10, 50, {30, 0, 0}));
    Camera camera;
    camera.height = 100;
    const auto shown = render::lighten(scene, camera, FULL_HD);
    EXPECT_EQ(shown.triangles, 20000U);
    EXPECT_EQ(shown.lighter, 0U);
    ASSERT_EQ(shown.scene.bodies().size(), 2U);
    EXPECT_EQ(shown.scene.find("a"), scene.find("a"));
}

TEST(Detail, LighterMeshesAreUsedOnlyWhereTheirOutlineIsWithinAPixel) {
    const Scene scene = two_million();
    Camera camera;
    camera.centre = {0, 0, 0};
    camera.height = 400;
    const auto shown = render::lighten(scene, camera, FULL_HD);
    EXPECT_LE(shown.triangles, render::MOVING_LIMIT);
    EXPECT_GT(shown.lighter, 0U);
    EXPECT_LE(shown.worst, render::OUTLINE_PIXELS);
    for (const auto &[id, body] : shown.scene.bodies()) {
        const auto &full = *scene.bodies().at(id).body;
        if (body.body.get() == &full)
            continue;
        const auto level = std::ranges::find_if(full.levels(), [&](const auto &l) { return l.body == body.body; });
        ASSERT_NE(level, full.levels().end());
        // A pixel is smallest at the point of the body nearest to the eye.
        double smallest = 1e9;
        for (const auto &v : full.vertices)
            smallest = std::min(smallest, camera.pixel(at(v), FULL_HD));
        EXPECT_LE(level->error / smallest, 1.0) << id;
    }
}

// R-APP-912 TC-1: 2 million triangles, orbited for 120 frames; never more than 500,000 drawn, and every body in view drawn.
TEST(Detail, TwoMillionTrianglesOrbitedStayWithinTheLimit) {
    const Scene scene = two_million();
    Camera camera;
    camera.centre = {0, 0, 0};
    camera.height = 120;
    for (int frame = 0; frame < 120; ++frame) {
        camera.orbit({0, 0, 0}, 3, frame < 60 ? -0.25 : 0.25);
        const auto shown = render::lighten(scene, camera, FULL_HD);
        std::size_t counted = 0;
        for (const auto &[id, body] : shown.scene.bodies())
            counted += body->triangles.size() / 3;
        ASSERT_EQ(counted, shown.triangles);
        ASSERT_LE(shown.triangles, render::MOVING_LIMIT) << "frame " << frame;
        EXPECT_LE(shown.worst, 1.0) << "frame " << frame; // C4 holds here too, though the limit comes first
        for (const auto &id : in_view(scene, camera, FULL_HD))
            ASSERT_NE(shown.scene.find(id), nullptr) << id << " is in view in frame " << frame;
    }
}

TEST(Detail, BodiesOutOfViewAreLeftOutWhenTheLimitIsReached) {
    const Scene scene = two_million();
    Camera camera;
    camera.centre = {-95, -45, 0}; // one corner of the grid, from above
    camera.height = 20;
    camera.azimuth = 0;
    camera.elevation = 90;
    const auto shown = render::lighten(scene, camera, FULL_HD);
    EXPECT_LT(shown.scene.bodies().size(), 20U);
    EXPECT_NE(shown.scene.find("ball0"), nullptr);
}
