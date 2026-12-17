/**
 * @file
 * From what a document says to shapes.
 */
#include "core/bodies.h"

#include "core/eval/evaluator.h"

#include <memory>
#include <optional>
#include <string_view>

std::optional<kernel::Result<std::shared_ptr<const eval::Solid>>> core::solid(const Model &model, std::string_view body) {
    using Made = kernel::Result<std::shared_ptr<const eval::Solid>>;
    const auto results = eval::evaluate(eval::plan_of(model, body), {eval::shared_cache()});
    const auto *made = results ? results->body(body) : nullptr;
    if (!made)
        return std::nullopt;
    for (const auto &step : made->steps)
        if (step.failure)
            return Made(*step.failure);
    return made->solid ? std::optional(Made(made->solid)) : std::nullopt;
}

std::optional<kernel::Result<kernel::Shape>> core::shape(const Model &model, std::string_view body) {
    const auto made = solid(model, body);
    if (!made)
        return std::nullopt;
    return *made ? kernel::Result<kernel::Shape>((**made)->shape) : kernel::Result<kernel::Shape>(made->failure());
}
