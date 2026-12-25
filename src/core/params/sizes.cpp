#include "core/params/sizes.h"

#include "core/eval/steps.h"
#include "core/params/edits.h"
#include "core/sketch/commands.h"
#include "core/sketch/corner_commands.h"
#include "core/sketch/measure.h"
#include "core/sketch/polygon_turn.h"
#include "core/sketch/solver.h"
#include "core/sketch/words.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

constexpr double DEGREE = std::numbers::pi / 180;

/** The drawing of a sketch feature; nothing for another one, and for one that cannot be read. */
std::optional<sketch::Sketch> drawing(const Feature &feature) {
    if (feature.type != "sketch")
        return std::nullopt;
    auto read = sketch::from_json(feature.params);
    auto *sketch = std::get_if<sketch::Sketch>(&read);
    return sketch ? std::optional(std::move(*sketch)) : std::nullopt;
}

} // namespace

Kinds::Kinds(const Feature &feature) {
    if (const auto type = eval::registry().find(feature.type); type != eval::registry().end())
        numbers_.insert(type->second.numbers.begin(), type->second.numbers.end());
    const auto rules = feature.type == "sketch" ? feature.params.find("constraints") : feature.params.end();
    const auto *list = rules == feature.params.end() ? nullptr : rules->second.as<json::Array>();
    if (!list)
        return;
    for (const auto &rule : *list) {
        const auto *type = rule.member("type"), *id = rule.member("id");
        if (type && id && type->as<std::string>() && *type->as<std::string>() == "angle" && id->as<std::string>()) {
            angles_.insert(*id->as<std::string>());
            const auto *refs = rule.member("refs") ? rule.member("refs")->as<json::Array>() : nullptr;
            if (refs && refs->size() == 2 && refs->front().member("at"))
                turns_.insert(*id->as<std::string>());
        }
    }
}

Labels::Labels(const Feature &feature) {
    if (const auto sketch = drawing(feature))
        for (auto &[id, label] : sketch::labels(*sketch))
            words_.emplace(id, std::move(label.said));
}

std::string Labels::said(const std::string &field) const {
    const auto found = words_.find(field);
    return found == words_.end() ? field : found->second;
}

bool fits(const Quantity &value) { return value.value > SHORTEST && value.value <= LONGEST; }

bool fits_turn(const Quantity &value) { return value.value >= 0 && value.value < 360; }

std::optional<Feature> with_sizes(const Feature &feature, const std::map<std::string, double> &sizes, const Display &display) {
    if (feature.type != "sketch") {
        Feature copy = feature;
        for (const auto &[field, size] : sizes)
            copy.params[field] = json::Value{size};
        return copy;
    }
    auto sketch = drawing(feature);
    if (!sketch)
        return std::nullopt;
    bool differs = false;
    std::vector<sketch::Constraint> turned;
    for (auto &rule : sketch->constraints) {
        const auto found = sizes.find(rule.id);
        if (found == sizes.end() || !rule.value || !rule.driving)
            continue;
        // The size says how far, and the sign to which side, which stays.
        const double value = std::copysign(rule.type == "angle" ? found->second * DEGREE : found->second, *rule.value);
        if (std::abs(value - *rule.value) < 1e-9)
            continue;
        rule.value = value;
        differs = true;
        turned.push_back(rule);
    }
    if (!differs)
        return std::nullopt;
    for (const auto &rule : turned)
        sketch::lead(*sketch, rule); // a polygon keeps its place and shape while its angle changes (R-SKT-058)
    if (auto cornered = sketch_commands::resized_corners(*sketch, corner_step(display))) {
        sketch = std::move(cornered); // the corners are built again for the new sizes (R-SKT-036 C5)
    } else {
        auto solved = sketch::solve(*sketch);
        if (solved.status == sketch::Status::solved)
            sketch = std::move(solved.sketch);
    }
    sketch::measure(*sketch);
    return sketch_commands::with_drawing(feature, *sketch);
}

std::optional<double> size_of(const Feature &feature, const std::string &field) {
    if (const auto sketch = drawing(feature)) {
        for (const auto &rule : sketch->constraints)
            if (rule.id == field && rule.value && rule.driving)
                return std::abs(rule.type == "angle" ? *rule.value / DEGREE : *rule.value);
        return std::nullopt;
    }
    // The lengths that its type states (eval::StepType::sizes).
    const auto &types = eval::registry();
    const auto type = types.find(feature.type);
    if (type == types.end() || std::ranges::find(type->second.sizes, field) == type->second.sizes.end())
        return std::nullopt;
    const auto found = feature.params.find(field);
    const auto *size = found == feature.params.end() ? nullptr : found->second.as<double>();
    return size ? std::optional(*size) : std::nullopt;
}

std::variant<Taken, Refusal> take(Model &model, std::string_view part, const std::string &formula, Kind field,
                                  bool either_way) {
    json::Value kept{json::Object{{"formula", {formula}}, {"typed", {std::string(typed_in(model) == Units::mm ? "mm" : "in")}}}};
    const Names in_model(model);
    if (const auto names = names_in(formula); field == Kind::length && names.size() == 1 && is_single_name(formula))
        if (const auto *used = in_model.parameter(in_model.meaning(names.front(), part)); used && used->kind == Kind::number) {
            // It is a length from now on (R-PRM-002 C5), unless a formula needs it as a number, where it counts in the
            // units it was typed in anyway.
            Model tried = model;
            change(tried, place(tried, used->id), [](Parameter &p) { p.kind = Kind::length; });
            settle(tried, {used->id});
            if (lost(model, tried).empty())
                model = std::move(tried);
        }
    const auto result = field_value(Names(model), part, kept, field);
    if (const auto *problem = std::get_if<Problem>(&result))
        return Refusal{problem->reason};
    const auto &value = std::get<Quantity>(result);
    if (either_way && field == Kind::length && !fits(value)) {
        auto size = value;
        size.value = std::abs(size.value);
        if (!fits(size))
            return Refusal{"must be more than 0.001 mm and at most 1 km, either way"};
        return Taken{std::move(kept), value.value};
    }
    if (either_way && field == Kind::angle) {
        if (!fits_turn(value))
            return Refusal{"must be from 0\xC2\xB0 to less than 360\xC2\xB0"};
        return Taken{std::move(kept), value.value};
    }
    if (!fits(value))
        return Refusal{field == Kind::angle ? "must be more than 0\xC2\xB0" : value.value <= 0 ? NOT_POSITIVE : OUT_OF_RANGE};
    return Taken{std::move(kept), value.value};
}

} // namespace core::params
