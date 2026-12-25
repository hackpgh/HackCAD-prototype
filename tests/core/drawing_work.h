// What the tests of drawing sheets share: planning, making and reading sheets, and finding things in what the views give.
#pragma once

#include "core/drawing/views.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"

namespace drawings {

inline constexpr double CLOSE = 0.001;
inline constexpr double INCH = 25.4;

inline json::Value args(const std::string &text) { return *json::parse(text); }

inline double number(const json::Value &value, const std::string &name) { return *value.member(name)->as<double>(); }

inline std::string text(const json::Value &value, const std::string &name) { return *value.member(name)->as<std::string>(); }

inline const json::Array &array(const json::Value &value, const std::string &name) { return *value.member(name)->as<json::Array>(); }

/** The view of a kind in a list of views; fails the test when there is none. */
inline const json::Value &view(const json::Value &read, const std::string &kind) {
    for (const auto &one : array(read, "views"))
        if (text(one, "kind") == kind)
            return one;
    ADD_FAILURE() << "no view " << kind << " in " << json::write(read);
    static const json::Value none{json::Object{{"kind", json::Value{std::string()}}}};
    return none;
}

inline json::Value plan(const core::Model &model, const std::string &wish) { return core::apart_views().at("sheet_plan")(model, args(wish), {}); }

inline json::Value sheet(const core::Model &model, const std::string &id) {
    return core::apart_views().at("sheet")(model, args(R"({"sheet":")" + id + R"("})"), {});
}

/** The command add_sheet that makes a sheet as a plan placed it. */
inline std::string add_sheet(const json::Value &planned) {
    json::Array views;
    for (const auto &one : array(planned, "views"))
        views.push_back({json::Object{{"kind", *one.member("kind")}, {"x", *one.member("x")}, {"y", *one.member("y")}}});
    const json::Object arguments{{"parts", *planned.member("parts")},
                                 {"size", *planned.member("size")},
                                 {"projection", *planned.member("projection")},
                                 {"layout", *planned.member("layout")},
                                 {"scale", *planned.member("scale")},
                                 {"views", {views}}};
    return commands::make("add_sheet", json::write(json::Value{arguments}));
}

/** The text of a cell of the title block of a sheet as `sheet` reads it. */
inline std::string cell(const json::Value &read, const std::string &name) {
    for (const auto &one : array(*read.member("titleBlock"), "cells"))
        if (text(one, "cell") == name)
            return text(one, "text");
    ADD_FAILURE() << "no cell " << name;
    return {};
}

inline std::size_t lines_of(const json::Value &one_view, const std::string &style) {
    std::size_t n = 0;
    for (const auto &line : array(one_view, "lines"))
        n += text(line, "style") == style;
    return n;
}

/** The numbers of the visible straight lines of a view. */
inline std::vector<std::vector<double>> visible_lines(const json::Value &one_view) {
    std::vector<std::vector<double>> all;
    for (const auto &line : array(one_view, "lines"))
        if (text(line, "style") == "visible" && text(line, "form") == "line") {
            std::vector<double> list;
            for (const auto &n : array(line, "numbers"))
                list.push_back(*n.as<double>());
            all.push_back(list);
        }
    return all;
}

/** What a view that is read apart gives. */
inline json::Value read(const core::Model &model, const std::string &name, const std::string &wish) {
    return core::apart_views().at(name)(model, args(wish), {});
}

/** Whether two rectangles on paper share some area. */
inline bool overlap(const json::Value &a, const json::Value &b) {
    return number(a, "x") < number(b, "x") + number(b, "width") && number(b, "x") < number(a, "x") + number(a, "width") &&
           number(a, "y") < number(b, "y") + number(b, "height") && number(b, "y") < number(a, "y") + number(a, "height");
}

} // namespace drawings
