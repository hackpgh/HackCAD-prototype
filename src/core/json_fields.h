/**
 * @file
 * Reading the fields of a JSON object that may be missing or of another type, and keeping those that are not known: what the
 * records of the document that keep unknown fields (sheets, the netlist, layouts) share.
 */
#pragma once

#include "core/json.h"

#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace json_fields {

/** The text of a member; empty when it is missing or no text. */
inline std::string text_of(const json::Value &value, std::string_view name) {
    const auto *found = value.member(name);
    const auto *text = found ? found->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** The number of a member; `otherwise` when it is missing or no number. */
inline double number_of(const json::Value &value, std::string_view name, double otherwise) {
    const auto *found = value.member(name);
    const auto *number = found ? found->as<double>() : nullptr;
    return number ? *number : otherwise;
}

/** The yes or no of a member; `otherwise` when it is missing or neither. */
inline bool yes(const json::Value &value, std::string_view name, bool otherwise) {
    const auto *found = value.member(name);
    const auto *flag = found ? found->as<bool>() : nullptr;
    return flag ? *flag : otherwise;
}

/** The texts of a list; empty when it is missing. What is no text is left out. */
inline std::vector<std::string> texts(const json::Value *list) {
    std::vector<std::string> result;
    if (const auto *all = list ? list->as<json::Array>() : nullptr)
        for (const auto &one : *all)
            if (const auto *text = one.as<std::string>())
                result.push_back(*text);
    return result;
}

/** The fields of an object that are not known. */
inline json::Object others(const json::Value &value, std::initializer_list<std::string_view> known) {
    json::Object rest;
    if (const auto *object = value.as<json::Object>())
        for (const auto &[name, field] : *object) {
            bool listed = false;
            for (const auto one : known)
                listed = listed || one == name;
            if (!listed)
                rest.emplace(name, field);
        }
    return rest;
}

/** Known fields over the unknown ones. */
inline json::Value joined(const json::Object &unknown, json::Object known) {
    for (const auto &[name, field] : unknown)
        known.emplace(name, field);
    return {std::move(known)};
}

} // namespace json_fields
