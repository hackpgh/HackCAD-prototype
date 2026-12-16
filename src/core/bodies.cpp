/**
 * @file
 * From what a document says to shapes.
 */
#include "core/bodies.h"

#include "core/eval/evaluator.h"

std::optional<kernel::Result<kernel::Shape>> core::shape(const Model &model, std::string_view body) {
    const auto results = eval::evaluate(eval::plan_of(model, body), {eval::shared_cache()});
    const auto *made = results ? results->body(body) : nullptr;
    if (!made)
        return std::nullopt;
    for (const auto &step : made->steps)
        if (step.failure)
            return kernel::Result<kernel::Shape>(*step.failure);
    return made->solid ? std::optional(kernel::Result<kernel::Shape>(made->solid->shape)) : std::nullopt;
}
