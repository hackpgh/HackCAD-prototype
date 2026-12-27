/**
 * @file
 * The parts of a project as they stand after all steps, with their triangles, and the joints between them: what the test fit and the
 * build order look at. Only this module uses it.
 */
#pragma once

#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/joints/joints.h"
#include "core/kernel/kernel.h"
#include "core/model.h"

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace assembly {

using kernel::Vec3;

double dot(const Vec3 &a, const Vec3 &b);
/** a + b · by */
Vec3 add(const Vec3 &a, const Vec3 &b, double by = 1);
Vec3 cross(const Vec3 &a, const Vec3 &b);
/** Of length 1; as it is when it has none. */
Vec3 unit(const Vec3 &a);
/** Two directions that make a right-handed frame with one of length 1. */
std::array<Vec3, 2> beside(const Vec3 &n);

/** A box along the axes. */
struct Box {
    Vec3 low, high;
};
Box moved(const Box &box, const Vec3 &by);
/** Whether two boxes share more than `room` along every axis; below 0 those that are apart by less than it count too. */
bool share(const Box &a, const Box &b, double room);

/** The lowest and highest place of the points of a mesh along a direction. */
std::array<double, 2> extent(const kernel::Mesh &mesh, const Vec3 &way);

/** A part as it stands: after the last step that could be made. */
struct Item {
    std::string id, name;
    std::string process; ///< As core/print/process.h names it.
    std::string owner;   ///< Of the screws of a pocket-hole joint: that joint.
    std::shared_ptr<const eval::Solid> solid;
    std::shared_ptr<const kernel::Mesh> mesh;
    Box box;
};

struct Scene {
    eval::Plan plan;
    std::vector<Item> items; ///< Those that are shown and have a shape, in history order.
    std::vector<joints::Worked> joints; ///< In the order they were made.

    const Item *item(std::string_view id) const;
};

/** Looks at a model; nothing when it was stopped. */
std::optional<Scene> scene_of(const core::Model &model, const std::function<bool()> &stop);

/** How far apart two parts of a joint may be to be told as one gap between two faces: more is a part that lies elsewhere. */
inline constexpr double REACH = 2 * features::joint::INCH;
/** Where the parts of a joint that cannot be made face each other; nothing when they do not. */
std::optional<features::joint::Contact> facing(const Scene &scene, const joints::Worked &joint, core::Units units);

} // namespace assembly
