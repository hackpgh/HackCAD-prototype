#include "core/schema.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>

namespace schema {
namespace {

constexpr char BYTES[] = {
#include "hc_schema.inc" // made by CMake, with a zero at the end
};

using Problem = std::optional<std::string>;

/** A field's name as people read it. */
std::string quoted(const std::string &field) { return field.empty() ? "The text" : "`" + field + "`"; }

/** The name of a member of a field. */
std::string inside(const std::string &field, const std::string &member) {
    return field.empty() ? member : field + "." + member;
}

/** Whether a value is of a JSON Schema type. */
bool is_type(const json::Value &value, const std::string &type) {
    const auto *number = value.as<double>();
    return (type == "object" && value.as<json::Object>()) || (type == "array" && value.as<json::Array>()) ||
           (type == "string" && value.as<std::string>()) || (type == "boolean" && value.as<bool>()) || (type == "number" && number) ||
           (type == "integer" && number && std::trunc(*number) == *number) ||
           (type == "null" && std::holds_alternative<std::monostate>(value.content));
}

/** Whether two texts or two numbers are the same. */
bool same(const json::Value &a, const json::Value &b) {
    const auto *text = a.as<std::string>(), *other_text = b.as<std::string>();
    const auto *number = a.as<double>(), *other_number = b.as<double>();
    const auto *truth = a.as<bool>(), *other_truth = b.as<bool>();
    return (text && other_text && *text == *other_text) || (number && other_number && *number == *other_number) || (truth && other_truth && *truth == *other_truth);
}

/** The checks for objects. */
Problem check_object(const json::Object &value, const std::string &keyword, const json::Value &wanted,
                     const json::Value &rule, const std::string &field) {
    if (keyword == "required") {
        for (const auto &name : *wanted.as<json::Array>())
            if (!value.contains(*name.as<std::string>()))
                return quoted(inside(field, *name.as<std::string>())) + " is missing.";
    } else if (keyword == "properties") {
        for (const auto &[name, member_rule] : *wanted.as<json::Object>())
            if (const auto found = value.find(name); found != value.end())
                if (auto problem = check(found->second, member_rule, inside(field, name)))
                    return problem;
    } else if (keyword == "additionalProperties") {
        for (const auto &[name, member] : value)
            if (const auto *known = rule.member("properties"); !known || !known->member(name)) {
                if (wanted.as<bool>())
                    return quoted(inside(field, name)) + " is not a known field.";
                if (auto problem = check(member, wanted, inside(field, name)))
                    return problem;
            }
    } else if (keyword == "minProperties" && static_cast<double>(value.size()) < *wanted.as<double>()) {
        return quoted(field) + " needs at least " + json::write(wanted) + " fields.";
    }
    return {};
}

/** The checks for numbers. */
Problem check_number(double value, const std::string &keyword, const json::Value &wanted, const std::string &field) {
    const double limit = *wanted.as<double>();
    if (keyword == "minimum" && value < limit)
        return quoted(field) + " must be at least " + json::write(wanted) + ".";
    if (keyword == "exclusiveMinimum" && value <= limit)
        return quoted(field) + " must be more than " + json::write(wanted) + ".";
    if (keyword == "maximum" && value > limit)
        return quoted(field) + " must be at most " + json::write(wanted) + ".";
    if (keyword == "exclusiveMaximum" && value >= limit)
        return quoted(field) + " must be less than " + json::write(wanted) + ".";
    return {};
}

/** Whether the keyword is one of the list. */
template <std::size_t N> bool one_of(const std::string &keyword, const std::array<std::string_view, N> &list) {
    return std::find(list.begin(), list.end(), keyword) != list.end();
}

constexpr std::array<std::string_view, 4> FOR_READERS{"$schema", "title", "description", "$defs"};
constexpr std::array<std::string_view, 4> FOR_OBJECTS{"required", "properties", "additionalProperties",
                                                      "minProperties"};
constexpr std::array<std::string_view, 4> FOR_NUMBERS{"minimum", "exclusiveMinimum", "maximum", "exclusiveMaximum"};

/** One keyword of a rule. */
Problem check_keyword(const json::Value &value, const std::string &keyword, const json::Value &wanted,
                      const json::Value &rule, const std::string &field) {
    if (one_of(keyword, FOR_READERS))
        return {};
    if (one_of(keyword, FOR_OBJECTS))
        return value.as<json::Object>() ? check_object(*value.as<json::Object>(), keyword, wanted, rule, field)
                                        : std::nullopt;
    if (one_of(keyword, FOR_NUMBERS))
        return value.as<double>() ? check_number(*value.as<double>(), keyword, wanted, field) : std::nullopt;

    if (keyword == "type") {
        if (const auto *types = wanted.as<json::Array>()) {
            if (std::none_of(types->begin(), types->end(), [&](const auto &type) { return is_type(value, *type.template as<std::string>()); }))
                return quoted(field) + " must be of one of the JSON types " + json::write(wanted) + ".";
        } else if (const auto &type = *wanted.as<std::string>(); !is_type(value, type)) {
            return quoted(field) + " must be of the JSON type " + type + ".";
        }
    } else if (keyword == "const") {
        if (!same(value, wanted))
            return quoted(field) + " must be " + json::write(wanted) + ".";
    } else if (keyword == "enum") {
        const auto &allowed = *wanted.as<json::Array>();
        if (std::none_of(allowed.begin(), allowed.end(), [&](const auto &item) { return same(value, item); }))
            return quoted(field) + " must be one of " + json::write(wanted) + ".";
    } else if (keyword == "minLength") {
        const auto *text = value.as<std::string>();
        const auto starts = [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; };
        if (text && static_cast<double>(std::count_if(text->begin(), text->end(), starts)) < *wanted.as<double>())
            return quoted(field) + " must not be shorter than " + json::write(wanted) + ".";
    } else if (keyword == "items") {
        if (const auto *items = value.as<json::Array>())
            for (std::size_t i = 0; i < items->size(); ++i)
                if (auto problem = check((*items)[i], wanted, field + "[" + std::to_string(i) + "]"))
                    return problem;
    } else if (keyword == "$ref") {
        const auto *target = definition(wanted.as<std::string>()->substr(std::string_view("#/$defs/").size()));
        if (!target)
            throw std::logic_error("hc_schema.json has no " + *wanted.as<std::string>());
        return check(value, *target, field);
    } else if (keyword == "allOf") {
        for (const auto &part : *wanted.as<json::Array>())
            if (auto problem = check(value, part, field))
                return problem;
    } else if (keyword == "oneOf") {
        const auto &forms = *wanted.as<json::Array>();
        const auto fits = [&](const json::Value &form) { return !check(value, form, field); };
        if (std::count_if(forms.begin(), forms.end(), fits) != 1)
            return quoted(field) + " has none of the forms that are allowed.";
    } else {
        throw std::logic_error("hc_schema.json uses `" + keyword + "`, which the core does not check");
    }
    return {};
}

} // namespace

constinit const std::string_view TEXT{BYTES, sizeof BYTES - 1};

const json::Value &published() {
    static const json::Value schema = json::parse(TEXT).value();
    return schema;
}

int version() { return static_cast<int>(*definition("version")->member("const")->as<double>()); }

const json::Value *definition(std::string_view name) { return published().member("$defs")->member(name); }

std::optional<std::string> check(const json::Value &value, const json::Value &rule, const std::string &field) {
    for (const auto &[keyword, wanted] : *rule.as<json::Object>())
        if (auto problem = check_keyword(value, keyword, wanted, rule, field))
            return problem;
    return {};
}

} // namespace schema
