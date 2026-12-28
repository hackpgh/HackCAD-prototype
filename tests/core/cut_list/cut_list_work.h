// A woodworking project with parts cut from stock, and what the views of the cut list say of it.
#pragma once

#include "../cabinet_work.h"
#include "core/stock/cut.h"
#include "core/stock/cut_list.h"
#include "core/stock/library.h"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cut_list_work {

using cabinet_work::sheet;
using cabinet_work::text;
using joint_work::command;
using joint_work::INCH;

inline core::Model woodworking() {
    auto model = joint_work::in_inches();
    model.type = model.based_on = "woodworking";
    return model;
}

/** A rough stock that is not in the library, such as thin maple. */
inline json::Value rough(const std::string &id, const std::string &name, double thickness) {
    const json::Value sizes{json::Object{{"thickness", {thickness * INCH}}, {"width", {6 * INCH}}, {"length", {96 * INCH}}}};
    return {json::Object{{"id", {id}}, {"name", {name}}, {"values", sizes}, {"actual", sizes}, {"nominal", sizes}, {"form", {std::string("rough")}},
                         {"grain", {true}}, {"material", {std::string("Maple")}}}};
}

struct Bench : joint_work::Shop {
    Bench() : joint_work::Shop(woodworking()) {}

    /** The stock for the project and what is cut next. */
    void use(json::Value stock) { params_fixtures::run(*this, command("use_stock", {{"stock", std::move(stock)}, {"project", {true}}})); }
    void use(const std::string &id) { use(sheet(id)); }

    /** Cuts a part from it, sizes as formulas, and gives its body. */
    std::string cut(const std::string &name, const std::string &length, const std::string &width, json::Object more = {}) {
        more.insert_or_assign("name", text(name));
        more.insert_or_assign("length", text(length));
        more.insert_or_assign("width", text(width));
        params_fixtures::run(*this, command("add_stock_cut", std::move(more)));
        return document().snapshot()->parts.back()->features.back()->id;
    }

    /** Mills the stock of the project. */
    void mill(const std::string &id, const std::string &size, const std::string &kind = "thickness") {
        params_fixtures::run(*this, command("change_stock", {{"id", {id}}, {"milled", {json::Object{{"kind", {kind}}, {"formula", {size}}}}}}));
    }

    void process(const std::string &body, const std::string &process) {
        params_fixtures::run(*this, command("set_process", {{"bodies", {json::Array{{body}}}}, {"process", {process}}}));
    }

    /** A view of the cut list, checked against its schema. */
    json::Value read(const std::string &name, const json::Value &args = {json::Object{}}) const {
        EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "");
        for (const auto &one : stock::cut_list_views())
            if (one.name == name) {
                const auto result = one.read(*this, args);
                EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result);
                return result;
            }
        throw std::runtime_error("no view " + name);
    }

    /** The rows as lines, `Leg × 4: 2 1/4 in, 2 1/4 in, 18 1/4 in (+1 in tenon)`, below a line with their stock. */
    std::vector<std::string> list(bool rough = false) const {
        std::vector<std::string> lines;
        const auto all = read("cut_list", {json::Object{{"rough", {rough}}}});
        for (const auto &group : *all.member("groups")->as<json::Array>()) {
            const auto *stock = group.member("stock");
            lines.push_back("[" + (stock ? *stock->member("name")->as<std::string>() : std::string("Pick a stock")) + "]");
            for (const auto &row : *group.member("rows")->as<json::Array>()) {
                const auto size = [&](const char *name) { return *row.member("shown")->member(name)->member("text")->as<std::string>(); };
                const auto *note = row.member("note");
                lines.push_back(*row.member("name")->as<std::string>() + " × " + std::to_string(static_cast<int>(*row.member("count")->as<double>())) + ": " +
                                size("thickness") + ", " + size("width") + ", " + size("length") + (note ? " (" + *note->as<std::string>() + ")" : ""));
            }
        }
        return lines;
    }

    /** A line of the lumber order by the name of its stock. */
    json::Value bought(const std::string &stock) const {
        const auto order = read("lumber_order");
        for (const auto &one : *order.member("stocks")->as<json::Array>())
            if (*one.member("stock")->member("name")->as<std::string>() == stock)
                return one;
        throw std::runtime_error("nothing of " + stock + " in " + json::write(order));
    }
};

inline double number(const json::Value &object, const char *name) {
    const auto *member = object.member(name);
    if (!member || !member->as<double>())
        throw std::runtime_error(std::string("no number ") + name + " in " + json::write(object));
    return *member->as<double>();
}

} // namespace cut_list_work
