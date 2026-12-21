/**
 * @file
 * Reads and writes JSON text (RFC 8259), the form of commands, events and the document.
 */
#pragma once

#include <functional>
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

/** Whether the bytes are UTF-8: no stray or missing bytes, no longer form than needed, no halves of pairs. */
bool is_utf8(std::string_view text);

/** Reads one JSON value; nothing for text that is not JSON in UTF-8, repeats a member name or nests over 64 deep. */
std::optional<Value> parse(std::string_view text);

/**
 * Writes a value without spaces, members in the order of their names, so that equal values give equal text. Reading a
 * number back gives exactly the same number, whatever the language of the computer. Numbers must be finite.
 */
std::string write(const Value &value);

/**
 * The same with every member and every item on a line of its own, indented, and a line feed at the end, so that a small
 * change of a file is a small difference.
 */
std::string write_lines(const Value &value);

} // namespace json
