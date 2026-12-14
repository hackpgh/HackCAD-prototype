/**
 * @file
 * The published schema of commands, events and queries, `include/hackcad/hc_schema.json`, and the check against it.
 */
#pragma once

#include "core/json.h"

#include <optional>
#include <string>
#include <string_view>

namespace schema {

/** The text of `hc_schema.json`; CMake builds it in (cmake/HackCADData.cmake). */
extern const std::string_view TEXT;

/** The schema, read once. */
const json::Value &published();

/** The version of commands and events. */
int version();

/** A part of the schema by its name in `$defs`; null when there is none. */
const json::Value *definition(std::string_view name);

/**
 * Checks a value against a rule written as JSON Schema, and returns what is wrong in plain words, with the name of the
 * field, or nothing. It knows the keywords that `hc_schema.json` uses and throws std::logic_error at any other, so that
 * none is ignored unnoticed.
 * @param field where the value is, such as `args.distance`; empty for the whole text
 */
std::optional<std::string> check(const json::Value &value, const json::Value &rule, const std::string &field = {});

} // namespace schema
