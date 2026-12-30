// A bookshelf and what the test fit and the build order say of it, for their tests.
#pragma once

#include "core/assembly/assembly.h"
#include "joint_work.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

namespace assembly_work {

using joint_work::command;
using joint_work::INCH;

/** A view of the module assembly, checked against its schema. */
inline json::Value look(const core::Session &session, const std::string &name, const json::Value &args = {json::Object{}}) {
    for (const auto &one : assembly::views())
        if (one.name == name) {
            const auto result = one.read(session, args);
            EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result);
            return result;
        }
    throw std::runtime_error("no view " + name);
}

inline json::Array places(const core::Session &session) { return *look(session, "test_fit").member("places")->as<json::Array>(); }
inline json::Array steps(const core::Session &session) { return *look(session, "build_order").member("steps")->as<json::Array>(); }

inline std::string text_of(const json::Value &one, const char *name) {
    const auto *value = one.member(name);
    return value && value->as<std::string>() ? *value->as<std::string>() : std::string();
}
inline double number_of(const json::Value &one, const char *name) { return *one.member(name)->as<double>(); }

/** Such as `gap 0.0625 Shelf in Left side; overlap …`, sizes in inches to a tenth of a thousandth. */
inline std::string said(const json::Array &places) {
    std::string all;
    for (const auto &one : places) {
        char size[32];
        std::snprintf(size, sizeof size, "%.4f", number_of(one, "mm") / INCH);
        all += (all.empty() ? "" : "; ") + text_of(one, "kind") + " " + size + " " + text_of(one, "secondName") + " in " + text_of(one, "firstName");
    }
    return all;
}

/** The names of the parts in the build order. */
inline std::vector<std::string> names(const json::Array &steps) {
    std::vector<std::string> all;
    for (const auto &one : steps)
        all.push_back(text_of(one, "name"));
    return all;
}

/** Two sides 36 in high and three shelves of 24 in between them, in dadoes with room for glue. */
struct Bookshelf : joint_work::Shop {
    std::string left, right;
    std::vector<std::string> shelves;

    /** @param length the formula for the length of the second shelf; 24 in as a number when empty */
    explicit Bookshelf(const std::string &length = {}, const std::string &gap = "1/32 in") {
        if (!length.empty() && length.find("shelf_l") != std::string::npos)
            params_fixtures::run(*this, params_fixtures::add("shelf_l", "24 in"));
        left = board("Left side", {0, 0, 0}, {0.75, 11.25, 36});
        right = board("Right side", {24.75, 0, 0}, {0.75, 11.25, 36});
        for (int i = 0; i < 3; ++i)
            shelves.push_back(board(i == 0 ? "Shelf" : "Shelf " + std::to_string(i + 1), {0.75, 0, 4.0 + 12 * i}, {24, 11.25, 0.75}, i == 1 ? length : "", "right"));
        for (const auto &side : {left, right})
            for (const auto &shelf : shelves)
                params_fixtures::run(*this, join("dado", side, shelf, {{"gap", {gap}}}));
    }
};

} // namespace assembly_work
