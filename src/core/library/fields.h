/**
 * @file
 * Reading the entries of a library file: what part.cpp and electronic.cpp share. Every fault becomes a refusal that names it.
 */
#pragma once

#include "core/json.h"
#include "core/refusal.h"

#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace library::fields {

/** The first member of an object that is not one of `known`. */
inline std::optional<core::Refusal> unknown_entry(const json::Value &object, const std::set<std::string, std::less<>> &known, std::string_view of) {
    for (const auto &[key, member] : *object.as<json::Object>())
        if (known.count(key) == 0)
            return core::Refusal{"Unknown entry \"" + key + "\" in " + std::string(of) + ". This HackCAD reads only the entries that it knows."};
    return std::nullopt;
}

/** The text of a member; empty when it is missing or no text. */
inline std::string text(const json::Value &object, std::string_view name) {
    const auto *member = object.member(name);
    const auto *found = member ? member->as<std::string>() : nullptr;
    return found ? *found : std::string();
}

/** The texts of a list; none when it is missing or no list. */
inline std::vector<std::string> texts(const json::Value *list) {
    std::vector<std::string> result;
    if (const auto *items = list ? list->as<json::Array>() : nullptr)
        for (const auto &item : *items)
            if (const auto *one = item.as<std::string>())
                result.push_back(*one);
    return result;
}

/** As many numbers as asked for, or nothing. */
template <std::size_t N> std::optional<std::array<double, N>> numbers(const json::Value *value) {
    const auto *list = value ? value->as<json::Array>() : nullptr;
    if (!list || list->size() != N)
        return std::nullopt;
    std::array<double, N> result{};
    for (std::size_t i = 0; i < N; ++i) {
        const auto *number = (*list)[i].as<double>();
        if (!number)
            return std::nullopt;
        result[i] = *number;
    }
    return result;
}

/** A list member, or a refusal that names it. */
inline std::variant<const json::Array *, core::Refusal> list_of(const json::Value &file, std::string_view name, bool required) {
    const auto *member = file.member(name);
    if (!member)
        return required ? std::variant<const json::Array *, core::Refusal>(core::Refusal{"The part has no \"" + std::string(name) + "\"."})
                        : std::variant<const json::Array *, core::Refusal>(static_cast<const json::Array *>(nullptr));
    if (const auto *list = member->as<json::Array>())
        return list;
    return core::Refusal{"\"" + std::string(name) + "\" is not a list."};
}

} // namespace library::fields
