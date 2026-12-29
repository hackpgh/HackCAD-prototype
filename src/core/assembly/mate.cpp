#include "core/assembly/mate.h"

#include "core/eval/model_steps.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace assembly {
namespace {

using solver::Type;

constexpr std::array<std::string_view, 6> TYPES{"fastened", "revolute", "slider", "cylindrical", "planar", "ball"};
constexpr std::array<std::string_view, 4> SORTS{"whole", "line", "plane", "point"};

std::string text_or(const json::Value &value, const char *name, const char *otherwise) {
    const auto *given = value.member(name);
    return given ? *given->as<std::string>() : std::string(otherwise);
}
bool flag(const json::Value &value, const char *name) {
    const auto *given = value.member(name);
    return given && *given->as<bool>();
}

json::Value numbers(const At &at) {
    json::Array list;
    for (const double number : at)
        list.push_back({number});
    return {std::move(list)};
}
At numbers_in(const json::Value *value) {
    At at = HERE;
    if (const auto given = eval::model_steps::numbers_of(value, at.size()); !given.empty())
        std::copy(given.begin(), given.end(), at.begin());
    return at;
}

End end_of(const json::Value &value) {
    End end{.place = text_or(value, "place", ""), .on = text_or(value, "on", "part"), .frame = numbers_in(value.member("frame")), .state = text_or(value, "state", "")};
    if (auto name = core::attach::part_name_from(value.member("name")))
        end.name = std::move(*name);
    const auto sort = std::ranges::find(SORTS, text_or(value, "sort", "whole"));
    end.sort = sort == SORTS.end() ? Sort::whole : static_cast<Sort>(std::distance(SORTS.begin(), sort));
    return end;
}

json::Value to_json(const Limit &limit) {
    json::Object its{{"value", {limit.value}}};
    if (limit.formula)
        its.emplace("formula", *limit.formula);
    return {std::move(its)};
}
std::optional<Limit> limit_of(const json::Value &value, const char *name) {
    const auto *given = value.member(name);
    if (!given)
        return std::nullopt;
    Limit limit{.value = *given->member("value")->as<double>()};
    if (const auto *formula = given->member("formula"))
        limit.formula = *formula;
    return limit;
}

} // namespace

std::string_view name_of(Type type) { return TYPES[static_cast<std::size_t>(type)]; }
std::string_view name_of(Sort sort) { return SORTS[static_cast<std::size_t>(sort)]; }

std::optional<Type> type_named(std::string_view name) {
    const auto found = std::ranges::find(TYPES, name);
    return found == TYPES.end() ? std::nullopt : std::optional(static_cast<Type>(std::distance(TYPES.begin(), found)));
}

std::string said(Type type) {
    if (type == Type::fastened)
        return "Fixed";
    std::string word(name_of(type));
    word.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(word.front())));
    return word;
}

std::optional<std::size_t> freedom_named(Type type, std::string_view name) {
    const auto &all = solver::freedoms(type);
    const auto found = std::ranges::find(all, name);
    return found == all.end() ? std::nullopt : std::optional(static_cast<std::size_t>(std::distance(all.begin(), found)));
}

json::Value to_json(const End &end) {
    json::Object its{{"place", {end.place}}, {"on", {end.on}}, {"sort", {std::string(name_of(end.sort))}}, {"frame", numbers(end.frame)}};
    if (end.on != "part")
        its.emplace("name", core::attach::to_json(end.name));
    if (!end.state.empty())
        its.emplace("state", json::Value{end.state});
    return {std::move(its)};
}

json::Value to_json(const Mate &mate) {
    auto known = mate.unknown;
    known.insert_or_assign("id", json::Value{mate.id});
    known.insert_or_assign("type", json::Value{std::string(name_of(mate.type))});
    if (!mate.parent.empty())
        known.insert_or_assign("parent", json::Value{mate.parent});
    known.insert_or_assign("still", to_json(mate.still));
    known.insert_or_assign("moving", to_json(mate.moving));
    if (mate.offset != HERE)
        known.insert_or_assign("offset", numbers(mate.offset));
    json::Object values, limits;
    const auto &names = solver::freedoms(mate.type);
    for (std::size_t i = 0; i < names.size(); ++i) {
        const std::string name(names[i]);
        if (mate.values[i] != 0)
            values.emplace(name, json::Value{mate.values[i]});
        json::Object ends;
        if (mate.limits[i].lowest)
            ends.emplace("lowest", to_json(*mate.limits[i].lowest));
        if (mate.limits[i].highest)
            ends.emplace("highest", to_json(*mate.limits[i].highest));
        if (!ends.empty())
            limits.emplace(name, json::Value{std::move(ends)});
    }
    if (!values.empty())
        known.insert_or_assign("values", json::Value{std::move(values)});
    if (!limits.empty())
        known.insert_or_assign("limits", json::Value{std::move(limits)});
    if (mate.automatic)
        known.insert_or_assign("automatic", json::Value{true});
    return {std::move(known)};
}

Mate mate_of(const json::Value &value) {
    Mate mate{.id = text_or(value, "id", ""),
              .parent = text_or(value, "parent", ""),
              .type = type_named(text_or(value, "type", "")).value_or(Type::fastened),
              .still = end_of(*value.member("still")),
              .moving = end_of(*value.member("moving")),
              .offset = numbers_in(value.member("offset")),
              .automatic = flag(value, "automatic")};
    const auto &names = solver::freedoms(mate.type);
    const auto *values = value.member("values"), *limits = value.member("limits");
    for (std::size_t i = 0; i < names.size(); ++i) {
        const std::string name(names[i]);
        if (const auto *one = values ? values->member(name) : nullptr)
            mate.values[i] = *one->as<double>();
        if (const auto *one = limits ? limits->member(name) : nullptr)
            mate.limits[i] = {.lowest = limit_of(*one, "lowest"), .highest = limit_of(*one, "highest")};
    }
    constexpr std::array<std::string_view, 9> KNOWN{"id", "type", "parent", "still", "moving", "offset", "values", "limits", "automatic"};
    for (const auto &[name, member] : *value.as<json::Object>())
        if (std::ranges::find(KNOWN, name) == KNOWN.end())
            mate.unknown.emplace(name, member);
    return mate;
}

} // namespace assembly
