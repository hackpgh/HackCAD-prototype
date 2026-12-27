// Boards that meet, and the joints between them, for the tests of joinery and of what reads it.
#pragma once

#include "core/bodies.h"
#include "core/joints/joints.h"
#include "core/kernel/kernel.h"
#include "core/schema.h"
#include "core/session.h"
#include "params_fixtures.h"

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace joint_work {

inline constexpr double INCH = 25.4;

inline std::string command(const std::string &type, json::Object args) { return commands::make(type, json::write(json::Value{std::move(args)})); }

inline core::Model in_inches() {
    core::Model model;
    model.units = core::Units::inch_fractions;
    return model;
}

/** A project in inches to put boards in; each is a part with one body, extrude-1, extrude-2 and so on. */
struct Shop : core::Session {
    explicit Shop(core::Model model = in_inches()) : core::Session(core::Project{std::move(model), nullptr}) {}

    int boards = 0;

    /** A board from its low corner and its sizes in inches; `high` takes the place of the size along the way it is pulled. */
    std::string board(const std::string &name, std::array<double, 3> low, std::array<double, 3> size, const std::string &high = {},
                      const std::string &plane = "top") {
        ++boards;
        const auto number = std::to_string(boards);
        params_fixtures::run(*this, commands::part(name));
        // Across the plane, then along its normal.
        const std::size_t a = plane == "right" ? 1 : 0, b = plane == "right" ? 2 : 1, up = plane == "right" ? 0 : 2;
        const auto at = [](double u, double v) { return json::Value{json::Array{json::Value{u * INCH}, json::Value{v * INCH}}}; };
        const std::vector<json::Value> corners{at(low[a], low[b]), at(low[a] + size[a], low[b]), at(low[a] + size[a], low[b] + size[b]),
                                               at(low[a], low[b] + size[b])};
        json::Array lines;
        for (std::size_t i = 0; i < 4; ++i)
            lines.push_back({json::Object{{"id", {"line-" + std::to_string(i + 1)}}, {"kind", {std::string("line")}},
                                          {"start", corners[i]}, {"end", corners[(i + 1) % 4]}}});
        const std::string part = document().snapshot()->parts.back()->id;
        params_fixtures::run(*this, command("add_sketch", {{"part", {part}}, {"entities", {std::move(lines)}}, {"constraints", {json::Array{}}},
                                                           {"attachment", {json::Object{{"plane", {plane}}, {"offset", {low[up] * INCH}}}}}}));
        params_fixtures::run(*this, command("add_extrude", {{"part", {part}}, {"sketch", {"sketch-" + number}},
                                                            {"regions", {json::Array{json::Value{std::string("line-1+line-2+line-3+line-4")}}}},
                                                            {"distance", high.empty() ? json::Value{size[up] * INCH} : json::Value{high}},
                                                            {"operation", {std::string("new_body")}}}));
        return "extrude-" + number;
    }

    /** Joins two of them. */
    static std::string join(const std::string &kind, const std::string &first, const std::string &second, json::Object more = {}) {
        more.insert_or_assign("kind", json::Value{kind});
        more.insert_or_assign("first", json::Value{first});
        more.insert_or_assign("second", json::Value{second});
        return command("add_joint", std::move(more));
    }

    kernel::Shape shape(const std::string &body) const {
        const auto found = core::shape(*document().snapshot(), body);
        if (!found || !*found) {
            ADD_FAILURE() << body << " has no shape" << (found ? ": " + found->failure().reason : "");
            return *kernel::box(1, 1, 1);
        }
        return **found;
    }

    /** The sizes of the box around a body, in inches. */
    std::array<double, 3> size(const std::string &body) const {
        const auto box = kernel::bounding_box(shape(body));
        return {(box->high.x - box->low.x) / INCH, (box->high.y - box->low.y) / INCH, (box->high.z - box->low.z) / INCH};
    }

    /** Cubic inches. */
    double volume(const std::string &body) const { return kernel::volume_and_box(shape(body))->volume / (INCH * INCH * INCH); }

    /** Cubic inches that two bodies share. */
    double overlap(const std::string &a, const std::string &b) const {
        const auto both = kernel::combine(kernel::Boolean::intersect, shape(a), shape(b));
        return both ? kernel::volume_and_box(*both)->volume / (INCH * INCH * INCH) : 0;
    }

    json::Value view(const std::string &name, const json::Value &args = {json::Object{}}) const {
        EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "");
        for (const auto &one : joints::views())
            if (one.name == name) {
                const auto result = one.read(*this, args);
                EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result);
                return result;
            }
        ADD_FAILURE() << "no view " << name;
        return {};
    }

    /** The note of a part in the view `joints`; empty when it did not get longer. */
    std::string note(const std::string &body, const char *field = "note") const {
        const auto all = view("joints");
        for (const auto &one : *all.member("parts")->as<json::Array>())
            if (*one.member("body")->as<std::string>() == body)
                return std::string(field) == "note" ? *one.member("note")->as<std::string>() : *one.member("length")->member(field)->as<std::string>();
        return {};
    }
};

/** The frame of a table: four legs 2 1/4 in square, 42 × 20 in outside, and four aprons 3/4 × 4 in, set back 1/4 in. */
struct Table {
    std::vector<std::string> legs, aprons; ///< The long aprons are the first two.

    explicit Table(Shop &shop) {
        constexpr double LEG = 2.25, LONG = 42, WIDE = 20, HIGH = 29, SET = 0.25;
        for (const auto &[x, y] : {std::pair{0.0, 0.0}, std::pair{LONG - LEG, 0.0}, std::pair{LONG - LEG, WIDE - LEG}, std::pair{0.0, WIDE - LEG}})
            legs.push_back(shop.board("Leg", {x, y, 0}, {LEG, LEG, HIGH}));
        aprons.push_back(shop.board("Long apron", {LEG, SET, 25}, {LONG - 2 * LEG, 0.75, 4}));
        aprons.push_back(shop.board("Long apron 2", {LEG, WIDE - SET - 0.75, 25}, {LONG - 2 * LEG, 0.75, 4}));
        aprons.push_back(shop.board("Short apron", {SET, LEG, 25}, {0.75, WIDE - 2 * LEG, 4}));
        aprons.push_back(shop.board("Short apron 2", {LONG - SET - 0.75, LEG, 25}, {0.75, WIDE - 2 * LEG, 4}));
    }
};

} // namespace joint_work
