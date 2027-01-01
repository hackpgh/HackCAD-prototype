/**
 * @file
 * The views for repairing a sketch.
 */
#include "core/attach/repair.h"

#include "core/attach/projection.h"
#include "core/attach/views.h"
#include "core/naming/words.h"
#include "core/sketch/sketch.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {
namespace {

using kernel::Part;

/** The name of a step that may be gone. */
std::string step_name(const Model &model, const std::string &id) {
    const auto feature = feature_of(model, id);
    return feature ? feature->name : naming::words_for_step(id);
}

/** A part that cannot be found, with what is known of it; `from` is the attachment that names a face. */
json::Object row(const Model &model, Part kind, const PartName &name, const Found &found, const json::Value *from) {
    using State = naming::Outcome::State;
    const auto maker = step_name(model, name.feature);
    const bool is_there = found.body && found.outcome.state == State::found; // and of no use as it is now
    json::Object result{{"kind", {std::string(naming::name(kind))}},
                        {"what", {naming::words(kind, name.path)}},
                        {"maker", {maker}},
                        {"state", {std::string(naming::name(is_there ? State::lost : found.outcome.state))}}};
    if (!found.body)
        result.emplace("reason", maker + ", which made this " + naming::name(kind) +
                                     (feature_of(model, name.feature) ? ", has no shape" : ", was deleted"));
    else if (is_there)
        result.emplace("reason", "It is still there, but has another form now");
    if (name.seen)
        result.emplace("place", to_json(name.seen->looks.centre));
    json::Array candidates;
    for (const auto &one : found.outcome.candidates) {
        const auto called = found.body->name_of(kind, one.number, name.feature);
        const auto looks = called ? found.body->looks(kind, {one.number}, called->path) : nullptr;
        if (!looks)
            continue;
        json::Object candidate{{"body", {name.feature}},
                               {"number", {static_cast<double>(one.number)}},
                               {"what", {naming::words(kind, called->path)}},
                               {"score", {one.score}},
                               {"place", to_json(looks->looks.centre)}};
        if (kind == Part::face) {
            json::Object attachment{{"face", to_json(*called)}};
            for (const char *kept : {"at", "shift"})
                if (const auto *its = from ? from->member(kept) : nullptr)
                    attachment.emplace(kept, *its);
            candidate.emplace("attachment", json::Value{std::move(attachment)});
        } else {
            candidate.emplace("edge", to_json(*called));
        }
        candidates.push_back({std::move(candidate)});
    }
    result.emplace("candidates", json::Value{std::move(candidates)});
    return result;
}

/** The sources that a sketch has lost. Of a spline, which is many entities, one. */
std::vector<const sketch::Entity *> lost_sources(const sketch::Sketch &sketch) {
    std::vector<const sketch::Entity *> result;
    for (const auto &entity : sketch.entities)
        if (entity.source && entity.source->lost)
            result.push_back(&entity);
    return result;
}

} // namespace

json::Value read_repair(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &id = *args.member("feature")->as<std::string>();
    const auto feature = feature_of(*model, id);
    if (!feature || feature->type != "sketch")
        return {json::Object{{"problem", {"There is no sketch " + id + "."}}}};
    json::Array missing;
    const auto attachment = feature->params.find("attachment");
    if (feature->params.contains("lastPlane") && attachment != feature->params.end()) {
        const auto *whole = attachment->second.member("datum") ? attachment->second.member("datum") : attachment->second.member("blank");
        if (whole && whole->as<std::string>()) {
            const auto plane = step_name(*model, *whole->as<std::string>());
            missing.push_back({json::Object{{"kind", {"face"}}, {"what", {plane}}, {"maker", {plane}}, {"state", {"lost"}},
                                            {"reason", {plane + " was deleted"}}, {"candidates", {json::Array{}}}}});
        }
        if (const auto face = part_name_from(attachment->second.member("face")))
            missing.push_back({row(*model, Part::face, *face, find_face(*model, attachment->second), &attachment->second)});
    }
    if (const auto read = sketch::from_json(feature->params); std::holds_alternative<sketch::Sketch>(read)) {
        const auto bodies = bodies_of(*model);
        for (const auto *entity : lost_sources(std::get<sketch::Sketch>(read))) {
            const Edge edge{entity->source->feature, entity->source->path, entity->source->seen};
            Found found;
            if ((found.body = bodies(edge.feature)))
                found.outcome = found.body->find(Part::edge, edge);
            auto one = row(*model, Part::edge, edge, found, nullptr);
            one.emplace("entity", entity->id);
            missing.push_back({std::move(one)});
        }
    }
    return {json::Object{{"feature", {id}}, {"name", {feature->name}}, {"missing", {std::move(missing)}}}};
}

json::Value sketches_to_check(const Model &model) {
    json::Array result;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (feature->type != "sketch")
                continue;
            std::size_t edges = 0;
            if (const auto entities = feature->params.find("entities"); entities != feature->params.end())
                if (const auto *list = entities->second.as<json::Array>())
                    for (const auto &entity : *list)
                        if (const auto *source = entity.member("source"); source && source->member("lost"))
                            ++edges;
            const bool face = feature->params.contains("lastPlane");
            if (!face && edges == 0)
                continue;
            const auto of_edges = edges == 1 ? std::string("1 edge that it follows") : std::to_string(edges) + " edges that it follows";
            const auto reason = !face        ? of_edges + " cannot be found."
                                : edges == 0 ? "What it lies on cannot be found."
                                             : "What it lies on cannot be found, and neither can " + of_edges + ".";
            result.push_back({json::Object{{"id", {feature->id}}, {"name", {feature->name}}, {"part", {part->id}}, {"reason", {reason}}}});
        }
    return {std::move(result)};
}

} // namespace core::attach
