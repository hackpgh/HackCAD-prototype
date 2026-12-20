/**
 * @file
 * The steps of revolve, sweep and loft (R-FEAT-005 to R-FEAT-007).
 */
#include "core/eval/model_shapes.h"

#include "core/eval/model_steps.h"
#include "core/features/extrude.h"
#include "core/naming/names.h"

#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace eval::model_shapes {

using kernel::Error;
using kernel::Failure;
using model_steps::numbers_of;
using model_steps::reference;
using model_steps::value;

namespace {

/** The plane of a sketch whose place references keep under a prefix. */
kernel::Result<kernel::Plane> plane_at(const Inputs &inputs, const std::string &prefix) {
    if (prefix.empty())
        return model_steps::plane_of(inputs);
    Step step = inputs.step;
    for (const char *key : {"plane", "sketchFace", "sketchBody", "sketchAt", "sketchAfter"}) {
        step.references.erase(key);
        if (const auto found = inputs.step.references.find(prefix + key); found != inputs.step.references.end())
            step.references[key] = found->second;
    }
    return model_steps::plane_of({.step = step,
                                  .body = inputs.body,
                                  .others = inputs.others,
                                  .picks = {},
                                  .names = nullptr,
                                  .repeated = {},
                                  .left = inputs.left});
}

/** A point of a sketch in space. */
kernel::Vec3 in_space(const kernel::Plane &plane, double x, double y) {
    const auto &u = plane.x_axis, &n = plane.normal;
    const kernel::Vec3 v{n.y * u.z - n.z * u.y, n.z * u.x - n.x * u.z, n.x * u.y - n.y * u.x};
    return {plane.origin.x + x * u.x + y * v.x, plane.origin.y + x * u.y + y * v.y, plane.origin.z + x * u.z + y * v.z};
}

/** Several regions made one by one, named and joined. */
template <typename Make>
kernel::Result<features::Named> joined(const std::vector<features::Region> &regions, const std::string &step, const Make &make) {
    std::optional<features::Named> all;
    for (const auto &region : regions) {
        const auto made = make(region.profile);
        if (!made)
            return made.failure();
        features::Named one{made->shape, features::names(*made, step, region.name, region.pieces)};
        if (!all) {
            all = std::move(one);
            continue;
        }
        const auto both = kernel::combine_traced(kernel::Boolean::join, all->shape, one.shape);
        if (!both)
            return both.failure();
        all = features::Named{both->shape, naming::follow(both->faces, {&all->faces, &one.faces})};
    }
    if (!all)
        return Failure{Error::bad_input, "It has no region."};
    return *all;
}

/** The regions of the step on the plane of its sketch. */
kernel::Result<std::vector<features::Region>> regions_of(const Inputs &inputs, const std::string &name, const std::string &prefix) {
    const auto plane = plane_at(inputs, prefix);
    if (!plane)
        return plane.failure();
    auto regions = model_steps::regions_from(reference(inputs.step, name), *plane);
    if (regions.empty())
        return Failure{Error::bad_input, "It has no region."};
    return regions;
}

} // namespace

kernel::Result<kernel::Path> path_of(const Inputs &inputs, const std::string &name) {
    const auto plane = plane_at(inputs, name + ".");
    if (!plane)
        return plane.failure();
    auto path = path_on(reference(inputs.step, name), *plane);
    if (path.empty())
        return Failure{Error::bad_input, "It has no path."};
    return path;
}

kernel::Path path_on(const std::string &text, const kernel::Plane &plane) {
    kernel::Path path;
    const auto read = json::parse(text);
    const auto *list = read ? read->as<json::Array>() : nullptr;
    for (const auto &entry : list ? *list : json::Array{}) {
        const auto at = [&](const std::vector<double> &n, std::size_t i) { return in_space(plane, n[2 * i], n[2 * i + 1]); };
        if (const auto n = numbers_of(entry.member("line"), 4); !n.empty())
            path.emplace_back(kernel::Segment{at(n, 0), at(n, 1)});
        else if (const auto a = numbers_of(entry.member("arc"), 6); !a.empty())
            path.emplace_back(kernel::Bow{at(a, 0), at(a, 1), at(a, 2)});
        else if (const auto c = numbers_of(entry.member("cubic"), 8); !c.empty())
            path.emplace_back(kernel::Cubic{at(c, 0), at(c, 1), at(c, 2), at(c, 3)});
    }
    return path;
}

kernel::Result<Solid> revolve(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto regions = regions_of(inputs, "regions", "");
    if (!regions)
        return regions.failure();
    const auto plane = model_steps::plane_of(inputs);
    const auto line = json::parse(reference(step, "axis"));
    const auto ends = numbers_of(line ? &*line : nullptr, 4);
    const auto through = numbers_of(line ? &*line : nullptr, 6); // an axis of the origin, in space
    kernel::Axis axis;
    if (!ends.empty()) {
        const auto from = in_space(*plane, ends[0], ends[1]), to = in_space(*plane, ends[2], ends[3]);
        axis = {from, {to.x - from.x, to.y - from.y, to.z - from.z}};
    } else if (!through.empty()) {
        axis = {{through[0], through[1], through[2]}, {through[3], through[4], through[5]}};
    } else {
        return Failure{Error::bad_input, "It has no axis."};
    }
    const double angle = value(step, "angle", 360);
    const auto tool = joined(*regions, step.id, [&](const kernel::Profile &profile) { return kernel::revolve_traced(profile, axis, angle); });
    if (!tool)
        return tool.failure();
    return model_steps::combined(inputs, *tool);
}

kernel::Result<Solid> sweep(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto path = path_of(inputs, "path");
    if (!path)
        return path.failure();
    kernel::Sweep how{.upright = reference(step, "upright") == "yes", .surface = nullptr, .face = 0};
    if (const auto face = reference(step, "followFace"); !face.empty()) {
        const auto *solid = model_steps::solid_of(inputs, reference(step, "followFaceBody"));
        if (!solid)
            return Failure{Error::lost_reference, "The body of the face that it follows is not there."};
        const auto numbers = model_steps::face_of(*solid, face, naming::Takes::plane);
        if (!numbers)
            return numbers.failure();
        how.surface = &solid->shape;
        how.face = numbers->front();
    }
    const auto make = [&](const kernel::Profile &profile) { return kernel::sweep_traced(profile, *path, how); };
    if (step.values.contains("diameter")) {
        const auto round = kernel::round_profile(*path, value(step, "diameter"), how);
        if (!round)
            return round.failure();
        const auto tool = joined({{*round, "round", {{"round"}}}}, step.id, make);
        if (!tool)
            return tool.failure();
        return model_steps::combined(inputs, *tool);
    }
    const auto regions = regions_of(inputs, "regions", "");
    if (!regions)
        return regions.failure();
    const auto tool = joined(*regions, step.id, make);
    if (!tool)
        return tool.failure();
    return model_steps::combined(inputs, *tool);
}

kernel::Result<Solid> loft(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto count = static_cast<std::size_t>(value(step, "profiles"));
    std::vector<kernel::Profile> profiles;
    std::optional<features::Region> first;
    for (std::size_t i = 1; i <= count; ++i) {
        const auto name = "profile-" + std::to_string(i);
        const auto regions = regions_of(inputs, name, name + ".");
        if (!regions)
            return regions.failure();
        if (!first)
            first = regions->front();
        profiles.push_back(regions->front().profile);
    }
    if (profiles.size() < 2)
        return Failure{Error::bad_input, "A loft takes two profiles or more."};
    std::vector<kernel::Path> guides;
    for (std::size_t i = 1; i <= static_cast<std::size_t>(value(step, "guides")); ++i) {
        auto guide = path_of(inputs, "guide-" + std::to_string(i));
        if (!guide)
            return guide.failure();
        guides.push_back(*guide);
    }
    const auto made = kernel::loft_traced(profiles, guides);
    if (!made)
        return made.failure();
    return model_steps::combined(inputs, {made->shape, features::names(*made, step.id, first->name, first->pieces)});
}

} // namespace eval::model_shapes
