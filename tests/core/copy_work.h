// Sketches put into parts and read again, for the tests of copies and of linked instances.
#pragma once

#include "core/model.h"
#include "core/refusal.h"
#include "core/sketch/commands.h"
#include "core/sketch/sketch.h"

#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "commands.h"

namespace copy_work {

inline std::string add_sketch(const std::string &part, const std::string &attachment, const sketch::Sketch &drawn) {
    const json::Value shapes{sketch::to_json(drawn)};
    return commands::make("add_sketch", R"({"part":")" + part + R"(","entities":)" + json::write(*shapes.member("entities")) +
                                            R"(,"constraints":)" + json::write(*shapes.member("constraints")) + R"(,"attachment":)" + attachment + "}");
}

inline sketch::Sketch drawing(const core::Model &model, const std::string &id) {
    auto read = core::sketch_commands::read(model, id);
    if (const auto *refused = std::get_if<core::Refusal>(&read)) {
        ADD_FAILURE() << refused->reason;
        return {};
    }
    return std::get<sketch::Sketch>(read);
}

inline void expect_centre(const sketch::Sketch &s, const std::string &id, double x, double y) {
    const auto *found = s.find(id);
    ASSERT_NE(found, nullptr) << id;
    EXPECT_NEAR(found->numbers[0], x, 1e-6) << id;
    EXPECT_NEAR(found->numbers[1], y, 1e-6) << id;
}

} // namespace copy_work
