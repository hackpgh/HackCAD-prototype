/**
 * @file
 * Building library parts from their steps, with the evaluator that builds a project's (A-LIB-1 K1: data, nothing else).
 */
#include "core/library/build.h"

#include "core/eval/cache.h"
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/kernel/history.h"
#include "core/params/names.h"
#include "core/params/parameters.h"

#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace library {
namespace {

using core::Refusal;

/** Joins a solid to what there is so far; refused with the kernel's reason. */
std::optional<Refusal> join(std::optional<kernel::Shape> &so_far, const kernel::Shape &next, const std::string &what) {
    if (!so_far) {
        so_far = next;
        return std::nullopt;
    }
    auto joined = kernel::combine(kernel::Boolean::join, *so_far, next);
    if (!joined)
        return Refusal{what + ": " + joined.failure().reason};
    so_far = *joined;
    return std::nullopt;
}

/** A cut as a solid: from `top` down by `depth`, a cylinder, or a cone that narrows to `diameter2`. */
std::variant<kernel::Shape, Refusal> cut_of(const Cut &cut, const core::Model &model) {
    const core::params::Names names(model);
    const auto scope = model.parts.front()->id;
    const auto length = [&](const std::string &formula) -> std::optional<double> {
        if (formula.empty())
            return std::nullopt;
        const auto result =
            core::params::evaluate(formula, core::Units::mm, [&](std::string_view name) { return names.value(name, scope); });
        const auto *value = std::get_if<core::params::Quantity>(&result);
        if (!value)
            return std::nullopt;
        return value->kind == core::params::Kind::number ? value->value * value->unit : value->value;
    };
    const auto diameter = length(cut.diameter), top = length(cut.top.empty() ? "0 mm" : cut.top), depth = length(cut.depth);
    if (!diameter || !top || !depth || *diameter <= 0 || *depth <= 0)
        return Refusal{"A cut of the footprint has no size that can be worked out."};
    const kernel::Profile circle{{kernel::Circle{{0, 0}, *diameter / 2}}, {}, {{0, 0, *top}, {1, 0, 0}, {0, 0, 1}}};
    double taper = 0;
    if (cut.shape == "cone") {
        const auto bottom = length(cut.diameter2);
        if (!bottom || *bottom < 0 || *bottom >= *diameter)
            return Refusal{"A cone of the footprint does not narrow downwards."};
        taper = std::atan((*diameter - *bottom) / 2 / *depth) * 180 / std::numbers::pi;
    }
    const auto made = kernel::extrude_traced(circle, {0, 0, -1}, *depth, taper);
    if (!made)
        return Refusal{"A cut of the footprint cannot be made: " + made.failure().reason};
    return made->shape;
}

/** Why the first step of a body that failed failed, after a colon; nothing when it does not say. */
std::string reason_of(const eval::BodyReport &body) {
    for (const auto &step : body.steps)
        if (step.failure && !step.failure->reason.empty())
            return ": " + (step.failure->reason.ends_with('.') ? step.failure->reason.substr(0, step.failure->reason.size() - 1)
                                                                : step.failure->reason);
    return {};
}

} // namespace

std::variant<core::Model, Refusal> model_of(const Part &part, std::string_view size) {
    auto read = core::from_json(document_of(part));
    if (auto *refusal = std::get_if<Refusal>(&read))
        return std::move(*refusal);
    auto model = std::get<core::Model>(std::move(read));
    const Size *row = size.empty() ? nullptr : find_size(part, size);
    if (!size.empty() && !row)
        return Refusal{part.name + " has no size \"" + std::string(size) + "\"."};
    if (row)
        for (auto &parameter : model.parameters)
            if (const auto value = row->values.find(parameter->name); value != row->values.end()) {
                auto changed = *parameter;
                changed.formula = value->second;
                parameter = std::make_shared<const core::Parameter>(std::move(changed));
            }
    core::params::settle_all(model);
    for (const auto &parameter : model.parameters)
        if (const auto *problem = std::get_if<core::params::Problem>(&parameter->value))
            return Refusal{"The setting \"" + parameter->name + "\" of " + part.name + " " + std::string(size) +
                           " has no value: " + problem->reason + "."};
    return model;
}

std::variant<std::map<std::string, double, std::less<>>, Refusal> values_of(const Part &part, std::string_view size) {
    auto model = model_of(part, size);
    if (auto *refusal = std::get_if<Refusal>(&model))
        return std::move(*refusal);
    std::map<std::string, double, std::less<>> values;
    for (const auto &parameter : std::get<core::Model>(model).parameters)
        values.emplace(parameter->name, std::get<core::params::Quantity>(parameter->value).value);
    return values;
}

std::variant<kernel::Shape, Refusal> build(const Part &part, std::string_view size) {
    auto model = model_of(part, size);
    if (auto *refusal = std::get_if<Refusal>(&model))
        return std::move(*refusal);
    const auto what = part.name + (size.empty() ? "" : " " + std::string(size));
    eval::Cache cache;
    const auto results = eval::evaluate(eval::plan_of(std::get<core::Model>(model)), eval::How{.cache = cache});
    if (!results)
        return Refusal{what + " was not built."};
    std::optional<kernel::Shape> shape;
    for (const auto &body : results->bodies) {
        if (!body.up_to_date)
            return Refusal{what + " does not build: " + body.failed + " fails" + reason_of(body) + "."};
        if (!body.merged_into.empty() || !body.solid)
            continue;
        if (auto refusal = join(shape, body.solid->shape, what + " does not build"))
            return std::move(*refusal);
    }
    if (!shape)
        return Refusal{what + " makes no solid."};
    return *shape;
}

std::variant<kernel::Shape, Refusal> footprint(const Part &part, std::string_view size) {
    auto model = model_of(part, size);
    if (auto *refusal = std::get_if<Refusal>(&model))
        return std::move(*refusal);
    std::optional<kernel::Shape> shape;
    for (const auto &cut : part.footprint) {
        auto solid = cut_of(cut, std::get<core::Model>(model));
        if (auto *refusal = std::get_if<Refusal>(&solid))
            return std::move(*refusal);
        if (auto refusal = join(shape, std::get<kernel::Shape>(solid), "The footprint cannot be made"))
            return std::move(*refusal);
    }
    if (!shape)
        return Refusal{part.name + " cuts nothing into what it is placed on."};
    return *shape;
}

void keep(core::Model &model, const Part &part) {
    model.library.insert_or_assign(part.id, std::make_shared<const std::string>(part.text));
}

Library kept(const core::Model &model) {
    Library library;
    for (const auto &[id, text] : model.library) {
        auto read = read_part(*text, Origin::project);
        if (auto *part = std::get_if<Part>(&read); part && part->id == id)
            library.parts.push_back(std::move(*part));
        else
            library.faulty.push_back(
                {"library/" + id + ".json", part ? "Its ID is not " + id + "." : std::get<Refusal>(read).reason});
    }
    return library;
}

} // namespace library
