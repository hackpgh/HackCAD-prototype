/**
 * @file
 * The lists of an assembly as JSON, for what its files keep and show, and for the commands that take entries out of them.
 */
#pragma once

#include "core/assembly/instance.h"
#include "core/json.h"

#include <memory>
#include <optional>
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

/** Whether an object says yes to something; no when it says nothing of it. */
inline bool flag(const json::Value &value, const char *name) {
    const auto *given = value.member(name);
    return given && *given->as<bool>();
}

/** Takes entries out of a list by the IDs in `args.<field>`; the first that is not there otherwise. */
template <typename T> std::optional<std::string> take_out(std::vector<std::shared_ptr<const T>> &all, const json::Value &args, const char *field) {
    for (const auto &id : *args.member(field)->as<json::Array>())
        if (std::erase_if(all, [&](const auto &one) { return one->id == *id.as<std::string>(); }) == 0)
            return *id.as<std::string>();
    return std::nullopt;
}
/** What a command that deletes is called: the one, or how many. */
inline std::string counted(const json::Value &args, const char *field, const std::string &one, const char *many) {
    const auto count = args.member(field)->as<json::Array>()->size();
    return count == 1 ? one : std::to_string(count) + many;
}

} // namespace assembly
