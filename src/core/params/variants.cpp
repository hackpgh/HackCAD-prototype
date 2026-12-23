#include "core/params/variants.h"

#include "core/params/edits.h"
#include "core/params/names.h"
#include "core/params/parameters.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <deque>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

const json::Array &array_in(const json::Object &object, const char *name) {
    static const json::Array none;
    const auto found = object.find(name);
    const auto *list = found == object.end() ? nullptr : found->second.as<json::Array>();
    return list ? *list : none;
}

std::string text_in(const json::Value &value, std::string_view name) {
    const auto *member = value.member(name);
    const auto *text = member ? member->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

bool has_parameter(const Model &model, const std::string &id) { return place(model, id) < model.parameters.size(); }

/** Two values that are the same, but for the last digits; a problem is never the same as anything. */
bool same_value(const Result &a, const Result &b) {
    const auto *x = std::get_if<Quantity>(&a);
    const auto *y = std::get_if<Quantity>(&b);
    return x && y && x->kind == y->kind && std::abs(x->value - y->value) <= 1e-9 * std::max(1.0, std::abs(x->value));
}

/** Two digits after the point at most, without zeros at the end: 1.2, 42, 0.33 (R-PRM-016 C3). */
std::string two_places(double value) {
    char digits[64];
    std::snprintf(digits, sizeof digits, "%.2f", value);
    std::string text = digits;
    text.erase(text.find_last_not_of('0') + 1);
    if (text.back() == '.')
        text.pop_back();
    return text == "-0" ? "0" : text;
}

/** A value in a file name: without its unit, in the units of the project. */
std::string in_name(const Model &model, const Quantity &value) {
    if (value.kind == Kind::yes_no)
        return value.value != 0 ? "yes" : "no";
    if (value.kind == Kind::length && model.units != Units::mm)
        return two_places(value.value / 25.4);
    return two_places(value.value);
}

/** The parameter that `{name}` stands for: one of the project, or else the first of a part with that name. */
const Parameter *for_name(const Model &model, std::string_view name) {
    if (const auto *found = named(model, name))
        return found;
    for (const auto &parameter : model.parameters)
        if (parameter->name == name)
            return parameter.get();
    return nullptr;
}

} // namespace

std::string lower_name(std::string_view name) {
    std::string result(name);
    std::transform(result.begin(), result.end(), result.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
    return result;
}

VariantTable table_of(const Model &model) {
    VariantTable table;
    if (!model.variants)
        return table;
    for (const auto &column : array_in(*model.variants, "columns"))
        if (const auto *id = column.as<std::string>(); id && has_parameter(model, *id) &&
                                                       std::find(table.columns.begin(), table.columns.end(), *id) == table.columns.end())
            table.columns.push_back(*id);
    for (const auto &row : array_in(*model.variants, "rows")) {
        Variant variant{.id = text_in(row, "id"), .name = text_in(row, "name"), .quantity = 1, .values = {}};
        if (const auto *quantity = row.member("quantity"); quantity && quantity->as<double>())
            variant.quantity = static_cast<int>(*quantity->as<double>());
        if (const auto *values = row.member("values"); values && values->as<json::Object>())
            for (const auto &[id, formula] : *values->as<json::Object>())
                if (std::find(table.columns.begin(), table.columns.end(), id) != table.columns.end() && formula.as<std::string>())
                    variant.values.emplace(id, *formula.as<std::string>());
        table.rows.push_back(std::move(variant));
    }
    return table;
}

void store(Model &model, const VariantTable &table) {
    if (table.columns.empty() && table.rows.empty()) {
        model.variants = nullptr;
        return;
    }
    json::Array columns, rows;
    for (const auto &column : table.columns)
        columns.push_back({column});
    for (const auto &row : table.rows) {
        json::Object values;
        for (const auto &[id, formula] : row.values)
            values.emplace(id, json::Value{formula});
        rows.push_back({json::Object{{"id", {row.id}},
                                     {"name", {row.name}},
                                     {"quantity", {static_cast<double>(row.quantity)}},
                                     {"values", {std::move(values)}}}});
    }
    model.variants = std::make_shared<const json::Object>(json::Object{{"columns", {std::move(columns)}}, {"rows", {std::move(rows)}}});
}

std::vector<const Parameter *> candidates(const Model &model) {
    std::vector<const Parameter *> result;
    for (const auto &parameter : model.parameters)
        result.push_back(parameter.get());
    return result;
}

Model variant_model(const Model &model, const VariantTable &table, const Variant &row) {
    Model result = model;
    const auto typed = typed_in(result);
    for (const auto &column : table.columns) {
        const auto value = row.values.find(column);
        const auto i = place(result, column);
        if (value == row.values.end() || i == result.parameters.size() || result.parameters[i]->formula == value->second)
            continue;
        change(result, i, [&](Parameter &parameter) {
            parameter.formula = value->second;
            parameter.typed = typed;
        });
    }
    settle(result, table.columns);
    return result;
}

std::optional<std::string> variant_problem(const Model &model, const VariantTable &table, const Variant &row) {
    const auto built = variant_model(model, table, row);
    for (const auto &column : table.columns)
        if (const auto i = place(built, column); i < built.parameters.size())
            if (auto refused = check(built, *built.parameters[i]))
                return refused->reason;
    return std::nullopt;
}

const Variant *current_row(const Model &model, const VariantTable &table) {
    if (table.columns.empty())
        return nullptr;
    for (const auto &row : table.rows) {
        const auto built = variant_model(model, table, row);
        const bool same = std::all_of(table.columns.begin(), table.columns.end(), [&](const std::string &column) {
            const auto i = place(model, column);
            return same_value(model.parameters[i]->value, built.parameters[place(built, column)]->value);
        });
        if (same)
            return &row;
    }
    return nullptr;
}

std::vector<std::string> varied_parts(const Model &model, const VariantTable &table) {
    const auto used = all_uses(model);
    std::set<std::string> seen(table.columns.begin(), table.columns.end()), parts;
    std::deque<std::string> waiting(table.columns.begin(), table.columns.end());
    for (const auto &column : table.columns)
        if (const auto i = place(model, column); i < model.parameters.size() && model.parameters[i]->scope != PROJECT)
            parts.insert(model.parameters[i]->scope);
    while (!waiting.empty()) {
        const auto id = waiting.front();
        waiting.pop_front();
        const auto found = used.find(id);
        for (const auto &use : found == used.end() ? std::vector<Use>{} : found->second) {
            if (!use.part.empty())
                parts.insert(use.part);
            if (use.kind == "parameter" && seen.insert(use.id).second)
                waiting.push_back(use.id);
        }
    }
    std::vector<std::string> result;
    for (const auto &part : model.parts)
        if (parts.contains(part->id))
            result.push_back(part->id);
    return result;
}

ResolvedName resolve_name(const Model &model, const std::string &pattern, const std::string &variant) {
    ResolvedName result;
    for (std::size_t at = 0; at < pattern.size();) {
        if (pattern[at] != '{') {
            result.name += pattern[at++];
            continue;
        }
        const auto end = pattern.find('}', at);
        if (end == std::string::npos)
            return {.name = {}, .problem = "A { has no } after it"};
        const auto name = pattern.substr(at + 1, end - at - 1);
        at = end + 1;
        if (name == "variant") {
            if (variant.empty())
                return {.name = {}, .problem = "{variant} is only for the varied parts"};
            result.name += variant;
            continue;
        }
        const auto *parameter = for_name(model, name);
        if (!parameter)
            return {.name = {}, .problem = "There is no parameter called " + name};
        const auto *value = std::get_if<Quantity>(&parameter->value);
        if (!value)
            return {.name = {}, .problem = name + " has no value: " + std::get<Problem>(parameter->value).reason};
        result.name += in_name(model, *value);
    }
    for (auto &c : result.name)
        if (std::string_view("/\\:*?\"<>|").find(c) != std::string_view::npos)
            c = '-';
    if (result.name.find_first_not_of(' ') == std::string::npos)
        return {.name = {}, .problem = "A file needs a name"};
    return result;
}

} // namespace core::params
