#include "core/messages.h"

#include <array>
#include <cassert>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace messages {

namespace {

constexpr std::array REGISTER{
    Message{.id = "3mf on no plate",
            .one = "{names} is on no plate, so it is left out. Pack the plates again on the Print tab.",
            .other = "These {count} bodies are on no plate, so they are left out: {names}. Pack the plates again on the Print tab."},
    Message{.id = "3mf plates out of date",
            .one = "The plates are out of date, so the body is placed by itself. Pack it again on the Print tab to use the plates.",
            .other = "The plates are out of date, so the {count} bodies lie side by side. Pack them again on the Print tab to use them."},
    Message{.id = "3mf slot 1",
            .one = "{names} has no slot of its own, so it is printed from slot 1.",
            .other = "These {count} bodies have no slot of their own, so they are printed from slot 1: {names}."},
    Message{.id = "3mf slot over 16",
            .one = "{names} uses slot {slot}, but slicers know 16 slots: its faces in slots over 16 keep the body's slot.",
            .other = "These {count} bodies use slots up to {slot}, but slicers know 16 slots: their faces in slots over 16 keep each body's slot: {names}."},
    Message{.id = "bodies exported", .one = "Exported {count} body", .other = "Exported {count} bodies"},
};

} // namespace

std::span<const Message> all() { return REGISTER; }

json::Value make(std::string_view id, json::Object values) {
    [[maybe_unused]] bool known = false;
    for (const auto &message : REGISTER)
        known = known || message.id == id;
    assert(known && "every message the core sends is in the register");
    return {json::Object{{"id", {std::string(id)}}, {"values", {std::move(values)}}}};
}

std::string register_text() {
    json::Array list;
    for (const auto &message : REGISTER)
        list.push_back({json::Object{{"id", {std::string(message.id)}}, {"one", {std::string(message.one)}},
                                     {"other", {std::string(message.other)}}}});
    return json::write({json::Object{{"messages", {std::move(list)}}}});
}

} // namespace messages
