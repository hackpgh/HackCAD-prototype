#include "core/assembly/scene.h"

#include "core/bodies.h"
#include "core/print/process.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace assembly {

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 add(const Vec3 &a, const Vec3 &b, double by) { return {a.x + b.x * by, a.y + b.y * by, a.z + b.z * by}; }
Vec3 cross(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

Vec3 unit(const Vec3 &a) {
    const double length = std::sqrt(dot(a, a));
    return length < 1e-12 ? a : add({}, a, 1 / length);
}

std::array<Vec3, 2> beside(const Vec3 &n) {
    const auto u = unit(cross(std::abs(n.z) < 0.9 ? Vec3{0, 0, 1} : Vec3{1, 0, 0}, n));
    return {u, cross(n, u)};
}

Box moved(const Box &box, const Vec3 &by) { return {add(box.low, by), add(box.high, by)}; }

Box around(const Box &a, const Box &b) {
    return {{std::min(a.low.x, b.low.x), std::min(a.low.y, b.low.y), std::min(a.low.z, b.low.z)},
            {std::max(a.high.x, b.high.x), std::max(a.high.y, b.high.y), std::max(a.high.z, b.high.z)}};
}

Box box_around(const std::vector<Vec3> &points) {
    constexpr double MOST = std::numeric_limits<double>::max();
    Box box{{MOST, MOST, MOST}, {-MOST, -MOST, -MOST}};
    for (const auto &point : points)
        box = around(box, {point, point});
    return box;
}

Vec3 middle(const Box &box) { return add({}, add(box.low, box.high), 0.5); }

bool share(const Box &a, const Box &b, double room) {
    return std::min(a.high.x, b.high.x) - std::max(a.low.x, b.low.x) > room && std::min(a.high.y, b.high.y) - std::max(a.low.y, b.low.y) > room &&
           std::min(a.high.z, b.high.z) - std::max(a.low.z, b.low.z) > room;
}

std::array<double, 2> extent(const kernel::Mesh &mesh, const Vec3 &way) {
    double low = std::numeric_limits<double>::max(), high = std::numeric_limits<double>::lowest();
    for (const auto &point : mesh.points) {
        const double at = dot(point.position, way);
        low = std::min(low, at);
        high = std::max(high, at);
    }
    return {low, high};
}

std::array<double, 2> extent(const Box &box, const Vec3 &way) {
    const auto half = add(box.high, middle(box), -1);
    const double at = dot(middle(box), way), reach = std::abs(half.x * way.x) + std::abs(half.y * way.y) + std::abs(half.z * way.z);
    return {at - reach, at + reach};
}

const Item *Scene::item(std::string_view id) const {
    const auto found = std::ranges::find(items, id, &Item::id);
    return found == items.end() ? nullptr : &*found;
}

Standing standing_of(const eval::BodyReport &report) {
    // A part whose joint cannot be made stands as it was before that joint.
    Standing now{.solid = report.solid ? report.solid : report.steps.empty() ? nullptr : report.steps.back().solid, .mesh = report.solid ? report.mesh : nullptr};
    if (now.solid && !now.mesh)
        if (const auto made = eval::triangles_of(*now.solid, eval::SCREEN_CHORD, eval::SCREEN_ANGLE))
            now.mesh = *made;
    return now;
}

std::string joint_that_owns(const eval::Body &body) {
    const auto &first = body.steps.front();
    return first.type == joints::TYPE ? first.id : std::string();
}

std::optional<Scene> scene_of(const core::Model &model, const std::function<bool()> &stop) {
    Scene scene{.plan = eval::plan_of(model), .items = {}, .joints = {}};
    const auto results = eval::evaluate(scene.plan, {.cache = eval::shared_cache(), .meshes = true, .steps = true});
    if (!results || stop())
        return std::nullopt;
    for (const auto &body : core::print::bodies_for(model, core::print::Output::checks)) {
        const auto *report = results->body(body.id);
        if (!report)
            continue;
        auto [solid, mesh] = standing_of(*report);
        if (!solid || !mesh || mesh->points.empty())
            continue;
        const auto x = extent(*mesh, {1, 0, 0}), y = extent(*mesh, {0, 1, 0}), z = extent(*mesh, {0, 0, 1});
        scene.items.push_back({.id = body.id,
                               .name = core::body_name(model, body.id, body.name, body.part),
                               .process = core::print::process_of(model, scene.plan, body),
                               .owner = joint_that_owns(body),
                               .solid = solid,
                               .mesh = std::move(mesh),
                               .box = {{x[0], y[0], z[0]}, {x[1], y[1], z[1]}}});
        if (stop())
            return std::nullopt;
    }
    scene.joints = joints::worked(model);
    // They come part by part; the numbers in their IDs tell in which order they were made.
    std::ranges::stable_sort(scene.joints, [](const auto &a, const auto &b) { return a.id.size() != b.id.size() ? a.id.size() < b.id.size() : a.id < b.id; });
    return scene;
}

std::optional<features::joint::Contact> facing(const Scene &scene, const joints::Worked &joint, core::Units units) {
    const auto *first = scene.item(joint.first), *second = scene.item(joint.second);
    if (!first || !second)
        return std::nullopt;
    const auto found = features::joint::contact(first->solid->shape, second->solid->shape, units, REACH);
    return found ? std::optional(*found) : std::nullopt;
}

} // namespace assembly
