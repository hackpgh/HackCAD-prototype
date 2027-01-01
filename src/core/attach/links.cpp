#include "core/attach/links.h"

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/command_support.h"
#include "core/params/parameters.h"
#include "core/params/sizes.h"
#include "core/project_commands.h"
#include "core/sketch/args.h"
#include "core/sketch/commands.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {
namespace {

using namespace command_support;
using project_commands::replace;

/** The settings of an instance that are its own; all others are the drawing of its source. */
bool is_own(std::string_view name) {
    static const std::set<std::string_view> OWN = {"attachment", "placement", "onto", "lastPlane", "tags", "linkedTo"};
    return OWN.contains(name);
}

json::Object drawn_in(const Feature &sketch) {
    json::Object drawn;
    for (const auto &[name, value] : sketch.params)
        if (!is_own(name))
            drawn.emplace(name, value);
    return drawn;
}

std::shared_ptr<const Feature> source_of(const Model &model, const Feature &instance) {
    const auto link = link_of(instance);
    const auto source = link ? feature_of(model, link->sketch) : nullptr;
    return source && source->type == "sketch" ? source : nullptr;
}

/** The place of an instance, as `placement` keeps it, with its anchor where that is in the source now. */
struct Made {
    sketch::Moved moved;
    json::Value placement;
};

/** The source as an instance shows it at a placement; the reason when it has no shape there. */
std::variant<Made, std::string> made(const Feature &source, const json::Value &placement) {
    auto read = sketch::from_json(source.params);
    if (const auto *why = std::get_if<std::string>(&read))
        return *why;
    if (!sketch::unmet(std::get<sketch::Sketch>(read)).empty())
        return "Its sizes and rules contradict each other";
    auto own = as_own(std::get<sketch::Sketch>(read));
    if (const auto *why = std::get_if<std::string>(&own))
        return *why;
    const auto &drawn = std::get<sketch::Sketch>(own);
    const auto *anchor = placement.member("anchor");
    const auto there = anchor_in(drawn, anchor);
    const auto *at = std::get_if<std::array<double, 2>>(&there); // a point that was deleted stays where it was
    const auto place = placement_of(placement, at ? *at : pair_from(anchor ? anchor->member("at") : nullptr));
    auto moved = sketch::moved(drawn, sketch::rigid_of(place));
    if (const auto *why = std::get_if<std::string>(&moved))
        return *why;
    const auto *face = placement.member("face");
    return Made{std::get<sketch::Moved>(std::move(moved)), placement_json(face ? *face : json::Value{}, anchor, place)};
}

const json::Value &placement_in(const Feature &instance) {
    static const json::Value NONE{json::Object{}};
    const auto found = instance.params.find("placement");
    return found == instance.params.end() ? NONE : found->second;
}

/** An instance as its source is now; null when it is so already, or the source has no shape. */
std::shared_ptr<const Feature> made_anew(const Feature &source, const Feature &instance) {
    const auto now = made(source, placement_in(instance));
    const auto *there = std::get_if<Made>(&now);
    if (!there)
        return nullptr;
    auto copy = sketch_commands::with_drawing(instance, there->moved.sketch);
    copy.params.insert_or_assign("placement", there->placement);
    if (json::write({copy.params}) == json::write({instance.params}))
        return nullptr;
    return std::make_shared<const Feature>(std::move(copy));
}

/** An instance as an independent copy of the source that it has in `model`, where and as it is (R-SKT-043 C6). */
Feature let_loose(const Model &model, const Feature &instance, const Model &now) {
    auto copy = instance;
    const auto link = *link_of(instance);
    const auto source = source_of(model, instance);
    copy.params.erase("linkedTo");
    copy.params.insert_or_assign("copiedFrom", note_of(link.sketch, source ? source->name : link.name));
    auto read = sketch::from_json(instance.params);
    if (const auto *drawn = std::get_if<sketch::Sketch>(&read))
        if (const auto *held = part_of(now, instance.id))
            give_sizes(copy, {*drawn, {}}, sizes_through(model, instance), now, held->id);
    return copy;
}

/** Calls `change` with every instance of the model; it gives the one to put in its place, or null. Whether there was one. */
template <typename Change> bool with_instances(Model &model, const Change &change) {
    bool any = false;
    for (std::size_t p = 0; p < model.parts.size(); ++p)
        for (std::size_t i = 0; i < model.parts[p]->features.size(); ++i) {
            const auto feature = model.parts[p]->features[i];
            if (!link_of(*feature))
                continue;
            auto next = change(*feature);
            if (!next)
                continue;
            replace(model.parts[p], [&](Part &part) { part.features[i] = std::move(next); });
            any = true;
        }
    return any;
}

/** Why a sketch gives its instances no new shape: a formula without a value, or sizes that contradict each other; empty when it does. */
std::string trouble_in(const Model &model, const Feature &source) {
    const auto *part = part_of(model, source.id);
    if (!part)
        return {};
    const params::Names names(model);
    for (const auto &one : params::formulas_of(source)) {
        const auto value = params::field_value(names, part->id, *one.formula, one.kind);
        if (const auto *problem = std::get_if<params::Problem>(&value))
            return "The " + params::Labels(source).said(one) + " in " + source.name + " has no value: " + problem->reason;
    }
    return {};
}

/** The trouble of an instance: that of the nearest source that has any. */
std::string trouble_of(const Model &model, const Feature &instance) {
    std::set<std::string> seen;
    auto at = std::make_shared<const Feature>(instance);
    while (link_of(*at) && seen.insert(at->id).second) {
        const auto source = source_of(model, *at);
        if (!source)
            return link_of(*at)->name + " is not in this project any more";
        if (auto trouble = trouble_in(model, *source); !trouble.empty())
            return trouble;
        if (const auto now = made(*source, placement_in(*at)); const auto *why = std::get_if<std::string>(&now))
            return source->name + ": " + *why;
        at = source;
    }
    return {};
}

Outcome unlink_sketch(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    if (const auto refused = not_of_type(before, id, "sketch", "a sketch"))
        return *refused;
    if (const auto found = feature_of(before, id); found && !link_of(*found))
        return Refusal{"This sketch is not linked to another one"};
    return with_feature(before, id, [&](Applied &result, auto &features, std::size_t i) {
        features[i] = std::make_shared<const Feature>(let_loose(before, *features[i], result.model));
    });
}

} // namespace

std::optional<Link> link_of(const Feature &feature) {
    const auto found = feature.type == "sketch" ? feature.params.find("linkedTo") : feature.params.end();
    if (found == feature.params.end())
        return std::nullopt;
    const auto *sketch = found->second.member("sketch"), *name = found->second.member("name");
    if (!sketch || !sketch->as<std::string>())
        return std::nullopt;
    return Link{*sketch->as<std::string>(), name && name->as<std::string>() ? *name->as<std::string>() : *sketch->as<std::string>()};
}

json::Value note_of(const std::string &sketch, const std::string &name) { return {json::Object{{"sketch", {sketch}}, {"name", {name}}}}; }

Sizes sizes_through(const Model &model, const Feature &sketch) {
    std::vector<std::set<std::string>> resized;
    std::set<std::string> seen;
    auto at = std::make_shared<const Feature>(sketch);
    while (link_of(*at) && seen.insert(at->id).second) {
        const auto source = source_of(model, *at);
        if (!source)
            return {};
        const auto now = made(*source, placement_in(*at));
        if (const auto *there = std::get_if<Made>(&now))
            resized.push_back(there->moved.resized);
        at = source;
    }
    Sizes sizes{at->formulas, at->tolerances};
    for (const auto &rules : resized)
        for (auto *kept : {&sizes.formulas, &sizes.tolerances})
            std::erase_if(*kept, [&](const auto &one) { return rules.contains(one.first); });
    return sizes;
}

std::variant<Applied, Refusal> place_instance(const Model &before, const Feature &instance, const json::Value &placement) {
    const auto source = source_of(before, instance);
    if (!source)
        return Refusal{"The source of this sketch is not in this project: unlink it to move it"};
    const auto there = made(*source, placement);
    if (const auto *why = std::get_if<std::string>(&there))
        return Refusal{*why};
    return with_feature(before, instance.id, [&](Applied &, auto &features, std::size_t i) {
        replace(features[i], [&](Feature &changed) { changed.params.insert_or_assign("placement", std::get<Made>(there).placement); });
    });
}

bool follow_links(const Model &before, Model &after) {
    if (before.parts == after.parts)
        return false;
    bool any = with_instances(after, [&](const Feature &instance) -> std::shared_ptr<const Feature> {
        if (source_of(after, instance) || !source_of(before, instance)) // one that was lost before stays an instance and says so
            return nullptr;
        return std::make_shared<const Feature>(let_loose(before, instance, after));
    });
    std::size_t sketches = 1;
    for (const auto &part : after.parts)
        sketches += part->features.size();
    auto was = before;
    for (std::size_t round = 0; round < sketches; ++round) { // an instance may be the source of the next one; a damaged file may have a ring
        const auto is = after;
        const bool changed = with_instances(after, [&](const Feature &instance) -> std::shared_ptr<const Feature> {
            const auto source = source_of(is, instance);
            if (!source || (!has_changed(was, is, source->id) && !has_changed(was, is, instance.id)))
                return nullptr;
            return made_anew(*source, instance);
        });
        if (!changed)
            break;
        any = true;
        was = is;
    }
    return any;
}

std::optional<Refusal> refuse_linked_edit(const Model &before, const Model &after) {
    if (before.parts == after.parts)
        return std::nullopt;
    for (const auto &part : after.parts)
        for (const auto &feature : part->features) {
            const auto link = link_of(*feature);
            const auto was = link ? feature_of(before, feature->id) : nullptr;
            const auto old = was && was != feature ? link_of(*was) : std::nullopt;
            if (!old || old->sketch != link->sketch)
                continue;
            if (feature->formulas.empty() && feature->tolerances.empty() && json::write({drawn_in(*was)}) == json::write({drawn_in(*feature)}))
                continue;
            const auto source = feature_of(before, link->sketch);
            return Refusal{"This sketch is linked to " + (source ? source->name + " in " + part_of(before, source->id)->name : link->name) +
                           ": change it there, or unlink it"};
        }
    return std::nullopt;
}

Linked linked_to(const Model &model, const std::string &sketch) {
    std::set<std::string> found{sketch};
    for (bool more = true; more;) {
        more = false;
        for (const auto &part : model.parts)
            for (const auto &feature : part->features)
                if (const auto link = link_of(*feature); link && found.contains(link->sketch))
                    more |= found.insert(feature->id).second;
    }
    Linked result;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->id != sketch && found.contains(feature->id)) {
                result.sketches.push_back(feature->id);
                if (result.parts.empty() || result.parts.back() != part)
                    result.parts.push_back(part);
            }
    return result;
}

json::Value link_view(const Model &model, const Feature &instance) {
    const auto link = *link_of(instance);
    json::Object view{{"sketch", {link.sketch}}, {"name", {link.name}}};
    if (const auto *kept = placement_in(instance).as<json::Object>()) {
        auto placement = *kept;
        placement.erase("face");
        view.emplace("placement", std::move(placement));
    }
    std::set<std::string> seen;
    auto root = source_of(model, instance);
    if (root) {
        const auto *part = part_of(model, root->id);
        view.insert_or_assign("name", json::Value{root->name});
        view.emplace("part", part->id);
        view.emplace("partName", part->name);
        while (seen.insert(root->id).second)
            if (const auto next = source_of(model, *root))
                root = next;
        view.emplace("root", root->id);
    }
    if (auto trouble = trouble_of(model, instance); !trouble.empty())
        view.emplace("problem", std::move(trouble));
    return {std::move(view)};
}

std::optional<json::Value> linked_view(const Model &model, const std::string &sketch) {
    const auto linked = linked_to(model, sketch);
    if (linked.sketches.empty())
        return std::nullopt;
    json::Array sketches, parts;
    for (const auto &id : linked.sketches)
        sketches.push_back({id});
    for (const auto &part : linked.parts)
        parts.push_back({json::Object{{"id", {part->id}}, {"name", {part->name}}}});
    return json::Value{json::Object{{"sketches", {std::move(sketches)}}, {"parts", {std::move(parts)}}}};
}

std::vector<Command> link_commands() { return {{"unlink_sketch", &unlink_sketch}}; }

} // namespace core::attach
