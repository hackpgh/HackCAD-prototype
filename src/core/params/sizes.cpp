#include "core/params/sizes.h"

#include "core/eval/steps.h"
#include "core/features/hole.h"
#include "core/features/hole_sizes.h"
#include "core/params/edits.h"
#include "core/sketch/commands.h"
#include "core/sketch/corner_commands.h"
#include "core/sketch/measure.h"
#include "core/sketch/pattern.h"
#include "core/sketch/polygon_turn.h"
#include "core/sketch/solver.h"
#include "core/sketch/words.h"
#include "core/tolerance/tolerance.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

constexpr const char *TOLERANCE_ENDS[] = {"upper", "lower"}; ///< The values of a tolerance, as Feature::tolerances names them.

constexpr double DEGREE = std::numbers::pi / 180;

/** The drawing of a sketch feature; nothing for another one, and for one that cannot be read. */
std::optional<sketch::Sketch> drawing(const Feature &feature) {
    if (feature.type != "sketch")
        return std::nullopt;
    auto read = sketch::from_json(feature.params);
    auto *sketch = std::get_if<sketch::Sketch>(&read);
    return sketch ? std::optional(std::move(*sketch)) : std::nullopt;
}

/** Gives the patterns of a sketch their new counts and sizes, and makes the copies; false when nothing changed. */
bool put_in_patterns(sketch::Sketch &sketch, const std::map<std::string, double> &sizes) {
    bool differs = false;
    for (auto &pattern : sketch.patterns) {
        auto now = pattern; // two fields together may ask for too many copies
        for (const auto &[key, size] : sizes)
            if (const auto field = sketch::asked(key); field && field->pattern == pattern.id && std::abs(sketch::value_of(now, field->field) - size) > 1e-9)
                sketch::put(now, field->field, size);
        const bool changed = std::any_of(std::begin(sketch::FIELDS), std::end(sketch::FIELDS), [&](auto field) { return sketch::value_of(now, field) != sketch::value_of(pattern, field); });
        if (changed && !sketch::problem(sketch, now)) {
            pattern = std::move(now);
            differs = true;
        }
    }
    if (differs)
        sketch::arrange(sketch);
    return differs;
}

/** Gives the groups of corners of a sketch their new sizes; false when nothing changed. */
bool put_in_corners(sketch::Sketch &sketch, const std::map<std::string, double> &sizes) {
    bool differs = false;
    for (auto &shape : sketch.corners)
        for (auto &group : shape.groups) {
            const auto found = sizes.find(group.rule);
            if (found == sizes.end() || group.finish == sketch::Finish::sharp || std::abs(found->second - group.size) < 1e-9)
                continue;
            group.size = found->second;
            group.largest.reset(); // what fits is found again
            differs = true;
        }
    return differs;
}

/** Gives the dimensions, corners and patterns of a sketch their new sizes, and solves nothing yet; false when nothing changed. */
bool put_in(sketch::Sketch &sketch, const std::map<std::string, double> &sizes) {
    std::set<std::string> limited; // groups whose corners are smaller than asked for, as no more fits: nothing new
    bool differs = put_in_corners(sketch, sizes);
    for (const auto &shape : sketch.corners)
        for (const auto &group : shape.groups)
            if (group.largest)
                limited.insert(group.rule);
    std::vector<sketch::Constraint> turned;
    for (auto &rule : sketch.constraints) {
        const auto found = sizes.find(rule.id);
        if (found == sizes.end() || !rule.value || !rule.driving || limited.contains(rule.id))
            continue;
        // The size says how far, and the sign to which side, which stays.
        const double value = std::copysign(rule.type == "angle" ? found->second * DEGREE : found->second, *rule.value);
        if (std::abs(value - *rule.value) < 1e-9)
            continue;
        rule.value = value;
        differs = true;
        turned.push_back(rule);
    }
    if (put_in_patterns(sketch, sizes))
        differs = true;
    for (const auto &rule : turned)
        sketch::lead(sketch, rule); // a polygon keeps its place and shape while its angle changes (R-SKT-058)
    return differs;
}

/** A sketch with its rules met; refused when they cannot be. */
std::variant<sketch::Sketch, Refusal> solved(const sketch::Sketch &sketch) {
    auto result = sketch::solve(sketch);
    if (result.status != sketch::Status::solved)
        return Refusal{"The rules of this sketch don't allow these sizes"};
    return std::move(result.sketch);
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

Kind Kinds::of(std::string_view field) const {
    if (const auto of_pattern = sketch::asked(field))
        switch (of_pattern->field) {
        case sketch::Asked::Field::count:
        case sketch::Asked::Field::count2: return Kind::number;
        case sketch::Asked::Field::total: return Kind::angle;
        case sketch::Asked::Field::spacing:
        case sketch::Asked::Field::spacing2: return Kind::length;
        }
    return angles_.contains(field) ? Kind::angle : numbers_.contains(field) ? Kind::number : Kind::length;
}

bool Kinds::accepts(std::string_view field, const Quantity &value) const {
    if (const auto of_pattern = sketch::asked(field)) {
        sketch::Pattern any;
        return !sketch::put(any, of_pattern->field, value.value);
    }
    return turns(field) ? fits_turn(value) : fits(value);
}

Labels::Labels(const Feature &feature) {
    static const std::pair<sketch::Asked::Field, const char *> FIELDS[] = {{sketch::Asked::Field::count, "count"},
                                                                           {sketch::Asked::Field::spacing, "spacing"},
                                                                           {sketch::Asked::Field::count2, "second count"},
                                                                           {sketch::Asked::Field::spacing2, "second spacing"},
                                                                           {sketch::Asked::Field::total, "angle"}};
    if (const auto sketch = drawing(feature)) {
        for (auto &[id, label] : sketch::labels(*sketch))
            words_.emplace(id, std::move(label.said));
        for (const auto &pattern : sketch->patterns)
            for (const auto &[field, word] : FIELDS)
                words_.emplace(sketch::key_of(pattern.id, field), std::string(word) + " of " + sketch::name_of(pattern));
    }
}

std::string Labels::said(const std::string &field) const {
    const auto found = words_.find(field);
    return found == words_.end() ? field : found->second;
}

std::string Labels::said(const FieldFormula &one) const {
    return one.end.empty() ? said(one.field) : "tolerance of the " + said(one.field);
}

std::vector<FieldFormula> formulas_of(const Feature &feature) {
    std::vector<FieldFormula> result;
    if (feature.formulas.empty() && feature.tolerances.empty())
        return result;
    const Kinds kinds(feature);
    for (const auto &[field, formula] : feature.formulas)
        result.push_back({field, {}, kinds.of(field), &formula});
    for (const auto &[field, tolerance] : feature.tolerances)
        for (const char *end : TOLERANCE_ENDS)
            if (const auto *amount = tolerance.member(end); amount && amount->member("formula"))
                result.push_back({field, end, kinds.of(field), amount});
    return result;
}

std::optional<Feature> with_formulas(const Feature &feature, const std::function<std::string(const std::string &)> &written) {
    Feature copy = feature;
    bool differs = false;
    const auto write = [&](json::Value &kept) {
        const auto text = formula_text(kept);
        auto after = written(text);
        if (after == text)
            return;
        auto object = *kept.as<json::Object>();
        object["formula"] = json::Value{std::move(after)};
        kept = json::Value{std::move(object)};
        differs = true;
    };
    for (auto &[field, formula] : copy.formulas)
        write(formula);
    for (auto &[field, kept] : copy.tolerances) {
        auto tolerance = *kept.as<json::Object>();
        for (const char *end : TOLERANCE_ENDS)
            if (const auto amount = tolerance.find(end); amount != tolerance.end() && amount->second.member("formula"))
                write(amount->second);
        kept = json::Value{std::move(tolerance)};
    }
    return differs ? std::optional(std::move(copy)) : std::nullopt;
}

std::optional<Feature> with_tolerances(const Feature &feature, const std::function<Result(const FieldFormula &)> &value) {
    std::map<std::string, json::Value> worked_out; // by the field: its tolerance with the values that its formulas have now
    for (const auto &one : formulas_of(feature)) {
        if (one.end.empty())
            continue;
        const auto result = value(one);
        const auto *quantity = std::get_if<Quantity>(&result);
        const auto &before = feature.tolerances.at(one.field);
        auto tolerance = *worked_out.emplace(one.field, before).first->second.as<json::Object>();
        auto amount = *one.formula->as<json::Object>();
        if (quantity)
            amount["value"] = json::Value{quantity->value};
        tolerance[one.end] = json::Value{std::move(amount)};
        worked_out[one.field] = json::Value{std::move(tolerance)};
    }
    Feature copy = feature;
    bool differs = false;
    for (auto &[field, kept] : worked_out) {
        const auto size = stated_size(feature, field);
        if (json::write(kept) == json::write(feature.tolerances.at(field)) || !size || tolerance::problem_of(tolerance::read(kept, *size), *size))
            continue;
        copy.tolerances[field] = std::move(kept);
        differs = true;
    }
    return differs ? std::optional(std::move(copy)) : std::nullopt;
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
    const auto was = drawing(feature);
    if (!was)
        return std::nullopt;
    auto sketch = *was;
    if (!put_in(sketch, sizes))
        return std::nullopt;
    // As a size that is typed: where corners are in the way they are made sharp first and built again (R-SKT-036 C5).
    auto made = sketch_commands::with_corners(
        *was,
        [&](const sketch::Sketch &sharp) {
            auto changed = sharp;
            put_in(changed, sizes);
            return solved(changed);
        },
        solved(sketch), corner_step(display));
    if (auto *done = std::get_if<sketch::Sketch>(&made))
        sketch = std::move(*done);
    else
        sketch::lay(sketch);
    sketch::measure(sketch);
    return sketch_commands::with_drawing(feature, sketch);
}

std::optional<double> size_of(const Feature &feature, const std::string &field) {
    if (const auto sketch = drawing(feature)) {
        for (const auto &rule : sketch->constraints)
            if (rule.id == field && rule.value && rule.driving)
                return std::abs(rule.type == "angle" ? *rule.value / DEGREE : *rule.value);
        if (const auto of_pattern = sketch::asked(field))
            if (const auto *pattern = sketch::pattern_at(*sketch, of_pattern->pattern))
                return sketch::value_of(*pattern, of_pattern->field);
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

std::optional<double> stated_size(const Feature &feature, const std::string &field) {
    const auto text = [&](const char *name) {
        const auto found = feature.params.find(name);
        const auto *value = found == feature.params.end() ? nullptr : found->second.as<std::string>();
        return value ? *value : std::string();
    };
    if (feature.type != "hole" || field == "depth" || field == "length")
        return size_of(feature, field);
    if (field == "diameter" && feature.params.contains("fit"))
        return std::nullopt;
    const auto kind = features::hole_kind(feature.params.contains("kind") ? text("kind") : "simple");
    const auto *library = kind && feature.params.contains("size") && text("size") != "custom" ? features::matching_size(text("size"), *kind == features::HoleKind::insert) : nullptr;
    if (!library)
        return size_of(feature, field);
    if (const auto own = size_of(feature, field)) // typed over the one of the library
        return own;
    const auto form = features::form_of(*kind, *library, text("closeness"));
    const double size = field == "diameter" ? form.diameter : field == "head" ? form.head : field == "headDepth" ? form.head_depth : 0;
    return size > 0 ? std::optional(size) : std::nullopt;
}

std::variant<Taken, Refusal> take_place(Model &model, std::string_view scope, const std::string &formula, Kind field) {
    json::Value kept{json::Object{{"formula", {formula}}, {"typed", {std::string(typed_in(model) == Units::mm ? "mm" : "in")}}}};
    const Names in_model(model);
    if (const auto names = names_in(formula); field == Kind::length && names.size() == 1 && is_single_name(formula))
        if (const auto *used = in_model.parameter(in_model.meaning(names.front(), scope)); used && used->kind == Kind::number) {
            // It is a length from now on (R-PRM-002 C5), unless a formula needs it as a number, where it counts in the
            // units it was typed in anyway.
            Model tried = model;
            change(tried, place(tried, used->id), [](Parameter &p) { p.kind = Kind::length; });
            settle(tried, {used->id});
            if (lost(model, tried).empty())
                model = std::move(tried);
        }
    const auto result = field_value(Names(model), scope, kept, field);
    if (const auto *problem = std::get_if<Problem>(&result))
        return Refusal{problem->reason};
    return Taken{std::move(kept), std::get<Quantity>(result).value};
}

std::variant<Taken, Refusal> take(Model &model, std::string_view part, const std::string &formula, Kind field,
                                  bool either_way) {
    auto taken = take_place(model, part, formula, field);
    if (std::holds_alternative<Refusal>(taken))
        return taken;
    const Quantity value{.kind = field, .value = std::get<Taken>(taken).value};
    if (either_way && field == Kind::length && !fits(value)) {
        auto size = value;
        size.value = std::abs(size.value);
        if (!fits(size))
            return Refusal{"must be more than 0.001 mm and at most 1 km, either way"};
        return taken;
    }
    if (either_way && field == Kind::angle) {
        if (!fits_turn(value))
            return Refusal{"must be from 0\xC2\xB0 to less than 360\xC2\xB0"};
        return taken;
    }
    if (!fits(value))
        return Refusal{field == Kind::angle ? "must be more than 0\xC2\xB0" : value.value <= 0 ? NOT_POSITIVE : OUT_OF_RANGE};
    return taken;
}

} // namespace core::params
