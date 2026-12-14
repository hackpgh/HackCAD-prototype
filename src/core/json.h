/**
 * @file
 * Reads JSON text (RFC 8259), the form commands have in the C interface.
 */
#pragma once

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace json {

struct Value;
/** A JSON array. */
using Array = std::vector<Value>;
/** A JSON object. */
using Object = std::map<std::string, Value, std::less<>>;

/** Any JSON value; `std::monostate` is null. */
struct Value {
    std::variant<std::monostate, bool, double, std::string, Array, Object> content;

    /** The content if it is a T, otherwise null. */
    template <typename T> const T *as() const { return std::get_if<T>(&content); }
    /** The member of an object, or null when this is no object or has no such member. */
    const Value *member(std::string_view name) const;
};

/** Reads one JSON value; nothing for text that is not JSON, repeats a member name or nests more than 64 deep. */
std::optional<Value> parse(std::string_view text);

} // namespace json
