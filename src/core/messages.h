/**
 * @file
 * The messages the core sends instead of finished sentences (R-APP-027 C2): an ID with named values, such as
 * {"id": "bodies exported", "values": {"count": 3}}. The shell makes the sentence in the member's language; the register
 * gives the English, the source of every translation, with a form for one and one for several.
 */
#pragma once
#include "core/json.h"

#include <span>
#include <string>
#include <string_view>

namespace messages {

/** A message that the core can send: its English for a count of one and for any other count; {name} stands for a value. */
struct Message {
    std::string_view id, one, other;
};

/** Every message, in the order of their IDs. */
std::span<const Message> all();
/** A message to send: its ID, which must be registered, and its values. */
json::Value make(std::string_view id, json::Object values);
/** The register as JSON, {"messages": [{"id", "one", "other"}…]}. */
std::string register_text();

} // namespace messages
