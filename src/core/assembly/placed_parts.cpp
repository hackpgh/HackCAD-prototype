#include "core/assembly/placed_parts.h"

#include "core/assembly/instances.h"
#include "core/assembly/mates.h"
#include "core/bodies.h"
#include "core/print/process.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace assembly {
namespace {

/** The box of a mesh after a motion. */
Box box_of(const kernel::Mesh &mesh, const kernel::Motion &at) {
    std::vector<Vec3> all;
    all.reserve(mesh.points.size());
    for (const auto &point : mesh.points)
        all.push_back(kernel::applied(at, point.position));
    return box_around(all);
}

/** The body of a part, wherever it is placed. */
PlacedBody at_home(const core::Model &model, const eval::Plan &plan, const eval::Results &results, const eval::Body &body) {
    PlacedBody one;
    one.body = body.id;
    one.name = core::body_name(model, body.id, body.name, body.part);
    one.process = core::print::process_of(model, plan, body);
    one.reference = one.process == "ref";
    one.owner = joint_that_owns(body);
    const auto *report = results.body(body.id);
    if (report) {
        auto standing = standing_of(*report);
        one.solid = std::move(standing.solid);
        one.mesh = std::move(standing.mesh);
        if (!report->up_to_date)
            one.trouble = "Its step " + (report->failed.empty() ? std::string("before the last") : report->failed) + " could not be made.";
    }
    if (one.trouble.empty() && (!one.solid || !one.mesh))
        one.trouble = "It has no shape.";
    return one;
}

/** The unit that a place belongs to: itself, one around it, or the first in it. */
const Item *unit_at(const std::vector<Item> &units, const std::string &path) {
    for (const auto &one : units)
        if (is_in(path, one.id) || is_in(one.id, path))
            return &one;
    return nullptr;
}

/** The ways that something held by a joint of the assembly can come off: along the joint first, then along the axes. */
std::vector<Vec3> ways_of(const core::Model &model, const std::string &around, const Mate &mate, const Box &still, const Box &moving, bool second) {
    const auto from = add(middle(second ? moving : still), middle(second ? still : moving), -1);
    std::vector<Vec3> ways;
    const auto along = [&](const End &end) -> std::optional<Vec3> {
        const auto at = stands(model, around + end.place);
        if (end.sort == Sort::whole || end.sort == Sort::point || !at)
            return std::nullopt;
        return unit(kernel::turned_by(*at, kernel::turned_by(motion_of(end.frame), {0, 0, 1})));
    };
    if (const auto way = along(mate.still)) {
        const double toward = dot(*way, from);
        // The normal of a face looks away from the still part; an axis has no such side.
        const bool forward = mate.still.sort == Sort::plane ? second : toward >= 0;
        ways = {add({}, *way, forward ? 1 : -1), add({}, *way, forward ? -1 : 1)};
    } else if (const auto other = along(mate.moving)) {
        const bool forward = mate.moving.sort == Sort::plane ? !second : dot(*other, from) >= 0;
        ways = {add({}, *other, forward ? 1 : -1), add({}, *other, forward ? -1 : 1)};
    }
    for (const auto &way : ways_out(from))
        ways.push_back(way);
    return ways;
}

/** Bodies of one part that nobody named have the same name; they are numbered, so that a pair of them says something. */
void tell_apart(std::vector<PlacedBody> &bodies) {
    std::map<std::string, int, std::less<>> times;
    for (const auto &one : bodies)
        ++times[one.name];
    int number = 0;
    for (auto &one : bodies) {
        ++number;
        if (times[one.name] > 1)
            one.name = "body " + std::to_string(number);
    }
}

} // namespace

std::string PlacedBody::id() const { return path.empty() ? body : name_of(path, body); }

std::optional<PlacedParts> placed_parts(const core::Model &model, const std::function<bool()> &stop) {
    PlacedParts all{.plan = eval::plan_of(model), .placed = !model.instances.empty(), .bodies = {}};
    const auto results = eval::evaluate(all.plan, {.cache = eval::shared_cache(), .meshes = true, .steps = true});
    if (!results || stop())
        return std::nullopt;
    if (!all.placed) {
        for (const auto &body : core::print::bodies_for(model, core::print::Output::checks)) {
            auto one = at_home(model, all.plan, *results, body);
            if (one.mesh)
                one.box = box_of(*one.mesh, one.at);
            all.bodies.push_back(std::move(one));
            if (stop())
                return std::nullopt;
        }
        return all;
    }
    std::map<std::string, std::vector<PlacedBody>, std::less<>> of_part; // each part is looked at once
    for (const auto &leaf : leaves(model)) {
        if (stop())
            return std::nullopt;
        if (leaf.missing) {
            all.bodies.push_back({.path = leaf.path, .body = {}, .name = leaf.instance->name, .process = {}, .owner = {}, .reference = leaf.reference, .hidden = leaf.hidden, .solid = {}, .mesh = {},
                                  .trouble = "Its part is no longer in the project.", .at = leaf.at, .box = {}});
            continue;
        }
        const auto [found, is_new] = of_part.try_emplace(leaf.instance->source);
        if (is_new) {
            for (const auto *body : bodies_of(all.plan, leaf.instance->source))
                found->second.push_back(at_home(model, all.plan, *results, *body));
            tell_apart(found->second);
        }
        for (auto one : found->second) {
            one.path = leaf.path;
            one.name = found->second.size() == 1 ? leaf.instance->name : leaf.instance->name + ": " + one.name;
            one.reference = one.reference || leaf.reference;
            one.hidden = leaf.hidden;
            one.at = leaf.at;
            if (one.mesh)
                one.box = box_of(*one.mesh, one.at);
            all.bodies.push_back(std::move(one));
        }
    }
    return all;
}

std::optional<PlacedOrder> placed_order(const core::Model &model, const std::vector<std::string> &open, const std::function<bool()> &stop) {
    auto parts = placed_parts(model, stop);
    if (!parts)
        return std::nullopt;
    const auto is_open = [&](const std::string &path) { return std::ranges::find(open, path) != open.end(); };
    std::vector<Item> units;
    std::vector<std::shared_ptr<kernel::Mesh>> meshes;
    std::map<std::string, std::size_t, std::less<>> known;
    for (const auto &one : parts->bodies) {
        if (one.reference || one.hidden || !one.mesh)
            continue;
        // The first sub-assembly from the outside in that is not open moves as one.
        std::size_t end = one.path.find('/');
        while (end != std::string::npos && is_open(one.path.substr(0, end)))
            end = one.path.find('/', end + 1);
        const auto path = one.path.substr(0, end);
        const auto [found, is_new] = known.try_emplace(path, units.size());
        if (is_new) {
            meshes.push_back(std::make_shared<kernel::Mesh>());
            units.push_back({.id = path, .name = find(model, std::string_view(path).substr(path.rfind('/') + 1))->name, .process = {}, .owner = {}, .solid = {}, .mesh = meshes.back(), .box = one.box});
        }
        auto &unit = units[found->second];
        auto &mesh = *meshes[found->second];
        unit.box = around(unit.box, one.box);
        const auto before = static_cast<std::uint32_t>(mesh.points.size());
        for (const auto &point : one.mesh->points)
            mesh.points.push_back({kernel::applied(one.at, point.position), kernel::turned_by(one.at, point.normal)});
        for (auto triangle : one.mesh->triangles) {
            for (auto &point : triangle.points)
                point += before;
            mesh.triangles.push_back(triangle);
        }
        if (stop())
            return std::nullopt;
    }
    std::vector<Tie> ties;
    const auto tie_all_in = [&](const std::string &parent, const std::string &around) {
        for (const auto &mate : model.mates) {
            const auto *still = mate->parent == parent ? unit_at(units, around + mate->still.place) : nullptr;
            const auto *moving = still ? unit_at(units, around + mate->moving.place) : nullptr;
            if (still && moving && still != moving)
                ties.push_back({mate->id, still->id, moving->id, [&model, around, mate, a = still->box, b = moving->box](bool second) { return ways_of(model, around, *mate, a, b, second); }});
        }
    };
    tie_all_in({}, {});
    for (const auto &path : open)
        if (const auto one = find(model, std::string_view(path).substr(path.rfind('/') + 1)); one && one->kind == "assembly")
            tie_all_in(one->source, path + "/");
    PlacedOrder result{.scene = {.plan = std::move(parts->plan), .items = std::move(units), .joints = {}}, .steps = {}};
    std::vector<const Item *> items;
    for (const auto &one : result.scene.items)
        items.push_back(&one);
    auto steps = put_in_order(items, ties, model.build_order, still_in(model, {}), stop);
    if (!steps)
        return std::nullopt;
    result.steps = std::move(*steps);
    return result;
}

} // namespace assembly
