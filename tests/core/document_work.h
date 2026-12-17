// What the tests of the document store share (R-APP-001, R-APP-002): its text, a command that must succeed, the reason why one
// was refused, the document of R-APP-001 TC-1, and the members of an event.
#pragma once

#include "core/document.h"
#include "core/json.h"
#include "core/model.h"
#include "core/units.h"

#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "commands.h"

namespace document_work {

using core::Document;

inline std::string text(const Document &document) {
    return std::string(core::name_of(document.snapshot()->units)) + core::write(*document.snapshot());
}

// Runs a command that must succeed.
inline void run(Document &document, const std::string &command) {
    const auto result = document.execute(command);
    if (const auto *refusal = std::get_if<core::Refusal>(&result))
        FAIL() << command << ": " << refusal->reason;
}

// The reason why a command was refused; empty when it was not.
inline std::string refusal(Document &document, const std::string &command) {
    const auto result = document.execute(command);
    const auto *refused = std::get_if<core::Refusal>(&result);
    return refused ? refused->reason : "";
}

// The document of R-APP-001 TC-1.
inline void build_base(Document &document) {
    run(document, commands::part("Box"));
    run(document, commands::extrude("part-1", 40, 20, 10));
    run(document, commands::make("rename_part", R"({"part":"part-1","name":"Base"})"));
    run(document, commands::distance("extrude-1", 12));
}

// The IDs in one list of an event.
inline std::string ids(const json::Value &event, const char *list) {
    std::string result;
    for (const auto &entity : *event.member(list)->as<json::Array>())
        result += *entity.member("kind")->as<std::string>() + " " + *entity.member("id")->as<std::string>() + ";";
    return result;
}

inline std::string member(const json::Value &event, const char *name) { return *event.member(name)->as<std::string>(); }

} // namespace document_work
