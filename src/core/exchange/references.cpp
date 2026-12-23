#include "core/exchange/references.h"

#include "core/eval/model_imports.h"
#include "core/eval/plan.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace core::exchange {
namespace {

/** Whether a model has a feature that `wanted` takes: most have none, and the rules then cost nothing. */
template <typename Wanted> bool has_feature(const Model &model, Wanted wanted) {
    return std::any_of(model.parts.begin(), model.parts.end(),
                       [&](const auto &part) { return std::any_of(part->features.begin(), part->features.end(), [&](const auto &feature) { return wanted(*feature); }); });
}

/** Whether a model has a reference: a file's or a library part's (R-LIB-004 C2). */
bool has_reference(const Model &model) {
    return has_feature(model, [](const Feature &feature) {
        if (feature.type != "import" && feature.type != "library_part")
            return false;
        const auto as = feature.params.find("as");
        const auto *text = as == feature.params.end() ? nullptr : as->second.template as<std::string>();
        return text && *text == "reference";
    });
}

/** The steps that change, copy or misuse a reference, each with that reference. */
std::set<std::string> offenders(const Model &model) {
    std::set<std::string> result;
    const auto plan = eval::plan_of(model);
    std::map<std::string, bool> meshes; // each reference, and whether it has only triangles
    for (const auto &body : plan.bodies)
        if (eval::model_imports::is_reference(body))
            meshes.emplace(body.id, eval::model_imports::is_mesh(body));
    for (const auto &body : plan.bodies) {
        if (meshes.contains(body.id)) {
            for (std::size_t i = 1; i < body.steps.size(); ++i)
                result.insert(body.steps[i].id + "@" + body.id);
            if (!body.merged_into.empty())
                result.insert(body.merged_into + "@" + body.id);
            continue;
        }
        for (const auto &step : body.steps)
            for (const auto &used : step.uses)
                if (const auto found = meshes.find(used); found != meshes.end() && (found->second || step.type == "mirror" || step.type == "combine"))
                    result.insert(step.id + "@" + used);
    }
    return result;
}

} // namespace

std::vector<std::string> references(const Model &model) {
    std::vector<std::string> result;
    if (has_reference(model))
        for (const auto &body : eval::plan_of(model).bodies)
            if (eval::model_imports::is_reference(body))
                result.push_back(body.id);
    return result;
}

std::vector<std::string> left_out(const Model &model) {
    std::vector<std::string> result;
    if (has_reference(model) || has_feature(model, [](const Feature &feature) { return feature.type == "library_part"; }))
        for (const auto &body : eval::plan_of(model).bodies)
            if (eval::model_imports::is_left_out(body))
                result.push_back(body.id);
    return result;
}

std::optional<Refusal> refuse_changed_reference(const Model &before, const Model &after) {
    if (!has_reference(after))
        return {};
    const auto now = offenders(after);
    if (now.empty())
        return {};
    const auto had = offenders(before);
    if (std::includes(had.begin(), had.end(), now.begin(), now.end()))
        return {};
    return Refusal{std::string(REFERENCES_STAY) + ": a reference is moved, hidden or removed. Import the file as a part to work on it."};
}

} // namespace core::exchange
