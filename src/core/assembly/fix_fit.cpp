/**
 * @file
 * The command fix_fit (R-WOOD-011 C5). Whatever sets the length of the part is found by trying: each size of the steps before its first
 * joint is changed, and the one that moves the ends of the part apart and leaves its other sides alone is the length.
 */
#include "core/assembly/test_fit.h"

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/cabinets/cabinets.h"
#include "core/command_support.h"
#include "core/eval/model_stock.h"
#include "core/params/expression.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Applied;
using core::Feature;
using core::Model;
using core::Refusal;
using Outcome = std::variant<Applied, Refusal>;

constexpr double SAME = 1e-4; ///< mm

bool never() { return false; }

/** From a millionth of a millimetre on nothing of a size is left out, but the noise of the sum is. */
double rounded(double value) { return std::round(value * 1e6) / 1e6; }

/** A part before its first joint: where it ends along the joint and beside it. */
struct Ends {
    std::shared_ptr<const eval::Solid> solid;
    std::shared_ptr<const kernel::Mesh> mesh;
    std::array<double, 2> along{}, u{}, v{};
};

struct Task {
    std::string body, name, joint;
    Vec3 way, u, v;
    double longer;
};

/** The steps of a part before its first joint. */
std::vector<eval::Step> made_by(const eval::Body &body) {
    const auto end = std::ranges::find(body.steps, std::string(joints::TYPE), &eval::Step::type);
    return {body.steps.begin(), end};
}

std::optional<Ends> ends_of(const Model &model, const Task &task) {
    const auto results = eval::evaluate(eval::plan_of(model, task.body), {.cache = eval::shared_cache(), .steps = true});
    const auto *body = results ? results->body(task.body) : nullptr;
    if (!body)
        return std::nullopt;
    Ends ends;
    for (const auto &step : body->steps) {
        if (step.id == task.joint)
            break;
        if (step.state == eval::State::failed)
            return std::nullopt;
        // Another joint of the part that comes first may wait for this one, or change its other end: it does not count.
        if (step.id.starts_with(std::string(joints::TYPE) + "-"))
            break;
        ends.solid = step.solid;
    }
    if (!ends.solid)
        return std::nullopt;
    const auto mesh = eval::triangles_of(*ends.solid, eval::SCREEN_CHORD, eval::SCREEN_ANGLE);
    if (!mesh || (*mesh)->points.empty())
        return std::nullopt;
    ends.mesh = *mesh;
    ends.along = extent(**mesh, task.way);
    ends.u = extent(**mesh, task.u);
    ends.v = extent(**mesh, task.v);
    return ends;
}

/** How much longer one is than the other; nothing when it is another one across too. */
std::optional<double> longer_than(const Ends &now, const Ends &before) {
    for (const auto &[a, b] : {std::pair{now.u, before.u}, std::pair{now.v, before.v}})
        if (std::abs(a[0] - b[0]) > SAME || std::abs(a[1] - b[1]) > SAME)
            return std::nullopt;
    return (now.along[1] - now.along[0]) - (before.along[1] - before.along[0]);
}

/** Applies a command by its name; nothing when there is none, or when it refuses. */
std::optional<Model> tried(const Model &model, const std::string &type, json::Object args) {
    const auto found = core::builtin_commands().find(type);
    if (found == core::builtin_commands().end())
        return std::nullopt;
    auto outcome = found->second.apply(model, json::Value{std::move(args)});
    auto *applied = std::get_if<Applied>(&outcome);
    return applied ? std::optional(std::move(applied->model)) : std::nullopt;
}

/** A size that may be the length, and how it is given. */
struct Size {
    std::string feature, field;
    bool rule = false; ///< A dimension of a sketch.
    double value = 0;
};

std::optional<Model> with(const Model &model, const Size &size, const std::string &type, double value) {
    const json::Value number{rounded(value)};
    if (size.rule)
        return tried(model, "change_rule", {{"feature", {size.feature}}, {"rule", {size.field}}, {"value", number}});
    return tried(model, "edit_" + type, {{"feature", {size.feature}}, {size.field, number}});
}

/** All sizes that a step is given, those of its sketch last. */
std::vector<Size> sizes_of(const Model &model, const eval::Step &step) {
    std::vector<Size> all;
    const auto type = eval::registry().find(step.type);
    if (type == eval::registry().end())
        return all;
    for (const auto &field : type->second.sizes)
        if (const auto value = step.values.find(field); value != step.values.end())
            all.push_back({.feature = step.id, .field = field, .value = value->second});
    const auto feature = core::attach::feature_of(model, step.id);
    const auto *id = feature && feature->params.contains("sketch") ? feature->params.at("sketch").as<std::string>() : nullptr;
    const auto sketch = id ? core::attach::feature_of(model, *id) : nullptr;
    const auto rules = sketch ? sketch->params.find("constraints") : json::Object::const_iterator{};
    if (!sketch || rules == sketch->params.end() || !rules->second.as<json::Array>())
        return all;
    for (const auto &rule : *rules->second.as<json::Array>()) {
        const auto *value = rule.member("value"), *driving = rule.member("driving"), *kind = rule.member("type");
        if (!value || !value->as<double>() || (driving && !*driving->as<bool>()) || *kind->as<std::string>() == "angle" || *kind->as<std::string>() == "lock")
            continue;
        all.push_back({.feature = *id, .field = *rule.member("id")->as<std::string>(), .rule = true, .value = *value->as<double>()});
    }
    return all;
}

/** The parameters in the formula of a size, such as `shelf_l and slack`; empty when it has none. */
std::string parameters_in(const Model &model, const Size &size) {
    const auto feature = core::attach::feature_of(model, size.feature);
    const auto formula = feature ? feature->formulas.find(size.field) : json::Object::const_iterator{};
    if (!feature || formula == feature->formulas.end())
        return {};
    std::string all;
    for (const auto &name : core::params::names_in(*formula->second.member("formula")->as<std::string>()))
        all += (all.empty() ? "" : " and ") + name;
    return all;
}

/** The part put elsewhere along the joint, by the setting that says where it starts; nothing when it has none of its own. */
std::optional<Model> shifted(const Model &model, const eval::Step &step, const Task &task, const Ends &before) {
    const auto fits = [&](const std::optional<Model> &one) {
        const auto ends = one ? ends_of(*one, task) : std::nullopt;
        return ends && std::abs(ends->along[1] - before.along[1]) < SAME && longer_than(*ends, before);
    };
    if (eval::model_stock::is_cut(step.type)) {
        const auto feature = core::attach::feature_of(model, step.id);
        const auto at = feature ? feature->params.find("at") : json::Object::const_iterator{};
        if (!feature || at == feature->params.end())
            return std::nullopt;
        const auto &place = *at->second.as<json::Array>();
        const auto by = add({}, task.way, -task.longer);
        auto moved = tried(model, "edit_" + step.type,
                           {{"feature", {step.id}},
                            {"at", {json::Array{{rounded(*place[0].as<double>() + by.x)}, {rounded(*place[1].as<double>() + by.y)}}}}});
        return fits(moved) ? std::move(moved) : std::nullopt;
    }
    const auto start = step.values.find("offset");
    const Size offset{.feature = step.id, .field = "offset", .value = start == step.values.end() ? 0 : start->second};
    if (step.type != "extrude" || !parameters_in(model, offset).empty())
        return std::nullopt;
    for (const double by : {task.longer, -task.longer})
        if (auto moved = with(model, offset, step.type, offset.value + by); fits(moved))
            return moved;
    return std::nullopt;
}

/** The end of the part in the joint moved by a push-pull before its first joint; nothing when it has no flat end that keeps its name. */
std::optional<Model> pushed(const Model &before, const Task &task, const Ends &ends) {
    std::map<std::uint32_t, double> areas; // of the faces that lie at the end
    for (const auto &triangle : ends.mesh->triangles) {
        const auto &a = ends.mesh->points[triangle.points[0]].position, &b = ends.mesh->points[triangle.points[1]].position,
                   &c = ends.mesh->points[triangle.points[2]].position;
        const auto normal = cross(add(b, a, -1), add(c, a, -1));
        const double area = std::sqrt(dot(normal, normal)) / 2;
        if (area > 0 && dot(unit(normal), task.way) < -1 + 1e-9 && std::abs(dot(a, task.way) - ends.along[0]) < SAME)
            areas[triangle.face] += area;
    }
    if (areas.empty())
        return std::nullopt;
    const auto face = std::ranges::max_element(areas, {}, [](const auto &one) { return one.second; })->first;
    const auto *part = core::attach::part_of(before, task.body);
    eval::Results results;
    results.bodies.push_back({.id = task.body, .part = part->id, .steps = {}, .failed = {}, .solid = ends.solid, .mesh = {}, .key = {}});
    const auto named = core::attach::bodies_of(before, results)(task.body);
    const auto name = named ? named->name_of(kernel::Part::face, face, task.body) : std::nullopt;
    if (!name)
        return std::nullopt;
    auto model = tried(before, "add_push_pull", {{"faces", {json::Array{core::attach::to_json(*name)}}}, {"distance", {rounded(task.longer)}}});
    if (!model)
        return std::nullopt;
    // It is at the end of the part, and belongs before the first joint.
    for (auto &one : model->parts)
        if (one->id == part->id) {
            auto copy = *one;
            auto &steps = copy.features;
            const auto first = std::ranges::find_if(steps, [](const auto &step) { return step->type == joints::TYPE; });
            if (first != steps.end())
                std::rotate(first, steps.end() - 1, steps.end());
            one = std::make_shared<const core::Part>(std::move(copy));
        }
    return model;
}

} // namespace

Outcome fix_fit(const Model &before, const json::Value &args) {
    const auto &id = *args.member("joint")->as<std::string>();
    const auto scene = scene_of(before, &never);
    const auto *joint = [&]() -> const joints::Worked * {
        const auto found = scene ? std::ranges::find(scene->joints, id, &joints::Worked::id) : std::vector<joints::Worked>::const_iterator{};
        return !scene || found == scene->joints.end() ? nullptr : &*found;
    }();
    if (!joint)
        return Refusal{"There is no joint " + id + "."};
    const auto place = place_of(*scene, *joint, before.units);
    if (!place)
        return Refusal{joint->name + " fits already."};
    if (!place->reason.empty())
        return Refusal{place->reason};
    const auto &item = *scene->item(joint->second);
    const auto &body = *eval::body_in(scene->plan, joint->second);
    const auto &source = body.steps.front().type;
    if (source == cabinets::CABINET || source == cabinets::PANEL || source == cabinets::DRAWERS)
        return Refusal{"The size of " + item.name + " comes from its cabinet: change it there."};
    if (item.process == "bought" || item.process == "ref")
        return Refusal{item.name + (item.process == "bought" ? " is bought" : " is a reference") + ": its size does not change."};

    const Task task{.body = item.id, .name = item.name, .joint = joint->id, .way = place->way, .u = place->block.u, .v = place->block.v,
                    .longer = place->longer};
    const auto fits = [&](const Model &model) {
        const auto after = scene_of(model, &never);
        if (!after)
            return false;
        const auto same = std::ranges::find(after->joints, id, &joints::Worked::id);
        return same != after->joints.end() && !place_of(*after, *same, model.units);
    };
    const auto start = ends_of(before, task);
    if (!start)
        return Refusal{item.name + " cannot be made: repair it first."};

    auto steps = made_by(body);
    for (const auto &step : steps | std::views::reverse)
        for (const auto &size : sizes_of(before, step)) {
            // A size that is told from the middle changes by twice as much, or by half.
            std::optional<Model> model;
            std::optional<Ends> ends;
            double by = task.longer;
            bool sets = false;
            for (int again = 0; again < 2 && !sets; ++again) {
                model = with(before, size, step.type, size.value + by);
                ends = model ? ends_of(*model, task) : std::nullopt;
                const auto gained = ends ? longer_than(*ends, *start) : std::nullopt;
                if (!gained || std::abs(*gained) < SAME)
                    break;
                sets = std::abs(*gained - task.longer) < SAME;
                by *= task.longer / *gained;
            }
            if (!sets)
                continue;
            if (const auto names = parameters_in(before, size); !names.empty())
                return Refusal{"The length of " + item.name + " is set by " + names + ": change it there."};
            if (std::abs(ends->along[1] - start->along[1]) > SAME) // the wrong end moved
                model = shifted(*model, step, task, *start);
            if (model && fits(*model))
                return Applied{std::move(*model), joint->name};
        }
    if (auto model = pushed(before, task, *start); model && fits(*model))
        return Applied{std::move(*model), joint->name};
    return Refusal{"HackCAD found no length of " + item.name + " that closes " + joint->name + ": change the part."};
}

} // namespace assembly
