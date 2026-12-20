/**
 * @file
 * Edge profiles (R-FEAT-026).
 */
#include "core/eval/model_edge_profiles.h"

#include "core/attach/attachment.h"
#include "core/eval/model_steps.h"
#include "core/features/extrude.h"
#include "core/features/fits.h"
#include "core/json.h"
#include "core/kernel/edge_profiles.h"
#include "core/kernel/history.h"
#include "core/naming/names.h"
#include "core/naming/reference.h"
#include "core/naming/words.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval::model_edge_profiles {

using kernel::Error;
using kernel::Failure;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::value;

namespace {

/** Whether a parameter is true. */
bool yes(const json::Object &params, std::string_view name) {
    const auto found = params.find(std::string(name));
    const auto *on = found == params.end() ? nullptr : found->second.as<bool>();
    return on && *on;
}

/** The names of the regions the feature names, else of all regions of the sketch; empty when it has none. */
json::Array region_names(const core::Feature &feature, const core::Feature &drawing) {
    if (const auto wanted = feature.params.find("regions"); wanted != feature.params.end())
        if (const auto *names = wanted->second.as<json::Array>(); names && !names->empty())
            return *names;
    json::Array names;
    const auto read = sketch::from_json(drawing.params);
    if (const auto *drawn = std::get_if<sketch::Sketch>(&read))
        for (const auto &region : sketch::regions(*drawn).list)
            names.emplace_back(region.name);
    return names;
}

/** The numbers of the picked edges on the body they are on now. */
kernel::Result<std::vector<std::uint32_t>> edges_on(const naming::Index &index, const std::string &paths) {
    const auto read = json::parse(paths);
    const auto *list = read ? read->as<json::Array>() : nullptr;
    if (!list || list->empty())
        return Failure{Error::bad_input, "No edge is chosen."};
    std::vector<std::uint32_t> edges;
    for (const auto &entry : *list) {
        const auto *path = entry.as<std::string>();
        if (!path)
            return Failure{Error::bad_input, "An edge is not named."};
        const auto outcome = naming::resolve(index, {kernel::Part::edge, *path, {}, naming::Takes::several});
        if (!outcome)
            return outcome.failure();
        if (outcome->state == naming::Outcome::State::lost || outcome->numbers.empty())
            return Failure{Error::lost_reference, "The edge " + naming::words(kernel::Part::edge, *path) + " is not there any longer."};
        for (const auto number : outcome->numbers)
            if (std::find(edges.begin(), edges.end(), number) == edges.end())
                edges.push_back(number);
    }
    return edges;
}

/** A failure about a corner, with the corner in words (R-FEAT-026 C6). */
Failure told(Failure failure, const naming::Index &index) {
    if (failure.error != Error::corner_too_tight)
        return failure;
    const auto path = failure.part == 0 ? std::string() : index.path(kernel::Part::edge, failure.part);
    failure.reason = "Profile too wide for this corner: " +
                     (path.empty() ? std::string("this corner") : naming::words(kernel::Part::edge, path)) + ". " + failure.reason;
    return failure;
}

} // namespace

kernel::Result<Solid> edge_profile(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto *solid = model_steps::solid_of(inputs, reference(step, "edgesBody"), reference(step, "edgesAfter"));
    if (!solid)
        return Failure{Error::lost_reference, "The body of the edges is not there."};
    const auto index = naming::Index::of(solid->shape, std::make_shared<const naming::FaceNames>(solid->faces));
    if (!index)
        return index.failure();
    const auto edges = edges_on(*index, reference(step, "edges"));
    if (!edges)
        return edges.failure();
    // The gap makes the tool larger for a cut and smaller for what goes in (C4).
    const double gap = value(step, "gap");
    kernel::EdgeRun how{.edges = *edges,
                        .upside_down = reference(step, "upsideDown") == "yes",
                        .other_side = reference(step, "otherSide") == "yes",
                        .inset = value(step, "inset"),
                        .grow = reference(step, "operation") == "cut" ? gap : -gap};
    const auto regions = model_steps::regions_from(reference(step, "regions"), kernel::Plane{});
    if (regions.empty())
        return Failure{Error::open_profile, "This profile is open: close it or use Sweep."};
    std::optional<features::Named> all;
    for (const auto &region : regions) {
        const auto made = kernel::along_edges(solid->shape, region.profile, how);
        if (!made)
            return told(made.failure(), *index);
        for (const auto &chain : *made) {
            features::Named one{chain.shape, features::names(chain, step.id, region.name, region.pieces)};
            if (!all) {
                all = std::move(one);
                continue;
            }
            const auto both = kernel::combine_traced(kernel::Boolean::join, all->shape, one.shape);
            if (!both)
                return both.failure();
            all = features::Named{both->shape, naming::follow(both->faces, {&all->faces, &one.faces})};
        }
    }
    if (!all)
        return Failure{Error::bad_input, "No edge is chosen."};
    return model_steps::combined(inputs, *all);
}

void read_edge_profile(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    const auto drawing = model_steps::drawing_of(step, model, text_of(params, "sketch"));
    if (!drawing)
        return;
    const auto given = params.find("edges");
    const auto *list = given == params.end() ? nullptr : given->second.as<json::Array>();
    if (!list || list->empty())
        return refuse(step, Error::bad_input, "No edge is chosen.");
    json::Array paths;
    std::string body;
    for (const auto &edge : *list) {
        const auto name = core::attach::part_name_from(&edge);
        if (!name)
            return refuse(step, Error::bad_input, "An edge is not {feature, path}.");
        if (body.empty())
            body = name->feature;
        if (name->feature != body)
            return refuse(step, Error::bad_input, "Its edges are on more than one body.");
        paths.emplace_back(name->path);
    }
    step.references["edgesBody"] = body;
    step.references["edges"] = json::write(json::Value{std::move(paths)});

    const auto *operation = text_of(params, "operation");
    step.references["operation"] = operation ? *operation : "new_body";
    if (step.references["operation"] != "new_body") {
        if (!text_of(params, "body"))
            step.references["body"] = body;
        else
            model_steps::take_body(step, params, plan, part);
    }
    // The edges are found as their body was where the feature is in the history, not as later steps left it.
    if (body != reference(step, "body")) {
        if (auto after = model_steps::last_before(plan, model, body, feature); !after.empty()) {
            step.references["edgesAfter"] = after;
            if (std::find(step.after.begin(), step.after.end(), after) == step.after.end())
                step.after.push_back(std::move(after));
        } else {
            model_steps::use(step, plan, body);
        }
    }
    const auto names = region_names(feature, *drawing);
    if (names.empty())
        return refuse(step, Error::open_profile, "This profile is open: close it or use Sweep.");
    auto regions = model_steps::regions_json(step, *drawing, names);
    if (!regions.as<json::Array>())
        return;
    step.references["regions"] = json::write(regions);
    if (yes(params, "upsideDown"))
        step.references["upsideDown"] = "yes";
    if (yes(params, "otherSide"))
        step.references["otherSide"] = "yes";
    if (const auto *fit_name = text_of(params, "fit"); fit_name && *fit_name != "none") {
        const auto fit = features::fit_named(*fit_name);
        if (!fit)
            return refuse(step, Error::bad_input, "There is no fit " + *fit_name + ".");
        step.references["fit"] = std::string(features::name(*fit));
        const core::Part *in = nullptr;
        for (const auto &one : model.parts)
            if (one->id == part)
                in = one.get();
        if (!step.values.contains("gap"))
            step.values["gap"] = features::gap_of(model, in, *fit).value;
    }
}

} // namespace eval::model_edge_profiles
