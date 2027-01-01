#include "core/assembly/lift_commands.h"

#include "core/assembly/instances.h"
#include "core/assembly/mate.h"
#include "core/assembly/placing.h"
#include "core/assembly/shelf_parts.h"
#include "core/command_support.h"
#include "core/library/insert_commands.h"
#include "core/library/part.h"
#include "core/library/spring.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using namespace core::command_support;
using core::Applied;
using core::Feature;
using core::Model;
using core::Part;
using core::Refusal;

std::string last_of(const std::string &place) { return place.substr(place.rfind('/') + 1); }

std::optional<library::Part> kept_of(const Model &model, const std::string &source) {
    const auto step = library_part_of(model, source);
    const auto id = step ? step->params.find("part") : json::Object::const_iterator{};
    if (!step || id == step->params.end() || !id->second.as<std::string>())
        return std::nullopt;
    return core::library_commands::kept_part(model, *id->second.as<std::string>());
}

/** A name with the one of the old part in it gets that of the new one; any other was given by a member and stays. */
std::string renamed(const std::string &name, const std::string &was, const std::string &now) {
    return name.starts_with(was) ? now + name.substr(was.size()) : name;
}

/** A name for an instance that no other beside it has. */
std::string free_beside(const Model &model, const Instance &one, const std::string &wanted) {
    const auto taken = [&](const std::string &name) {
        return std::ranges::any_of(model.instances, [&](const auto &other) { return other->parent == one.parent && other->id != one.id && other->name == name; });
    };
    auto name = wanted;
    for (std::size_t n = 2; taken(name); ++n)
        name = wanted + " " + std::to_string(n);
    return name;
}

/** The name of a picked thing with another step in the place of the one it was on. */
std::string on_other_step(const std::string &path, const std::string &was, const std::string &now) {
    std::string all;
    std::size_t from = 0;
    while (from <= path.size()) {
        const auto end = std::min(path.find('+', from), path.size());
        const auto one = path.substr(from, end - from);
        all += (from ? "+" : "") + (one.starts_with(was + "/") ? now + one.substr(was.size()) : one);
        from = end + 1;
    }
    return all;
}

void lead_over(End &end, const std::set<std::string> &swapped, const std::map<std::string, std::string> &steps) {
    const auto step = steps.find(end.name.feature);
    if (step == steps.end() || !swapped.contains(last_of(end.place)))
        return;
    end.name.path = on_other_step(end.name.path, step->first, step->second);
    end.name.feature = step->second;
}

/** Puts the step of the new mechanism in the place of the old one in a part, which keeps the IDs that joints name. */
void change_step(Model &model, const std::string &source, const Feature &fresh, const std::string &was, const std::string &now) {
    auto &part = *std::ranges::find(model.parts, source, &Part::id);
    const auto name = renamed(part->name, was, now);
    const auto free = name == part->name ? name : core::project_commands::PartNames(model).take(name);
    const auto id = library_part_of(model, source)->id;
    core::project_commands::replace(part, [&](Part &one) {
        one.name = free;
        one.weight = nullptr;
        for (auto &feature : one.features)
            if (feature->id == id)
                core::project_commands::replace(feature, [&](Feature &its) {
                    auto params = fresh.params;
                    for (const char *kept : {"at", "as"})
                        if (const auto found = its.params.find(kept); found != its.params.end())
                            params.insert_or_assign(kept, found->second);
                    its.params = std::move(params);
                    its.formulas = fresh.formulas;
                    its.name = renamed(its.name, was, now);
                });
    });
}

Outcome swap_mechanisms(const Model &before, const json::Value &args) {
    const auto &library = *args.member("library");
    auto read = library::read_part(text(library, "file"), library::Origin::project);
    if (const auto *refusal = std::get_if<Refusal>(&read))
        return Refusal{"`args.library.file` is not a library part: " + refusal->reason};
    const auto wanted = std::get<library::Part>(std::move(read));
    if (!wanted.spring)
        return Refusal{wanted.name + " has no springs with a stated range."};
    std::set<std::string> swapped, sources;
    bool same = true;
    std::string was;
    for (const auto &one : *args.member("instances")->as<json::Array>()) {
        const auto &id = *one.as<std::string>();
        const auto instance = find(before, id);
        if (!instance)
            return core::project_commands::unknown("instances", id);
        const auto kept = instance->kind == "part" ? kept_of(before, instance->source) : std::nullopt;
        if (!kept || !kept->spring || kept->spring->kind != wanted.spring->kind)
            return Refusal{instance->name + " is not a mechanism that " + wanted.name + " can take the place of."};
        same = same && !wanted.spring->pattern.empty() && kept->spring->pattern == wanted.spring->pattern;
        was = kept->name;
        swapped.insert(id);
        sources.insert(instance->source);
    }
    if (swapped.empty())
        return Refusal{"`args.instances` is empty."};

    auto outcome = core::library_commands::insert_part(before, library);
    if (const auto *refused = std::get_if<Refusal>(&outcome))
        return *refused;
    Applied result = std::get<Applied>(std::move(outcome));
    auto &model = result.model;
    const auto fresh_part = model.parts.back();
    const auto fresh = fresh_part->features.back();
    result.name = wanted.name;

    // The IDs of the steps whose mechanism stays in other places too, with the new step instead.
    std::map<std::string, std::string> steps;
    std::set<std::string> moved;
    for (const auto &source : sources) {
        const bool elsewhere = std::ranges::any_of(before.instances, [&](const auto &one) { return one->kind == "part" && one->source == source && !swapped.contains(one->id); });
        if (elsewhere) {
            steps.emplace(library_part_of(before, source)->id, fresh->id);
            moved.insert(source);
        }
    }
    if (moved.empty())
        model.parts.pop_back(); // only its step was wanted
    for (const auto &source : sources)
        if (!moved.contains(source))
            change_step(model, source, *fresh, was, wanted.name);
    for (auto &one : model.instances)
        if (swapped.contains(one->id)) {
            auto changed = *one;
            changed.name = free_beside(model, changed, renamed(changed.name, was, wanted.name));
            if (moved.contains(changed.source))
                changed.source = fresh_part->id;
            one = std::make_shared<const Instance>(std::move(changed));
        }
    const auto names_one = [&](const End &end) { return swapped.contains(last_of(end.place)); };
    if (!same) {
        std::erase_if(model.mates, [&](const auto &mate) { return names_one(mate->still) || names_one(mate->moving); });
        std::erase_if(model.placings, [&](const auto &placing) { return std::ranges::any_of(placing->ends, [&](const Spot &spot) { return names_one(spot.end); }); });
        return result;
    }
    for (auto &mate : model.mates)
        if (names_one(mate->still) || names_one(mate->moving)) {
            auto changed = *mate;
            lead_over(changed.still, swapped, steps);
            lead_over(changed.moving, swapped, steps);
            mate = std::make_shared<const Mate>(std::move(changed));
        }
    for (auto &placing : model.placings)
        if (std::ranges::any_of(placing->ends, [&](const Spot &spot) { return names_one(spot.end); })) {
            auto changed = *placing;
            for (auto &spot : changed.ends)
                lead_over(spot.end, swapped, steps);
            placing = std::make_shared<const Placing>(std::move(changed));
        }
    return result;
}

} // namespace

std::vector<core::Command> lift_commands() { return {{.name = "swap_mechanisms", .apply = swap_mechanisms, .needs_bodies = core::always_needs_bodies}}; }

} // namespace assembly
