/**
 * @file
 * The lists of an assembly as JSON, for what its files keep and show.
 */
#pragma once

#include "core/assembly/instance.h"
#include "core/json.h"

#include <string>
#include <utility>
#include <vector>

namespace assembly {

/** The twelve numbers of a place. */
inline json::Value numbers(const At &at) {
    json::Array list;
    for (const double number : at)
        list.push_back({number});
    return {std::move(list)};
}

/** A list of texts. */
inline json::Value texts(const std::vector<std::string> &all) {
    json::Array list;
    for (const auto &text : all)
        list.push_back({text});
    return {std::move(list)};
}

} // namespace assembly
