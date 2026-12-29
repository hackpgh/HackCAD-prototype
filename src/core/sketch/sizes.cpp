#include "core/sketch/sizes.h"

#include "core/params/commands.h"
#include "core/params/sizes.h"
#include "core/sketch/pattern.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>

namespace core::sketch_commands {

std::variant<Worked, Refusal> worked(const Model &before, const json::Value &args) {
    auto begun = params::begin(before, args);
    if (auto *refused = std::get_if<Refusal>(&begun))
        return std::move(*refused);
    auto &[model, plain] = std::get<params::Begun>(begun);
    Worked out{std::move(model), std::move(plain), {}};
    const auto is_text = [](const json::Value *value) { return value && value->as<std::string>(); };
    const auto *values = out.args.member("values");
    const auto *list = values ? values->as<json::Array>() : nullptr;
    static constexpr const char *SINGLE[] = {"value", "size", "x", "y", "angle", "height"};
    if (std::none_of(std::begin(SINGLE), std::end(SINGLE), [&](const char *name) { return is_text(out.args.member(name)); }) &&
        !(list && std::any_of(list->begin(), list->end(), [&](const json::Value &value) { return is_text(&value); })))
        return out;

    std::string part;
    auto kind = params::Kind::length;
    bool turns = false; // an angle that a place has about another one, which may be 0
    const auto &id = *out.args.member("feature")->as<std::string>();
    for (const auto &one : out.model.parts)
        for (const auto &feature : one->features)
            if (feature->id == id) {
                part = one->id;
                if (const auto *rule = out.args.member("rule")) {
                    const params::Kinds kinds(*feature);
                    kind = kinds.of(*rule->as<std::string>());
                    turns = kinds.turns(*rule->as<std::string>());
                }
            }
    if (const auto *type = out.args.member("type"); is_text(type) && *type->as<std::string>() == "angle")
        kind = params::Kind::angle;
    if (out.args.member("angle")) { // of a polygon (R-SKT-058)
        kind = params::Kind::angle;
        turns = true;
    }

    auto numbers = *out.args.as<json::Object>();
    std::optional<Refusal> refused;
    const auto take = [&](json::Value &value, const std::string &place) {
        const auto *formula = value.as<std::string>();
        if (!formula || refused)
            return;
        auto taken = params::take(out.model, part, *formula, kind, turns);
        if (auto *why = std::get_if<Refusal>(&taken)) {
            refused = why->reason.starts_with("must be") ? Refusal{(kind == params::Kind::angle ? "This angle " : "This size ") + why->reason} : std::move(*why);
            return;
        }
        auto &[kept, size] = std::get<params::Taken>(taken);
        out.taken.emplace(place, std::move(kept));
        value = json::Value{kind == params::Kind::angle ? size * std::numbers::pi / 180 : size};
    };
    for (const char *name : SINGLE)
        if (const auto found = numbers.find(name); found != numbers.end())
            take(found->second, name);
    if (list) {
        auto sizes = *list;
        for (std::size_t i = 0; i < sizes.size(); ++i)
            take(sizes[i], std::to_string(i));
        numbers.insert_or_assign("values", json::Value{std::move(sizes)});
    }
    if (refused)
        return std::move(*refused);
    out.args = json::Value{std::move(numbers)};
    return out;
}

Kept Worked::kept(const sketch::Drawn &drawn) const {
    Kept kept;
    for (std::size_t i = 0; i < drawn.dimensions.size(); ++i)
        if (const auto found = taken.find(std::to_string(i)); found != taken.end() && !drawn.dimensions[i].empty())
            kept.emplace(drawn.dimensions[i], found->second);
    return kept;
}

Kept Worked::kept(const sketch::Ruled &ruled, const sketch::Wish &wish) const {
    Kept kept;
    const auto found = taken.find("value");
    if (!wish.rule.empty() && wish.value)
        kept.emplace(wish.rule, std::nullopt); // a plain number takes the place of a formula
    if (found != taken.end() && (!wish.rule.empty() || !ruled.rules.empty()))
        kept[wish.rule.empty() ? ruled.rules.front() : wish.rule] = found->second;
    return kept;
}

Kept Worked::kept(const sketch::Sketch &was, const sketch::Edited &edited) const {
    Kept kept;
    const auto found = taken.find("size");
    if (found == taken.end())
        return kept;
    const double size = std::abs(*args.member("size")->as<double>());
    std::set<std::string> old;
    for (const auto &rule : was.constraints)
        old.insert(rule.id);
    for (const auto &rule : edited.sketch.constraints)
        if (!old.contains(rule.id) && (rule.type == "radius" || rule.type == "offset") && rule.value && std::abs(std::abs(*rule.value) - size) < 1e-9)
            kept.emplace(rule.id, found->second);
    return kept;
}

void keep_formulas(Feature &feature, const sketch::Sketch &drawing, const Kept &kept) {
    for (const auto &[rule, formula] : kept) {
        if (formula)
            feature.formulas.insert_or_assign(rule, *formula);
        else
            feature.formulas.erase(rule);
    }
    if (feature.formulas.empty() && feature.tolerances.empty())
        return;
    std::set<std::string> driving;
    for (const auto &rule : drawing.constraints)
        if (rule.driving && rule.value)
            driving.insert(rule.id);
    const auto gone = [&](const auto &one) {
        const auto field = sketch::asked(one.first); // of a pattern (R-SKT-014 C7)
        return field ? !sketch::pattern_at(drawing, field->pattern) : !driving.contains(one.first);
    };
    std::erase_if(feature.formulas, gone);
    std::erase_if(feature.tolerances, gone);
}

} // namespace core::sketch_commands
