/**
 * @file
 * The named features of a part, and their edges in a sketch (R-SKT-037).
 */
#include "core/attach/named_features.h"

#include "core/attach/attachment.h"
#include "core/attach/projection.h"
#include "core/eval/plan.h"
#include "core/sketch/args.h"
#include "core/sketch/edit.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {
namespace {

using sketch_args::Changed;
using sketch_args::Outcome;
using sketch_args::problem;
using sketch_args::text;

/** Types whose steps are always listed, whatever they are called (C2). */
bool is_always_named(std::string_view type) { return type == "hole" || type == "slot" || type == "pattern"; }

/** Types that make no edges of a body. */
bool makes_no_edges(std::string_view type) { return type == "sketch" || type == "plane"; }

/** How many of it a step makes: its positions or its regions, as far as more than one. */
std::size_t count_of(const Feature &feature) {
    for (const char *name : {"positions", "regions"})
        if (const auto found = feature.params.find(name); found != feature.params.end())
            if (const auto *list = found->second.as<json::Array>())
                return list->size();
    return 1;
}

/** Whether a sketch has entities that a feature put there. */
bool has_feature(const sketch::Sketch &sketch, const std::string &feature) {
    return std::any_of(sketch.entities.begin(), sketch.entities.end(), [&](const sketch::Entity &entity) { return entity.source && entity.source->named == feature; });
}

/** The edges of a feature as project_edges takes them; empty when it has none that keep a name. */
std::vector<Edge> named_edges(const Model &model, const std::string &feature, const Bodies &bodies) {
    std::vector<Edge> edges;
    for (const auto &[body_id, numbers] : edges_of_feature(model, feature, bodies)) {
        const auto body = bodies(body_id);
        for (const auto number : numbers)
            if (auto name = body->name_of(kernel::Part::edge, number, body_id))
                edges.push_back(std::move(*name));
    }
    return edges;
}

/** The feature of a part that a sketch may take; null with the reason when it is none. */
const Feature *offered(const Model &model, const std::string &sketch, const std::string &id, std::string &why) {
    const auto *owner = part_of(model, id);
    if (!owner) {
        why = "There is no feature " + id + ".";
        return nullptr;
    }
    const auto list = named_features(model, *owner, sketch);
    if (std::none_of(list.begin(), list.end(), [&](const NamedFeature &one) { return one.id == id; })) {
        why = depends_on(model, id, sketch) ? "This feature is built from this sketch" : "This feature has no name of its own to project it by";
        return nullptr;
    }
    for (const auto &feature : owner->features)
        if (feature->id == id)
            return feature.get();
    return nullptr;
}

/** Projects all edges of a named feature into a sketch, or takes out what it put there, as one step (C5). */
Outcome project_feature(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature"), &named = text(args, "named");
    const bool on = *args.member("on")->as<bool>();
    return sketch_commands::with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        std::string why;
        const auto *feature = offered(before, id, named, why);
        if (!feature)
            return Refusal{why};
        if (!on) {
            sketch::Edited out{was};
            std::vector<std::string> ids;
            for (const auto &entity : was.entities)
                if (entity.source && entity.source->named == named)
                    ids.push_back(entity.id);
            if (ids.empty())
                return Refusal{"Nothing of " + feature->name + " is in this sketch"};
            sketch::drop(out, ids);
            return std::move(out.sketch);
        }
        if (has_feature(was, named))
            return Refusal{feature->name + " is in this sketch already"};
        const auto bodies = bodies_of(before);
        const auto edges = named_edges(before, named, bodies);
        if (edges.empty())
            return Refusal{feature->name + " has no edges that HackCAD can keep track of"};
        auto made = project(was, place_of(before, *feature_of(before, id)).face.plane, edges, bodies);
        if (auto *problem_text = std::get_if<std::string>(&made))
            return Refusal{std::move(*problem_text)};
        auto &projected = std::get<Projected>(made);
        for (auto &entity : projected.sketch.entities) // what is new; the points of a spline have no source, the spline has
            if (entity.source && !was.find(entity.id))
                entity.source->named = named;
        return std::move(projected.sketch);
    });
}

} // namespace

std::string automatic_name(const Feature &feature) {
    std::string name = feature.type;
    std::replace(name.begin(), name.end(), '_', '-');
    if (!name.empty())
        name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
    const auto dash = feature.id.rfind('-');
    return dash == std::string::npos ? name : name + " " + feature.id.substr(dash + 1);
}

std::vector<NamedFeature> named_features(const Model &model, const Part &part, const std::string &sketch) {
    std::vector<NamedFeature> list;
    const auto built = part.marker.value_or(part.features.size());
    for (std::size_t i = 0; i < part.features.size() && i < built; ++i) {
        const auto &feature = *part.features[i];
        if (feature.suppressed || makes_no_edges(feature.type) || feature.id == sketch || depends_on(model, feature.id, sketch))
            continue;
        if (!is_always_named(feature.type) && feature.name == automatic_name(feature))
            continue;
        const auto count = count_of(feature);
        list.push_back({feature.id, count > 1 ? feature.name + " (" + std::to_string(count) + ")" : feature.name});
    }
    return list;
}

std::vector<FeatureEdges> edges_of_feature(const Model &model, const std::string &feature, const Bodies &bodies) {
    std::vector<FeatureEdges> all;
    for (const auto &planned : eval::plan_of(model).bodies) {
        const auto &steps = planned.steps;
        const auto own = std::find_if(steps.begin(), steps.end(), [&](const eval::Step &step) { return step.id == feature; });
        if (own == steps.end())
            continue;
        const auto body = bodies(planned.id);
        if (!body)
            continue;
        // The step that made a face last: the latest of those its names begin with; -1 when none.
        const auto &faces = body->index.faces();
        const auto made_by = [&](std::uint32_t face) {
            long latest = -1;
            if (face < 1 || face > faces.size())
                return latest;
            for (const auto &name : faces[face - 1])
                for (std::size_t i = 0; i < steps.size(); ++i)
                    if (name.starts_with(steps[i].id + "/"))
                        latest = std::max(latest, static_cast<long>(i));
            return latest;
        };
        // An edge is the work of the later of its two faces: the rim of a hole is the hole's, not the block's.
        const auto wanted = static_cast<long>(own - steps.begin());
        FeatureEdges found{planned.id, {}};
        const auto &edges = body->index.anatomy().edges;
        for (std::uint32_t i = 1; i <= edges.size(); ++i)
            if (!body->index.is_seam(i) && std::max(made_by(edges[i - 1].first), made_by(edges[i - 1].second)) == wanted)
                found.numbers.push_back(i);
        if (!found.numbers.empty())
            all.push_back(std::move(found));
    }
    return all;
}

std::vector<Command> named_feature_commands() { return {{"project_feature", &project_feature, &always_needs_bodies}}; }

json::Value read_named_features(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &id = text(args, "sketch");
    const auto was = sketch_commands::read(*model, id);
    if (const auto *refused = std::get_if<Refusal>(&was))
        return problem(refused->reason);
    const auto &drawn = std::get<sketch::Sketch>(was);
    const Part *chosen = nullptr;
    if (const auto *part = args.member("part")) {
        for (const auto &one : model->parts)
            if (one->id == *part->as<std::string>())
                chosen = one.get();
    } else if (const auto *body = args.member("body")) {
        chosen = part_of(*model, *body->as<std::string>());
    }
    if (!chosen)
        return problem("There is no such part.");
    json::Array parts, features;
    for (const auto &one : model->parts)
        parts.push_back({json::Object{{"id", {one->id}}, {"name", {one->name}}}});
    for (const auto &[feature, label] : named_features(*model, *chosen, id))
        features.push_back({json::Object{{"feature", {feature}}, {"label", {label}}, {"ticked", {has_feature(drawn, feature)}}}});
    return {json::Object{{"parts", {std::move(parts)}}, {"part", {chosen->id}}, {"features", {std::move(features)}}}};
}

json::Value read_feature_edges(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &feature = text(args, "feature");
    if (!feature_of(*model, feature))
        return problem("There is no feature " + feature + ".");
    json::Array bodies;
    for (const auto &[body, numbers] : edges_of_feature(*model, feature, bodies_of(*model))) {
        json::Array edges;
        for (const auto number : numbers)
            edges.push_back({static_cast<double>(number)});
        bodies.push_back({json::Object{{"body", {body}}, {"edges", {std::move(edges)}}}});
    }
    return {json::Object{{"bodies", {std::move(bodies)}}}};
}

} // namespace core::attach
