/**
 * @file
 * From what a document says to shapes.
 */
#include "core/bodies.h"

#include "core/eval/evaluator.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

std::optional<kernel::Result<std::shared_ptr<const eval::Solid>>> core::solid(const Model &model, std::string_view body) {
    return solid(eval::plan_of(model, body), body);
}

std::optional<kernel::Result<std::shared_ptr<const eval::Solid>>> core::solid(const eval::Plan &plan, std::string_view body) {
    using Made = kernel::Result<std::shared_ptr<const eval::Solid>>;
    const auto results = eval::evaluate(plan, {eval::shared_cache()});
    const auto *made = results ? results->body(body) : nullptr;
    if (!made)
        return std::nullopt;
    for (const auto &step : made->steps)
        if (step.failure)
            return Made(*step.failure);
    if (made->solid && made->solid->mesh)
        return Made(kernel::Failure{kernel::Error::bad_input, NO_EXACT_FACES});
    return made->solid ? std::optional(Made(made->solid)) : std::nullopt;
}

std::optional<kernel::Result<kernel::Shape>> core::shape(const Model &model, std::string_view body) {
    const auto made = solid(model, body);
    if (!made)
        return std::nullopt;
    return *made ? kernel::Result<kernel::Shape>((**made)->shape) : kernel::Result<kernel::Shape>(made->failure());
}

std::string core::body_name(const Model &model, const std::string &id, const std::string &own, const std::string &part) {
    if (!own.empty())
        return own;
    const auto found = std::find_if(model.parts.begin(), model.parts.end(), [&](const auto &one) { return one->id == part; });
    return found == model.parts.end() ? id : (*found)->name;
}
