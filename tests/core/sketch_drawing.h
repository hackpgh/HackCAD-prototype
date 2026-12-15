// Drawing in a sketch as the tools do, for the tests of shapes and of the rules that come with them.
#pragma once

#include "core/sketch/shapes.h"
#include "core/sketch/solver.h"
#include "sketch_fixtures.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace fixtures {

/** A request without automatic rules. */
inline sketch::Request plain(std::string shape, std::vector<sketch::Vec> points,
                             std::vector<std::optional<double>> values = {}) {
    sketch::Request request;
    request.shape = std::move(shape);
    request.points = std::move(points);
    request.values = std::move(values);
    request.automatic = false;
    return request;
}
/** A request with them, at 10 pixels to the mm, so that 8 pixels are 0.8 mm. */
inline sketch::Request helped(std::string shape, std::vector<sketch::Vec> points,
                              std::vector<std::optional<double>> values = {}) {
    auto request = plain(std::move(shape), std::move(points), std::move(values));
    request.automatic = true;
    request.reach = 0.8;
    return request;
}

/** Draws what can be drawn, and checks that its rules are met and none of them says again what others say. */
inline sketch::Drawn drawn(const Sketch &on, const sketch::Request &request) {
    auto result = sketch::draw(on, request);
    if (const auto *why = std::get_if<std::string>(&result)) {
        ADD_FAILURE() << request.shape << ": " << *why;
        return {on, {}, {}, {}, {}};
    }
    auto made = std::get<sketch::Drawn>(std::move(result));
    EXPECT_LE(worst_miss(made.sketch), 1e-6) << request.shape;
    const auto analysis = sketch::analyse(made.sketch);
    EXPECT_TRUE(analysis.conflicting.empty() && analysis.redundant.empty()) << request.shape;
    return made;
}
/** Why a shape cannot be drawn; empty when it can. */
inline std::string refusal(const Sketch &on, const sketch::Request &request) {
    const auto result = sketch::draw(on, request);
    const auto *why = std::get_if<std::string>(&result);
    return why ? *why : std::string();
}

/** The types of the rules that came with a shape. */
inline std::vector<std::string> added(const sketch::Drawn &made) {
    std::vector<std::string> types;
    for (const auto &one : made.rules)
        types.push_back(one.rule.type);
    return types;
}
using Types = std::vector<std::string>;

/** How many rules of a type a sketch has. */
inline long count(const Sketch &s, const std::string &type) {
    return std::count_if(s.constraints.begin(), s.constraints.end(), [&](const auto &c) { return c.type == type; });
}
/** The value of the only dimension of a type. */
inline double value_of(const Sketch &s, const std::string &type) {
    EXPECT_EQ(count(s, type), 1) << type;
    for (const auto &c : s.constraints)
        if (c.type == type)
            return c.value.value_or(0);
    return 0;
}

} // namespace fixtures
