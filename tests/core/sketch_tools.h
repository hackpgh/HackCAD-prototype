// What the tests of the tools that change a sketch have in common.
#pragma once

#include "core/sketch/edit.h"
#include "core/sketch/solver.h"
#include "sketch_fixtures.h"

#include <gtest/gtest.h>

#include <variant>

namespace fixtures {

/** What a tool made, when it made something without a conflict; its rules are met and none of them is one too many. */
inline sketch::Edited done(const sketch::Edit &edit) {
    if (const auto *refused = std::get_if<sketch::Refused>(&edit)) {
        ADD_FAILURE() << refused->why;
        return {};
    }
    const auto &made = std::get<sketch::Edited>(edit);
    EXPECT_LE(worst_miss(made.sketch), 1e-6);
    const auto analysis = sketch::analyse(made.sketch);
    EXPECT_TRUE(analysis.conflicting.empty()) << "conflict";
    EXPECT_TRUE(analysis.redundant.empty()) << "redundant";
    return made;
}
/** Why a tool refused; a failure when it did not. */
inline sketch::Refused refused(const sketch::Edit &edit) {
    const auto *no = std::get_if<sketch::Refused>(&edit);
    EXPECT_TRUE(no);
    return no ? *no : sketch::Refused{};
}

} // namespace fixtures
