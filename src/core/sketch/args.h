/**
 * @file
 * What the commands and views of sketches read from their arguments and give back, in one place (#180): a text, a list of
 * names, a point, and the answer of a view that cannot be given. The schema has checked the arguments before.
 */
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/sketch/curves.h"
#include "core/sketch/sketch.h"

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::sketch_args {

/** What a command gives: the changed document, or why it was refused. */
using Outcome = std::variant<Applied, Refusal>;

/** What a change of a sketch gives: the changed sketch, or why it was refused. */
using Changed = std::variant<sketch::Sketch, Refusal>;

/** A text argument; the schema has made sure that it is there. */
inline const std::string &text(const json::Value &args, std::string_view name) { return *args.member(name)->as<std::string>(); }

/** A list of texts, such as the IDs of rules; the schema has made sure that it is there. */
inline std::vector<std::string> names_in(const json::Value &args, std::string_view name) {
    std::vector<std::string> names;
    for (const auto &value : *args.member(name)->as<json::Array>())
        names.push_back(*value.as<std::string>());
    return names;
}

/** Two numbers as a point; nothing when there are more or fewer. */
inline std::optional<sketch::Vec> point_of(const json::Value &value) {
    const auto &numbers = *value.as<json::Array>();
    if (numbers.size() != 2)
        return {};
    return sketch::Vec{*numbers[0].as<double>(), *numbers[1].as<double>()};
}

/** A point as two numbers, x and y. */
inline json::Value pair(sketch::Vec at) { return {json::Array{{at.x}, {at.y}}}; }

/** The answer of a view that cannot be given, with the reason. */
inline json::Value problem(std::string text) { return {json::Object{{"problem", {std::move(text)}}}}; }

} // namespace core::sketch_args
