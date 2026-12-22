/**
 * @file
 * The view `step_shapes`: the shape of a part after each of its steps, for the pictures of the timeline and the Split view
 * (R-HIST-011, R-HIST-012).
 */
#include "core/history/history.h"

#include "core/eval/evaluator.h"
#include "core/kernel/kernel.h"
#include "core/naming/names.h"
#include "core/session.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::history {
namespace {

/** The ID of the step that made a face: the start of its first name; empty when it has none. */
std::string maker_of(const std::vector<std::string> &names) {
    if (names.empty())
        return {};
    return names.front().substr(0, names.front().find('/'));
}

/** The areas of the faces of a solid, by name. */
std::map<std::string, double> areas_by_name(const eval::Solid &solid) {
    std::map<std::string, double> areas;
    for (std::size_t i = 0; i < solid.faces.size(); ++i) {
        const auto measured = kernel::measure_face(solid.shape, static_cast<std::uint32_t>(i + 1));
        if (!measured)
            continue;
        for (const auto &name : solid.faces[i])
            areas.emplace(name, measured->area);
    }
    return areas;
}

/**
 * The faces, numbered from 1, that a step made or changed (R-HIST-011 C3): those it named, those it worked on, and those that are new
 * or of another area than before it. All of a body that it started.
 */
std::vector<std::uint32_t> changed_faces(const eval::StepReport &step, const eval::Solid &after, const eval::Solid *before) {
    std::set<std::string> picked;
    for (const auto &pick : step.picks)
        picked.insert(pick.reference.path);
    const auto areas = before ? areas_by_name(*before) : std::map<std::string, double>{};
    std::vector<std::uint32_t> changed;
    for (std::size_t i = 0; i < after.faces.size(); ++i) {
        const auto &names = after.faces[i];
        bool is_changed = !before || maker_of(names) == step.id;
        for (const auto &name : names) {
            if (is_changed)
                break;
            const auto was = areas.find(name);
            if (picked.contains(name) || was == areas.end())
                is_changed = true;
            else if (const auto now = kernel::measure_face(after.shape, static_cast<std::uint32_t>(i + 1)))
                is_changed = std::abs(now->area - was->second) > 1e-6 * std::max(1.0, was->second);
        }
        if (is_changed)
            changed.push_back(static_cast<std::uint32_t>(i + 1));
    }
    return changed;
}

/** The part with all its steps built, also those after the rollback bar; null when the model has no such part. */
std::shared_ptr<const Part> whole_part(Model &model, const std::string &id) {
    for (auto &one : model.parts)
        if (one->id == id) {
            auto whole = std::make_shared<Part>(*one);
            whole->marker.reset();
            one = whole;
            return one;
        }
    return nullptr;
}

/** A body after the k-th feature of a part, as an entry of the view, with what it adds to the key of the picture. */
json::Value body_after(const eval::BodyReport &body, const eval::StepReport *own, std::size_t k,
                       const std::function<std::size_t(const std::string &)> &place, eval::Hasher &key) {
    const eval::StepReport *last = nullptr, *earlier = nullptr;
    for (const auto &one : body.steps)
        if (place(one.id) <= k && one.solid) {
            earlier = last;
            last = &one;
        }
    if (!last)
        return {};
    json::Object entry{{"body", {body.id}}, {"shape", {eval::text_of(*last->key)}}};
    key.add(body.id).add(*last->key);
    json::Array changed, makers;
    if (own && last == own && (own->state == eval::State::built || own->state == eval::State::check))
        for (const auto face : changed_faces(*own, *own->solid, earlier ? earlier->solid.get() : nullptr)) {
            changed.push_back({static_cast<double>(face)});
            key.add(static_cast<std::uint64_t>(face));
        }
    for (const auto &names : last->solid->faces)
        makers.push_back({maker_of(names)});
    entry.emplace("changed", json::Value{std::move(changed)});
    entry.emplace("makers", json::Value{std::move(makers)});
    return {std::move(entry)};
}

json::Value read_apart(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto *id = args.member("part");
    const std::string part_id = id && id->as<std::string>() ? *id->as<std::string>() : std::string();
    Model all = model;
    const auto part = whole_part(all, part_id);
    json::Array steps;
    if (!part)
        return {json::Object{{"part", {part_id}}, {"steps", {std::move(steps)}}}};

    std::atomic<bool> halt = false;
    const eval::How how{.cache = eval::shared_cache(),
                        .types = eval::registry(),
                        .meshes = false,
                        .last_good = nullptr,
                        .stop = &halt,
                        .finished = [&halt, &stop](const eval::Body &, const eval::StepReport &) { halt = stop && stop(); },
                        .resolve = &naming::resolve,
                        .renew = false,
                        .steps = true};
    if (stop && stop())
        return {};
    const auto results = eval::evaluate(eval::plan_of(all), how);
    if (!results)
        return {};

    std::map<std::string, std::size_t> places; // of each feature in the part
    for (std::size_t k = 0; k < part->features.size(); ++k)
        places.emplace(part->features[k]->id, k);
    const auto place = [&](const std::string &step) {
        const auto found = places.find(step);
        return found == places.end() ? part->features.size() : found->second;
    };
    std::vector<const eval::BodyReport *> bodies;
    std::map<std::string, const eval::StepReport *> reports;
    for (const auto &body : results->bodies)
        if (body.part == part_id) {
            bodies.push_back(&body);
            for (const auto &step : body.steps)
                reports.emplace(step.id, &step);
        }

    for (std::size_t k = 0; k < part->features.size(); ++k) {
        const auto &feature = *part->features[k];
        const auto report = reports.find(feature.id);
        const eval::StepReport *own = report == reports.end() ? nullptr : report->second;
        const std::string state = own ? eval::name(own->state) : feature.suppressed ? "suppressed" : "built";
        json::Object step{{"id", {feature.id}}, {"name", {feature.name}}, {"type", {feature.type}}, {"state", {state}}};
        if (own && own->failure)
            step.emplace("reason", own->failure->reason);
        if (own && !own->waits_for.empty())
            step.emplace("waitsFor", own->waits_for);
        if (own && !own->off.empty())
            step.emplace("off", own->off);
        if (own && !own->because.empty())
            step.emplace("because", own->because);
        eval::Hasher key;
        key.add("picture").add(state);
        json::Array shown;
        for (const auto *body : bodies)
            if (auto entry = body_after(*body, own, k, place, key); entry.as<json::Object>())
                shown.push_back(std::move(entry));
        step.emplace("key", eval::text_of(key.key()));
        step.emplace("bodies", json::Value{std::move(shown)});
        steps.push_back({std::move(step)});
    }
    return {json::Object{{"part", {part_id}}, {"steps", {std::move(steps)}}}};
}

json::Value read_step_shapes(const Session &session, const json::Value &args) { return read_apart(*session.document().snapshot(), args, {}); }

} // namespace

std::vector<NamedView> picture_views() { return {{.name = "step_shapes", .read = &read_step_shapes, .needs_bodies = false}}; }

std::vector<ApartView> apart_views() { return {{"step_shapes", &read_apart}, {"coach", coach_apart()}}; }

} // namespace core::history
