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

#include <algorithm>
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

/** A length of a setting's formula in the part, in mm; nothing when it has none. */
std::optional<double> length_in(const core::Model &model, const std::string &formula) {
    if (formula.empty())
        return std::nullopt;
    const core::params::Names names(model);
    const auto scope = model.parts.front()->id;
    const auto result = core::params::evaluate(formula, core::Units::mm, [&](std::string_view name) { return names.value(name, scope); });
    const auto *value = std::get_if<core::params::Quantity>(&result);
    if (!value)
        return std::nullopt;
    return value->kind == core::params::Kind::number ? value->value * value->unit : value->value;
}

/**
 * A cut as a solid: from `top` down by `depth` at (x, y), a cylinder, a cone that narrows to `diameter2`, or a slot along y.
 * `gap` widens it on each side, or narrows it for a press fit; a slot is also that much deeper.
 */
std::variant<PlacedCut, Refusal> cut_of(const Cut &cut, const core::Model &model, double gap = 0) {
    const auto length = [&](const std::string &formula) { return length_in(model, formula); };
    const auto x = length(cut.x), y = length(cut.y);
    auto diameter = length(cut.diameter), top = length(cut.top), depth = length(cut.depth);
    if (!diameter || !top || !depth || !x || !y || *diameter <= 0 || *depth <= 0)
        return Refusal{"A cut of the footprint has no size that can be worked out."};
    const double widened = cut.fit == "press" ? -gap : 2 * gap;
    *diameter += widened;
    if (*diameter <= 0)
        return Refusal{"A cut of the footprint is narrower than its gap."};
    const kernel::Plane plane{{*x, *y, *top}, {1, 0, 0}, {0, 0, 1}};
    double taper = 0;
    kernel::Outline outline{kernel::Circle{{0, 0}, *diameter / 2}};
    if (cut.shape == "cone") {
        const auto bottom = length(cut.diameter2);
        if (!bottom || *bottom < 0 || *bottom + widened >= *diameter)
            return Refusal{"A cone of the footprint does not narrow downwards."};
        taper = std::atan((*diameter - *bottom - widened) / 2 / *depth) * 180 / std::numbers::pi;
    } else if (cut.shape == "slot") {
        const auto along = length(cut.length);
        if (!along || *along <= 0)
            return Refusal{"A slot of the footprint has no length that can be worked out."};
        const double w = *diameter / 2, l = *along / 2 + (cut.fit == "press" ? 0 : gap);
        outline = {kernel::Line{{-w, -l}, {w, -l}}, kernel::Line{{w, -l}, {w, l}}, kernel::Line{{w, l}, {-w, l}},
                   kernel::Line{{-w, l}, {-w, -l}}};
        if (cut.fit != "press")
            *depth += gap;
    }
    const auto made = kernel::extrude_traced(kernel::Profile{std::move(outline), {}, plane}, {0, 0, -1}, *depth, taper);
    if (!made)
        return Refusal{"A cut of the footprint cannot be made: " + made.failure().reason};
    return PlacedCut{.shape = made->shape, .at = {*x, *y, *top}, .diameter = *diameter, .fit = cut.fit};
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

std::variant<core::Model, Refusal> model_of(const Part &part, std::string_view size, const Settings &settings) {
    auto read = core::from_json(document_of(part));
    if (auto *refusal = std::get_if<Refusal>(&read))
        return std::move(*refusal);
    auto model = std::get<core::Model>(std::move(read));
    const Size *row = size.empty() ? nullptr : find_size(part, size);
    if (!size.empty() && !row)
        return Refusal{part.name + " has no size \"" + std::string(size) + "\"."};
    for (const auto &[name, formula] : settings)
        if (std::none_of(model.parameters.begin(), model.parameters.end(), [&](const auto &one) { return one->name == name; }))
            return Refusal{part.name + " has no setting \"" + name + "\"."};
    for (auto &parameter : model.parameters) {
        const auto given = settings.find(parameter->name);
        const auto value = row ? row->values.find(parameter->name) : std::map<std::string, std::string, std::less<>>::const_iterator{};
        if (given == settings.end() && (!row || value == row->values.end()))
            continue;
        auto changed = *parameter;
        changed.formula = given != settings.end() ? given->second : value->second;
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

std::variant<kernel::Shape, Refusal> build(const Part &part, std::string_view size, const Settings &settings) {
    auto model = model_of(part, size, settings);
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
        if (auto refusal = join(shape, std::get<PlacedCut>(solid).shape, "The footprint cannot be made"))
            return std::move(*refusal);
    }
    if (!shape)
        return Refusal{part.name + " cuts nothing into what it is placed on."};
    return *shape;
}

std::variant<std::vector<PlacedCut>, Refusal> cuts_of(const Part &part, std::string_view size, const Settings &settings, const Gaps &gaps) {
    auto model = model_of(part, size, settings);
    if (auto *refusal = std::get_if<Refusal>(&model))
        return std::move(*refusal);
    std::vector<PlacedCut> result;
    for (const auto &cut : part.footprint) {
        const auto gap = gaps.find(cut.fit);
        auto made = cut_of(cut, std::get<core::Model>(model), gap == gaps.end() ? 0 : gap->second);
        if (auto *refusal = std::get_if<Refusal>(&made))
            return std::move(*refusal);
        result.push_back(std::get<PlacedCut>(std::move(made)));
    }
    return result;
}

std::string preset_mode(const Part &part) {
    if (!part.mode.empty())
        return part.mode;
    if (part.machine)
        return "reference";
    return part.footprint.empty() ? "part" : "footprint";
}

bool is_locked(const Part &part, std::string_view setting) {
    return (!part.exposed.empty() || !part.settings.empty()) && std::find(part.exposed.begin(), part.exposed.end(), setting) == part.exposed.end();
}

std::optional<Refusal> outside_limits(const Part &part, std::string_view setting, core::params::Kind kind, double value) {
    const auto info = part.settings.find(setting);
    if (info == part.settings.end() || (info->second.smallest.empty() && info->second.largest.empty()))
        return std::nullopt;
    const auto limit = [kind](const std::string &formula) -> std::optional<double> {
        if (formula.empty())
            return std::nullopt;
        auto result = core::params::evaluate(formula, core::Units::mm, [](std::string_view) { return std::nullopt; });
        if (const auto *quantity = std::get_if<core::params::Quantity>(&result))
            result = core::params::as_kind(*quantity, kind);
        const auto *quantity = std::get_if<core::params::Quantity>(&result);
        return quantity ? std::optional(quantity->value) : std::nullopt;
    };
    const auto &[label, smallest, largest] = info->second;
    const auto low = limit(smallest), high = limit(largest);
    constexpr double SLACK = 1e-9;
    if ((!low || value >= *low - SLACK) && (!high || value <= *high + SLACK))
        return std::nullopt;
    const auto who = (label.empty() ? std::string(setting) : label + " (" + std::string(setting) + ")") + " of " + part.name;
    if (!smallest.empty() && !largest.empty())
        return Refusal{who + " may be from " + smallest + " to " + largest + "."};
    return Refusal{who + (smallest.empty() ? " may be at most " + largest : " may be at least " + smallest) + "."};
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
