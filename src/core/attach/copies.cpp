#include "core/attach/copies.h"

#include "core/attach/commands.h"
#include "core/attach/overlays.h"
#include "core/attach/projection.h"
#include "core/command_support.h"
#include "core/project_commands.h"
#include "core/sketch/commands.h"
#include "core/sketch/overlay.h"
#include "core/sketch/placed.h"
#include "core/sketch/sizes.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {
namespace {

using namespace command_support;
using project_commands::replace;

json::Value pair_of(const std::array<double, 2> &at) { return {json::Array{{at[0]}, {at[1]}}}; }

std::array<double, 2> pair_from(const json::Value *value) {
    const auto *list = value ? value->as<json::Array>() : nullptr;
    if (!list || list->size() != 2 || !(*list)[0].as<double>() || !(*list)[1].as<double>())
        return {0, 0};
    return {*(*list)[0].as<double>(), *(*list)[1].as<double>()};
}

sketch::Spot spot_from(const json::Value *value) {
    const auto *name = value ? value->as<std::string>() : nullptr;
    for (const auto spot : {sketch::Spot::start, sketch::Spot::end, sketch::Spot::center})
        if (name && *name == sketch::name_of(spot))
            return spot;
    return sketch::Spot::whole;
}

/** Where the anchor of a copy is in its source (R-SKT-039 C2); the refusal when it names nothing there. */
std::variant<std::array<double, 2>, Refusal> anchor_in(const sketch::Sketch &source, const json::Value *anchor) {
    const auto *kind = anchor ? anchor->member("kind") : nullptr;
    const std::string said = kind && kind->as<std::string>() ? *kind->as<std::string>() : "origin";
    if (said == "origin")
        return sketch::origin_of(source);
    if (said == "outline")
        return sketch::outline_centre(source);
    const auto *entity = anchor->member("entity");
    const auto id = entity && entity->as<std::string>() ? *entity->as<std::string>() : std::string();
    const auto spot = said == "centre" ? sketch::Spot::center : spot_from(anchor->member("spot"));
    if (const auto at = sketch::position(source, {id, spot}))
        return *at;
    return Refusal{"`args.anchor` names no point of the sketch: " + id};
}

/** The placement as `args` give it: position, quarter turns and mirror. */
sketch::Placement placement_of(const json::Value &args, const std::array<double, 2> &anchor) {
    const auto *turns = args.member("rotation");
    const auto *mirrored = args.member("mirrored");
    return {anchor, pair_from(args.member("position")), turns && turns->as<double>() ? static_cast<int>(*turns->as<double>()) : 0,
            mirrored && mirrored->as<bool>() && *mirrored->as<bool>()};
}

/** The five fields of a placement as a copy keeps them (R-SKT-039 C5). */
json::Value placement_json(const json::Value &face, const json::Value *anchor, const sketch::Placement &placement) {
    json::Object where{{"kind", {std::string("origin")}}};
    if (anchor)
        if (const auto *fields = anchor->as<json::Object>())
            where = *fields;
    where.insert_or_assign("at", pair_of(placement.anchor));
    return {json::Object{{"face", face},
                         {"anchor", {std::move(where)}},
                         {"position", pair_of(placement.position)},
                         {"rotation", {static_cast<double>(placement.turns)}},
                         {"mirrored", {placement.mirrored}}}};
}

/** A new sketch from another one, on a face, placed and independent of it (R-SKT-039 C1, C6 to C8). */
Outcome copy_sketch(const Model &before, const json::Value &args) {
    const auto &from = text(args, "from");
    const auto found = sketch_args::find_sketch(before, from);
    if (!found.feature)
        return project_commands::unknown("from", from);
    auto read = sketch_commands::read(before, from);
    if (auto *refused = std::get_if<Refusal>(&read))
        return std::move(*refused);
    auto source = sketch::without_overlays(std::get<sketch::Sketch>(read)); // a reference stays with the sketch it helps in
    std::vector<std::string> projected; // they become ordinary locked shapes (C8)
    for (const auto &entity : source.entities)
        if (entity.reference && (entity.source || entity.kind == sketch::Kind::line)) // a centre line has no source
            projected.push_back(entity.id);
    if (!projected.empty()) {
        auto broken = break_link(source, projected);
        if (const auto *why = std::get_if<std::string>(&broken))
            return Refusal{*why};
        source = std::get<sketch::Sketch>(std::move(broken));
    }
    const auto anchor = anchor_in(source, args.member("anchor"));
    if (const auto *refused = std::get_if<Refusal>(&anchor))
        return *refused;
    const auto placement = placement_of(args, std::get<std::array<double, 2>>(anchor));
    auto moved = sketch::moved(source, sketch::rigid_of(placement));
    if (const auto *why = std::get_if<std::string>(&moved))
        return Refusal{*why};
    if (auto refused = attachment_problem(before, args))
        return *refused;
    const auto &copy = std::get<sketch::Moved>(moved);
    return with_part(before, text(args, "part"), [&](Applied &result, std::size_t i) {
        const auto number = next_number(result.model, "sketch");
        Feature feature{"sketch-" + number, "sketch", "Sketch " + number, sketch::to_json(copy.sketch)};
        feature.params.emplace("attachment", *args.member("attachment"));
        feature.params.emplace("placement", placement_json(*args.member("attachment"), args.member("anchor"), placement));
        feature.params.emplace("copiedFrom", json::Value{json::Object{{"sketch", {from}}, {"name", {found.feature->name}}}});
        sketch_commands::Kept kept; // the parameter names stay with the sizes they gave (C8)
        for (const auto &[rule, formula] : found.feature->formulas)
            if (!copy.resized.contains(rule))
                kept.emplace(rule, formula);
        feature.tolerances = found.feature->tolerances;
        std::erase_if(feature.tolerances, [&](const auto &one) { return copy.resized.contains(one.first); });
        sketch_commands::keep_formulas(feature, copy.sketch, kept);
        result.name = feature.name;
        append(result, i, std::move(feature));
    });
}

/** Puts a copy elsewhere on its face: another position, turn or mirror, from the placement it keeps (R-SKT-039 C5). */
Outcome place_copy(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    if (const auto refused = not_of_type(before, id, "sketch", "a sketch"))
        return *refused;
    const auto feature = sketch_args::find_sketch(before, id).feature;
    const auto kept = feature->params.find("placement");
    if (kept == feature->params.end())
        return Refusal{"This sketch was not placed as a copy"};
    const auto &was = kept->second;
    const auto anchor = pair_from(was.member("anchor") ? was.member("anchor")->member("at") : nullptr);
    const auto old = placement_of(was, anchor);
    auto wanted = old;
    if (args.member("position"))
        wanted.position = pair_from(args.member("position"));
    if (const auto *turns = args.member("rotation"))
        wanted.turns = static_cast<int>(*turns->as<double>());
    if (const auto *mirrored = args.member("mirrored"))
        wanted.mirrored = *mirrored->as<bool>();
    auto read = sketch_commands::read(before, id);
    if (auto *refused = std::get_if<Refusal>(&read))
        return std::move(*refused);
    const auto move = sketch::then(sketch::inverse(sketch::rigid_of(old)), sketch::rigid_of(wanted));
    auto moved = sketch::moved(std::get<sketch::Sketch>(read), move);
    if (const auto *why = std::get_if<std::string>(&moved))
        return Refusal{*why};
    auto &copy = std::get<sketch::Moved>(moved);
    auto held = with_overlays_held(std::get<sketch::Sketch>(read), copy.sketch, move.mirrors());
    if (const auto *why = std::get_if<std::string>(&held))
        return Refusal{*why};
    copy.sketch = std::get<sketch::Sketch>(std::move(held));
    return with_feature(before, id, [&](Applied &, auto &features, std::size_t i) {
        replace(features[i], [&](Feature &changed) {
            changed = sketch_commands::with_drawing(changed, copy.sketch);
            sketch_commands::Kept gone;
            for (const auto &rule : copy.resized)
                gone.emplace(rule, std::nullopt);
            std::erase_if(changed.tolerances, [&](const auto &one) { return copy.resized.contains(one.first); });
            sketch_commands::keep_formulas(changed, copy.sketch, gone);
            changed.params.insert_or_assign("placement", placement_json(*was.member("face"), was.member("anchor"), wanted));
        });
    });
}

/** Gives a sketch the tags that the Sketches panel filters by (R-SKT-038 C4): trimmed, each once, in their order. */
Outcome tag_sketch(const Model &before, const json::Value &args) {
    if (const auto refused = not_of_type(before, text(args, "feature"), "sketch", "a sketch"))
        return *refused;
    json::Array tags;
    std::set<std::string> seen;
    for (const auto &one : *args.member("tags")->as<json::Array>()) {
        auto tag = *one.as<std::string>();
        const auto first = tag.find_first_not_of(" \t"), last = tag.find_last_not_of(" \t");
        tag = first == std::string::npos ? std::string() : tag.substr(first, last - first + 1);
        if (!tag.empty() && seen.insert(tag).second)
            tags.push_back({std::move(tag)});
    }
    return with_feature(before, text(args, "feature"), [&](Applied &, auto &features, std::size_t i) {
        replace(features[i], [&](Feature &feature) {
            if (tags.empty())
                feature.params.erase("tags");
            else
                feature.params.insert_or_assign("tags", json::Value{tags});
        });
    });
}

/** A short text that changes when what a thumbnail shows changes (R-SKT-038 C5): a hash of the entities. */
std::string key_of(const Feature &sketch) {
    const auto found = sketch.params.find("entities");
    const auto written = found == sketch.params.end() ? std::string() : json::write(found->second);
    std::uint64_t hash = 14695981039346656037ULL; // FNV-1a, the same on every computer
    for (const unsigned char c : written)
        hash = (hash ^ c) * 1099511628211ULL;
    char text[17];
    std::snprintf(text, sizeof text, "%016llx", static_cast<unsigned long long>(hash));
    return text;
}

} // namespace

std::vector<Command> copy_commands() {
    return {{"copy_sketch", &copy_sketch, &attached_to_a_face}, {"place_copy", &place_copy}, {"tag_sketch", &tag_sketch}};
}

int uses_of(const Model &model, const std::string &sketch) {
    int count = 0;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->id != sketch && uses(*feature, sketch))
                ++count;
    return count;
}

json::Value read_sketches(const Session &session, const json::Value &) {
    const auto model = session.document().snapshot();
    json::Array list;
    for (const auto &part : model->parts)
        for (const auto &feature : part->features) {
            if (feature->type != "sketch")
                continue;
            json::Object one{{"id", {feature->id}},
                             {"name", {feature->name}},
                             {"part", {part->id}},
                             {"partName", {part->name}},
                             {"uses", {static_cast<double>(uses_of(*model, feature->id))}},
                             {"key", {key_of(*feature)}},
                             {"tags", {json::Array{}}}};
            for (const char *name : {"tags", "copiedFrom"})
                if (const auto found = feature->params.find(name); found != feature->params.end())
                    one.insert_or_assign(name, found->second);
            list.push_back({std::move(one)});
        }
    return {json::Object{{"sketches", {std::move(list)}}}};
}

} // namespace core::attach
