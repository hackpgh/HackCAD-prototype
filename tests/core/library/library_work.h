// What the tests of the library share: the built-in parts, changed copies of their files, and measures of their shapes.
#pragma once

#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/library/build.h"
#include "core/library/part.h"

#include <gtest/gtest.h>

#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>

namespace library_work {

// A built-in part; the test stops when there is none.
inline const library::Part &builtin(std::string_view id) {
    const auto *part = library::find_part(library::builtin_library(), id);
    if (!part)
        throw std::runtime_error("no built-in part " + std::string(id));
    return *part;
}

// The file of a part as JSON, to change.
inline json::Value file_of(const library::Part &part) { return *json::parse(part.text); }

// A member of an object, to change; made when it is not there.
inline json::Value &at(json::Value &object, const std::string &name) { return std::get<json::Object>(object.content)[name]; }

// A changed copy of a part's file.
inline std::string changed(const library::Part &part, const std::function<void(json::Value &)> &change) {
    auto file = file_of(part);
    change(file);
    return json::write(file);
}

// The reason that a text is refused for; empty when it is read.
inline std::string refusal_of(std::string_view text) {
    const auto read = library::read_part(text);
    const auto *refusal = std::get_if<core::Refusal>(&read);
    return refusal ? refusal->reason : std::string();
}

// The solid of a size; the test fails when it does not build.
inline kernel::Shape solid(const library::Part &part, std::string_view size) {
    auto built = library::build(part, size);
    if (const auto *refusal = std::get_if<core::Refusal>(&built))
        throw std::runtime_error(refusal->reason);
    return std::get<kernel::Shape>(built);
}

// Volume and box.
inline kernel::Measures measures(const kernel::Shape &shape) {
    const auto measured = kernel::measure(shape);
    if (!measured)
        throw std::runtime_error(measured.failure().reason);
    return *measured;
}

} // namespace library_work
