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
    Message{.id = "process body not ready",
            .one = "{names} cannot be exported. {reason}",
            .other = "These {count} bodies cannot be exported: {names}. The first: {reason}"},
    Message{.id = "process files later",
            .one = "Nothing to write yet: HackCAD cannot make this file yet.",
            .other = "Nothing to write yet: HackCAD cannot make these {count} files yet."},
    Message{.id = "process no flat face",
            .one = "{names} has no flat face to cut out of a sheet.",
            .other = "These {count} bodies have no flat face to cut out of a sheet: {names}."},
    Message{.id = "process not written",
            .one = "{names} could not be written: {reason}.",
            .other = "These {count} files could not be written: {names}. The reason: {reason}."},
    Message{.id = "process open contour",
            .one = "{names} has an open contour: close it before it is cut.",
            .other = "These {count} bodies have an open contour: {names}. Close them before they are cut."},
    Message{.id = "process outline crosses",
            .one = "The outline of {names} crosses itself, so it cannot be cut.",
            .other = "The outlines of these {count} bodies cross themselves, so they cannot be cut: {names}."},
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
