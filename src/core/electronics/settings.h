/**
 * @file
 * Settings of a step as the code of boards reads them.
 */
#pragma once

#include "core/json.h"

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace core::electronics {

/** A number of the settings, or `otherwise`. */
inline double number(const json::Object &from, std::string_view name, double otherwise) {
    const auto found = from.find(name);
    const auto *value = found == from.end() ? nullptr : found->second.as<double>();
    return value ? *value : otherwise;
}

/** A list of texts of the settings; empty when there is none. */
inline std::vector<std::string> names(const json::Object &from, std::string_view name) {
    std::vector<std::string> all;
    const auto found = from.find(name);
    if (const auto *list = found == from.end() ? nullptr : found->second.as<json::Array>())
        for (const auto &one : *list)
            if (const auto *text = one.as<std::string>())
                all.push_back(*text);
    return all;
}

inline bool has(const std::vector<std::string> &all, const std::string &one) { return std::ranges::find(all, one) != all.end(); }

} // namespace core::electronics
