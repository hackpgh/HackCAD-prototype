// Projects with printed plans, and what the view `plan_set` says of them.
#pragma once

#include "../cut_list/cut_list_work.h"
#include "core/plans/plans.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace plans_work {

using cut_list_work::command;
using cut_list_work::INCH;
using cut_list_work::text;

inline const json::Array &list(const json::Value &object, const char *name) {
    const auto *member = object.member(name);
    if (!member || !member->as<json::Array>())
        throw std::runtime_error(std::string("no list ") + name);
    return *member->as<json::Array>();
}
inline std::string word(const json::Value &object, const char *name) { return object.member(name) ? *object.member(name)->as<std::string>() : std::string(); }
inline std::size_t number(const json::Value &object, const char *name) { return static_cast<std::size_t>(cut_list_work::number(object, name)); }

inline json::Value read(const core::Model &model, const json::Value &args = {json::Object{}}) {
    EXPECT_EQ(schema::check(args, *schema::definition("query:plan_set")).value_or(""), "");
    const auto result = plans::apart_views().front().read(model, args, [] { return false; });
    EXPECT_EQ(schema::check(result, *schema::definition("view:plan_set")).value_or(""), "");
    return result;
}

struct Shop : cut_list_work::Bench {
    /** Says from what the parts of bodies are cut. */
    void stock(const std::string &id, const std::vector<std::string> &bodies) {
        json::Array parts;
        for (const auto &body : bodies)
            parts.push_back({document().snapshot()->parts.at(std::stoul(body.substr(body.find('-') + 1)) - 1)->id});
        params_fixtures::run(*this, command("use_stock", {{"stock", cut_list_work::sheet(id)}, {"parts", {std::move(parts)}}}));
    }

    /** A leg with a bow at one side: 1 1/2 in thick, its outline in inches from 0,0 in the plane XZ. */
    std::string bowed(const std::string &name, double x, double wide, double high, double bow) {
        ++boards;
        const auto step = std::to_string(boards);
        params_fixtures::run(*this, commands::part(name));
        const std::string part = document().snapshot()->parts.back()->id;
        const auto at = [](double u, double v) { return json::Value{json::Array{{u * INCH}, {v * INCH}}}; };
        const auto line = [&](const char *id, const json::Value &from, const json::Value &to) {
            return json::Value{json::Object{{"id", text(id)}, {"kind", text("line")}, {"start", from}, {"end", to}}};
        };
        const double radius = (high * high / 4 + bow * bow) / (2 * bow), half = std::asin(high / 2 / radius);
        json::Array shapes{line("line-1", at(x, 0), at(x + wide, 0)), line("line-2", at(x + wide, high), at(x, high)), line("line-3", at(x, high), at(x, 0)),
                           json::Value{json::Object{{"id", text("arc-1")}, {"kind", text("arc")}, {"center", at(x + wide + bow - radius, high / 2)}, {"radius", {radius * INCH}},
                                                    {"startAngle", {-half}}, {"endAngle", {half}}}}};
        params_fixtures::run(*this, command("add_sketch", {{"part", {part}}, {"entities", {std::move(shapes)}}, {"constraints", {json::Array{}}}, {"attachment", {json::Object{{"plane", text("front")}}}}}));
        params_fixtures::run(*this, command("add_extrude", {{"part", {part}}, {"sketch", {"sketch-" + step}}, {"regions", {json::Array{text("arc-1+line-2+line-3+line-1")}}},
                                                            {"distance", {1.5 * INCH}}, {"operation", text("new_body")}}));
        return "extrude-" + step;
    }

    json::Value plans(json::Object args = {}) const { return plans_work::read(*document().snapshot(), {std::move(args)}); }
    /** Keeps a choice for the project. */
    void choose(json::Object choice) { params_fixtures::run(*this, command("set_plan_set", std::move(choice))); }
};

/** Two equal sides and three equal shelves in plywood of 3/4 in, joined with dadoes (R-WOOD-019 TC-1). */
struct Bookshelf : Shop {
    std::vector<std::string> bodies;
    Bookshelf() {
        bodies = {board("Side", {0, 0, 0}, {0.75, 11.25, 36}), board("Side 2", {24.75, 0, 0}, {0.75, 11.25, 36})};
        for (int i = 0; i < 3; ++i)
            bodies.push_back(board(i == 0 ? "Shelf" : "Shelf " + std::to_string(i + 1), {0.75, 0, 4.0 + 12 * i}, {24, 11.25, 0.75}, {}, "right"));
        for (int side = 0; side < 2; ++side)
            for (int i = 2; i < 5; ++i)
                params_fixtures::run(*this, join("dado", bodies[static_cast<std::size_t>(side)], bodies[static_cast<std::size_t>(i)], {{"gap", text("0 in")}}));
        stock("plywood-3-4", bodies);
    }
};

/** A top whose length is `top_l`, a leg with a curved edge and two rails joined with a dado (TC-2). */
struct CoffeeTable : Shop {
    std::string top, leg, rail, stretcher;
    CoffeeTable() {
        params_fixtures::run(*this, params_fixtures::add("top_l", "44 in"));
        top = board("Top", {0, -10, 16}, {44, 20, 0.75}, "top_l", "right");
        leg = bowed("Leg", 4, 2, 16, 0.75);
        rail = board("Rail", {10, 0, 10}, {20, 0.75, 4});
        stretcher = board("Stretcher", {18, 0.75, 10}, {0.75, 8, 4});
        params_fixtures::run(*this, join("dado", rail, stretcher));
        stock("maple-8-4", {leg});
        stock("maple-4-4", {top, rail, stretcher});
    }
};

/** The titles of the sheets with their numbers of pages, those left out in brackets. */
inline std::vector<std::string> sheets(const json::Value &plans) {
    std::vector<std::string> result;
    for (const auto &one : list(plans, "sheets")) {
        const auto line = word(one, "title") + " " + std::to_string(number(one, "pages"));
        result.push_back(*one.member("chosen")->as<bool>() ? line : "(" + line + ")");
    }
    return result;
}

inline std::vector<std::string> titles(const json::Value &plans) {
    std::vector<std::string> result;
    for (const auto &one : list(plans, "pages"))
        result.push_back(word(one, "title"));
    return result;
}

/** All dimension texts of a page. */
inline std::vector<std::string> sizes(const json::Value &page) {
    std::vector<std::string> result;
    for (const auto &one : list(page, "dimensions"))
        result.push_back(word(one, "text"));
    return result;
}

inline bool has(const std::vector<std::string> &all, const std::string &one) { return std::ranges::find(all, one) != all.end(); }

/** All other texts of a page, one below the other. */
inline std::string words(const json::Value &page) {
    std::string result;
    for (const auto &one : list(page, "texts"))
        result += word(one, "text") + "\n";
    return result;
}

inline std::string cell(const json::Value &page, const std::string &name) {
    for (const auto &one : list(*page.member("titleBlock"), "cells"))
        if (word(one, "cell") == name)
            return word(one, "text");
    return {};
}

} // namespace plans_work
