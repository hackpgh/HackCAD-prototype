#include "core/params/names.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::params {
namespace {

constexpr std::string_view PRINTER = "printer", STOCK = "stock";

/** Small letters. */
std::string lower(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? char(c - 'A' + 'a') : c; });
    return result;
}

/** The two sides of the point in `printer.slip`; the first is empty when there is no point. */
std::pair<std::string_view, std::string_view> sides(std::string_view name) {
    const auto point = name.find('.');
    if (point == std::string_view::npos)
        return {{}, name};
    return {name.substr(0, point), name.substr(point + 1)};
}

/** A value of a printer or a stock; `name` is the part after the point. */
Result read(const Source &source, std::string_view name) {
    const auto found = source.values.find(name);
    if (found == source.values.end())
        return Problem{source.name + " has no value called " + std::string(name), 0};
    return Quantity{Kind::length, found->second, 1};
}

} // namespace

std::string_view formula_scope(const Parameter &parameter) { return parameter.exposed ? PROJECT : std::string_view(parameter.scope); }

Names::Names(const Model &model) : model_(model) {
    for (const auto &part : model.parts)
        parts_.emplace(part->id, part.get());
    for (const auto &parameter : model.parameters) {
        scopes_[parameter->scope].emplace(parameter->name, parameter.get());
        by_id_.emplace(parameter->id, parameter.get());
    }
}

const Parameter *Names::parameter(std::string_view id) const {
    const auto found = by_id_.find(id);
    return found == by_id_.end() ? nullptr : found->second;
}

std::string Names::part_name(std::string_view id) const {
    const auto found = parts_.find(id);
    return found == parts_.end() ? std::string() : found->second->name;
}

/** The parameter that a name without a point stands for: that of the part itself, then that of the project. */
const Parameter *Names::find(std::string_view name, std::string_view scope) const {
    for (const auto where : {scope, PROJECT})
        if (const auto names = scopes_.find(where); names != scopes_.end())
            if (const auto found = names->second.find(name); found != names->second.end())
                return found->second;
    return nullptr;
}

/** The setting that the part with a name exposes; null when there is none, or when two parts with that name have one. */
const Parameter *Names::exposed(std::string_view part_name, std::string_view name) const {
    const Parameter *result = nullptr;
    for (const auto &[scope, names] : scopes_) {
        const auto found = names.find(name);
        if (found == names.end() || !found->second->exposed || this->part_name(scope) != part_name)
            continue;
        if (result)
            return nullptr;
        result = found->second;
    }
    return result;
}

std::string Names::meaning(std::string_view name, std::string_view scope) const {
    const auto [owner, value] = sides(name);
    if (owner == PRINTER)
        return std::string(name);
    if (owner == STOCK)
        return scope == PROJECT ? std::string(name) : std::string(scope) + "." + std::string(name);
    const auto *found = owner.empty() ? find(name, scope) : exposed(owner, value);
    return found ? found->id : std::string();
}

std::vector<std::string> Names::meanings(std::string_view formula, std::string_view scope) const {
    auto result = names_in(formula);
    for (auto &name : result)
        name = meaning(name, scope);
    return result;
}

std::optional<Result> Names::value(std::string_view name, std::string_view scope) const {
    const auto [owner, value] = sides(name);
    if (owner == PRINTER)
        return model_.printer ? read(*model_.printer, value) : Problem{"No printer is chosen", 0};
    if (owner == STOCK) {
        if (value == "name")
            return Problem{"stock.name is a name and not a size, so a formula cannot use it", 0};
        const auto part = parts_.find(scope);
        if (part == parts_.end())
            return model_.stock ? read(*model_.stock, value) : Problem{"No project stock is chosen", 0};
        return part->second->stock ? read(*part->second->stock, value) : Problem{"This part has no stock", 0};
    }
    if (const auto *found = owner.empty() ? find(name, scope) : exposed(owner, value))
        return found->value;
    return elsewhere(name, scope);
}

/** Says which parts a name belongs to that counts in none of the scopes looked at; nothing when no part has it. */
std::optional<Result> Names::elsewhere(std::string_view name, std::string_view scope) const {
    const auto [owner, value] = sides(name);
    const std::string said(name);
    if (!owner.empty()) {
        std::size_t parts = 0, settings = 0;
        for (const auto &[id, part] : parts_) {
            if (part->name != owner)
                continue;
            ++parts;
            const auto names = scopes_.find(id);
            const auto found = names == scopes_.end() ? nullptr : named(model_, value, false, id);
            settings += found && found->exposed;
        }
        if (!parts)
            return Problem{"There is no part called " + std::string(owner), 0};
        if (settings > 1)
            return Problem{"More than one part is called " + std::string(owner), 0};
        return Problem{"The part " + std::string(owner) + " has no setting called " + std::string(value), 0};
    }
    std::vector<const Parameter *> found;
    for (const auto &part : model_.parts) // in the order that people see
        if (const auto names = scopes_.find(part->id); names != scopes_.end() && part->id != scope)
            if (const auto one = names->second.find(name); one != names->second.end())
                found.push_back(one->second);
    if (found.empty())
        return std::nullopt;
    const auto first = part_name(found.front()->scope);
    if (found.size() > 1)
        return Problem{said + " belongs to the parts " + first + " and " + part_name(found[1]->scope) +
                           (found.size() > 2 ? " and others" : "") + ". Move one of them to the project to use it here.", 0};
    if (found.front()->exposed)
        return Problem{said + " is a setting of the part " + first + ". Write " + first + "." + said + " to use it here.", 0};
    return Problem{said + " belongs to the part " + first + ". Move it to the project to use it here.", 0};
}

std::string Names::written(const Parameter &parameter, std::string_view scope) const {
    return parameter.exposed && parameter.scope != scope ? part_name(parameter.scope) + "." + parameter.name : parameter.name;
}

Lookup lookup(const Model &model, std::string_view scope) {
    return [names = std::make_shared<const Names>(model), scope = std::string(scope)](std::string_view name) { return names->value(name, scope); };
}

const Parameter *named(const Model &model, std::string_view name, bool any_case, std::string_view scope) {
    for (const auto &parameter : model.parameters)
        if (parameter->scope == scope && (parameter->name == name || (any_case && lower(parameter->name) == lower(name))))
            return parameter.get();
    return nullptr;
}

const Part *part_of(const Model &model, std::string_view id) {
    for (const auto &part : model.parts)
        if (part->id == id)
            return part.get();
    return nullptr;
}

std::vector<Given> given_values(const Model &model) {
    std::vector<Given> result;
    const auto add = [&](const Source &source, std::string_view prefix, const std::string &part) {
        if (prefix == STOCK)
            result.push_back({part.empty() ? "stock.name" : part + ".stock.name", "stock.name", part, &source, 0, true});
        for (const auto &[name, value] : source.values) {
            const auto full = std::string(prefix) + "." + name;
            result.push_back({part.empty() ? full : part + "." + full, full, part, &source, value});
        }
    };
    if (model.printer)
        add(*model.printer, PRINTER, {});
    if (model.stock)
        add(*model.stock, STOCK, {});
    for (const auto &part : model.parts)
        if (part->stock)
            add(*part->stock, STOCK, part->id);
    return result;
}

std::optional<std::string> locked(const Model &model, std::string_view id) {
    const auto point = id.find('.');
    if (point == std::string_view::npos)
        return std::nullopt;
    if (id.substr(0, point) == PRINTER)
        return std::string(id) + (model.printer ? " is set in the printer profile " + model.printer->name
                                                : " is set in the printer profile, and no printer is chosen");
    if (id.substr(0, point) == STOCK)
        return std::string(id) + (model.stock ? " is set in the stock " + model.stock->name : " is set in the stock, and no project stock is chosen");
    const auto *part = part_of(model, id.substr(0, point));
    const auto name = id.substr(point + 1);
    if (!name.starts_with(std::string(STOCK) + "."))
        return std::nullopt;
    return std::string(name) + " is set in the stock" + (part && part->stock ? " " + part->stock->name : "") +
           (part ? " of the part " + part->name : " of a part");
}

} // namespace core::params
