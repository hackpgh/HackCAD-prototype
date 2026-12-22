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
