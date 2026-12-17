// A document that tests give commands to, as a member would.
#pragma once

#include "core/commands.h"
#include "core/document.h"

#include <string>
#include <variant>

#include <gtest/gtest.h>

namespace commands {

struct Work {
    core::Document document{core::Model{}, core::builtin_commands()};

    std::string run(const std::string &command) {
        const auto done = document.execute(command);
        const auto *refusal = std::get_if<core::Refusal>(&done);
        return refusal ? refusal->reason : "ok";
    }
    void good(const std::string &command) { EXPECT_EQ(run(command), "ok") << command; }
    const core::Model &model() const { return *document.snapshot(); }
};

} // namespace commands
