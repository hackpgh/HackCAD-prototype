// A project in inches with a sheet for the panels, and what the views say of its cabinets, for the tests of cabinets and drawers.
#pragma once

#include "core/cabinets/cabinets.h"
#include "core/stock/library.h"
#include "joint_work.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cabinet_work {

using joint_work::command;
using joint_work::INCH;

inline json::Value text(const std::string &words) { return {words}; }

/** A shipped stock as commands take it, with another real thickness in inches when one is given. */
inline json::Value sheet(const std::string &id, double thickness = 0) {
    const auto *found = stock::find(stock::builtin_library(), id);
    if (!found)
        throw std::runtime_error("no stock " + id);
    auto all = *stock::source_json(*found).as<json::Object>();
    if (thickness > 0) {
        auto values = *all.at("values").as<json::Object>();
        values.insert_or_assign("thickness", json::Value{thickness * INCH});
        all.insert_or_assign("values", json::Value{std::move(values)});
    }
    return {std::move(all)};
}

struct Workshop : joint_work::Shop {
    /** The panels are cut from birch plywood that is 0.71 in thick. */
    explicit Workshop(const std::string &stock = "plywood-birch-3-4", double thickness = 0) {
        params_fixtures::run(*this, command("use_stock", {{"stock", sheet(stock, thickness)}, {"project", {true}}}));
    }

    static std::string cabinet(const std::string &width, const std::string &depth, const std::string &height, json::Object more = {}) {
        more.insert_or_assign("width", text(width));
        more.insert_or_assign("depth", text(depth));
        more.insert_or_assign("height", text(height));
        if (!more.contains("back"))
            more.insert_or_assign("back", sheet("plywood-1-4", 0.25));
        return command("add_cabinet", std::move(more));
    }

    static std::string drawers(int count, const std::string &heights = "graduated", const std::string &fronts = "overlay", json::Object more = {}) {
        more.insert_or_assign("cabinet", text("cabinet-1"));
        more.insert_or_assign("count", json::Value{static_cast<double>(count)});
        more.insert_or_assign("heights", text(heights));
        more.insert_or_assign("fronts", text(fronts));
        return command("add_drawers", std::move(more));
    }

    /** A view of the module cabinets, checked against its schema. */
    json::Value read(const std::string &name, const json::Value &args = {json::Object{}}) const {
        for (const auto &one : cabinets::views())
            if (one.name == name) {
                const auto result = one.read(*this, args);
                EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "");
                EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result);
                return result;
            }
        throw std::runtime_error("no view " + name);
    }

    json::Value first() const {
        const auto all = read("cabinets");
        const auto &list = *all.member("cabinets")->as<json::Array>();
        if (list.empty())
            throw std::runtime_error("no cabinet");
        return list.front();
    }

    /** A part of the first cabinet or of its drawers by its role. */
    json::Value part(const std::string &role) const {
        const auto one = first();
        std::vector<const json::Value *> lists{one.member("panels")};
        if (const auto *drawers = one.member("drawers"))
            lists.push_back(drawers->member("parts"));
        for (const auto *list : lists)
            for (const auto &found : *list->as<json::Array>())
                if (*found.member("role")->as<std::string>() == role)
                    return found;
        throw std::runtime_error("no part " + role);
    }

    std::string body(const std::string &role) const { return *part(role).member("body")->as<std::string>(); }
    std::string feature(const std::string &role) const { return *part(role).member("feature")->as<std::string>(); }

    /** The finished length, width and thickness in inches. */
    std::array<double, 3> finished(const std::string &role) const {
        const auto one = part(role);
        const auto *size = one.member("finished");
        if (!size)
            throw std::runtime_error(role + " has no size: " + json::write(one));
        return {*size->member("length")->as<double>() / INCH, *size->member("width")->as<double>() / INCH,
                *size->member("thickness")->as<double>() / INCH};
    }

    /** The low and the high corner in inches of the box around some bodies. */
    std::array<double, 6> around(const std::vector<std::string> &bodies) const {
        std::array<double, 6> all{1e9, 1e9, 1e9, -1e9, -1e9, -1e9};
        for (const auto &id : bodies) {
            const auto box = kernel::bounding_box(shape(id));
            const std::array<double, 6> one{box->low.x, box->low.y, box->low.z, box->high.x, box->high.y, box->high.z};
            for (std::size_t i = 0; i < 3; ++i) {
                all[i] = std::min(all[i], one[i] / INCH);
                all[i + 3] = std::max(all[i + 3], one[i + 3] / INCH);
            }
        }
        return all;
    }

    /** Every body that is there. */
    std::vector<std::string> bodies() const {
        std::vector<std::string> all;
        for (const auto &body : eval::plan_of(*document().snapshot()).bodies)
            if (body.merged_into.empty())
                all.push_back(body.id);
        return all;
    }

    /** What the parts share, in cubic inches; none may lie in another. */
    double overlaps() const {
        double sum = 0;
        const auto all = bodies();
        for (std::size_t i = 0; i < all.size(); ++i)
            for (std::size_t j = i + 1; j < all.size(); ++j)
                sum += overlap(all[i], all[j]);
        return sum;
    }
};

inline void expect_size(const std::array<double, 3> &size, double length, double width, double thickness, double within = 0.0005) {
    EXPECT_NEAR(size[0], length, within);
    EXPECT_NEAR(size[1], width, within);
    EXPECT_NEAR(size[2], thickness, within);
}

} // namespace cabinet_work
