#include "core/assembly/belt_views.h"

#include "core/assembly/belt_commands.h"
#include "core/assembly/belt_drive.h"
#include "core/assembly/instances.h"
#include "core/assembly/link_views.h"
#include "core/assembly/lists.h"
#include "core/assembly/motion_links.h"
#include "core/assembly/shelf_parts.h"
#include "core/library/parts_list.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Model;

/** What holds the belt may be this far beside its run, in mm, before a member is told. */
constexpr double BESIDE = 0.5;

/** The way of the belt as points in the sub-assembly, from the first pulley round to it. */
json::Array outline(const BeltPath &path) {
    json::Array points;
    const auto put = [&](double x, double y) {
        const auto at = kernel::applied(path.frame, {x, y, 0});
        points.push_back({json::Array{{at.x}, {at.y}, {at.z}}});
    };
    for (const auto &arc : path.loop.arcs) {
        const auto &wheel = path.flat[arc.wheel];
        const int pieces = std::max(2, static_cast<int>(std::ceil(arc.wrap * 12 / std::numbers::pi)));
        for (int i = 0; i <= pieces; ++i) {
            const double angle = arc.from + arc.wrap * i / pieces;
            put(wheel.at.x + wheel.radius * std::cos(angle), wheel.at.y + wheel.radius * std::sin(angle));
        }
    }
    return points;
}

/** What is not right with the belt, in plain words. */
std::vector<std::string> remarks_of(const Model &model, const MotionLink &link, const BeltPath &path) {
    std::vector<std::string> all;
    // An idler only leads the belt round, so it may hold on to fewer teeth.
    const std::size_t toothed = link.belt->clamp.empty() ? 2 : 1;
    std::vector<double> wraps(path.wheels.size());
    for (const auto &arc : path.loop.arcs)
        wraps[arc.wheel] += arc.wrap;
    for (std::size_t i = 0; i < std::min(toothed, path.wheels.size()); ++i)
        if (const double teeth = features::belt::teeth_in_contact({.wheel = i, .from = 0, .wrap = wraps[i]}, path.wheels[i].teeth); teeth < LEAST_CONTACT)
            all.push_back("Only " + stock::decimals(std::floor(teeth * 10) / 10) + " teeth of " + path.wheels[i].name +
                          " are in the belt; with fewer than 6 it can jump. Move the pulleys further apart, or take one with more teeth.");
    for (const auto &wheel : path.wheels)
        if (std::abs(wheel.pitch - path.wheels[0].pitch) > 1e-9)
            all.push_back(wheel.name + " has another distance between its teeth than " + path.wheels[0].name + ", so no belt fits both.");
    if (const auto held = at_clamp(model, link, path); held && held->off > BESIDE)
        all.push_back("The belt passes " + stock::length_text(std::round(held->off * 100) / 100, model.units) + " beside where " +
                      name_at(model, way_to(model, path.parent, link.belt->clamp)) + " holds it. Move the clamp or the pulleys.");
    return all;
}

std::vector<Met> blocked(const Model &model, const MotionLink &link, const BeltPath &path, const std::function<bool()> &stop) {
    std::vector<Met> met;
    const auto all = placed_parts(model, stop);
    if (!all)
        return met;
    const auto skip = [&](const PlacedBody &one) {
        const auto last = one.path.substr(one.path.rfind('/') + 1);
        return last == link.belt->clamp || std::ranges::find(link.belt->wheels, last) != link.belt->wheels.end();
    };
    for (const auto &piece : belt_shapes(model, path)) {
        if (stop())
            return {};
        for (auto &one : met_by(*all, piece, skip))
            if (std::ranges::find(met, one.path, &Met::path) == met.end())
                met.push_back(std::move(one));
    }
    return met;
}

json::Value belt_plan(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto tried = plan_belt(model, *args.member("type")->as<std::string>(), *args.member("args"));
    if (const auto *clash = std::get_if<Clash>(&tried))
        return {json::Object{{"fits", {false}}, {"reason", {clash->reason}}, {"remarks", {json::Array{}}}, {"blocked", {json::Array{}}}}};
    const auto &plan = std::get<BeltPlan>(tried);
    const auto &after = plan.made.model;
    const auto link = find_link(after, plan.link);
    const auto path = belt_path(after, *link);
    json::Object all{{"fits", {true}}, {"link", {link_shown(after, *link)}}, {"remarks", texts(plan.made.notices)}};
    json::Array met;
    if (path) {
        all.emplace("path", json::Value{outline(*path)});
        for (const auto &one : blocked(after, *link, *path, stop))
            met.push_back({json::Object{{"path", {one.path}}, {"name", {one.name}}}});
    }
    all.emplace("blocked", json::Value{std::move(met)});
    return {std::move(all)};
}

} // namespace

std::optional<json::Value> belt_shown(const Model &model, const MotionLink &link) {
    if (!link.belt)
        return std::nullopt;
    const auto &belt = *link.belt;
    json::Object its{{"closed", {belt.closed}}, {"wheels", texts(belt.wheels)}};
    if (!belt.clamp.empty())
        its.emplace("clamp", json::Value{belt.clamp});
    if (belt.slot)
        its.emplace("slot", json::Value{*belt.slot});
    const auto path = belt_path(model, link);
    if (!path) {
        its.emplace("remarks", texts({"No belt goes round these pulleys as they stand now. Move them apart."}));
        return json::Value{std::move(its)};
    }
    const auto length = [&](const char *name, double value) {
        its.emplace(name, json::Value{value});
        its.emplace(std::string(name) + "Text", json::Value{stock::length_text(std::round(value * 10) / 10, model.units)});
    };
    length("loop", path->loop.length);
    if (!belt.closed)
        length("buy", core::library_commands::length_to_buy(path->loop.length));
    auto remarks = remarks_of(model, link, *path);
    if (belt.closed && belt.loop) {
        length("stock", *belt.loop);
        if (const auto move = idler_move(model, link)) {
            its.emplace("move", json::Value{*move});
            if (std::abs(*move) >= 0.05)
                its.emplace("moveText", json::Value{"Move the idler " + move_words(*move)});
            if (belt.slot && std::abs(*move) > *belt.slot + 0.01)
                remarks.push_back("The slot of the idler allows only " + mm(*belt.slot) + ", which is too little for this loop.");
        } else {
            remarks.push_back("A loop of this length does not go round these pulleys, wherever the idler stands.");
        }
    }
    its.emplace("off", json::Value{std::abs(path->off)});
    its.emplace("lean", json::Value{path->lean});
    if (std::abs(path->off) > IN_LINE)
        its.emplace("lineText", json::Value{"The pulleys are " + stock::length_text(std::round(std::abs(path->off) * 100) / 100, model.units) + " out of line"});
    else if (path->lean > PARALLEL)
        its.emplace("lineText", json::Value{path->wheels[path->lean_wheel].name + " leans by " + stock::decimals(std::round(path->lean * 10) / 10) + "°"});
    its.emplace("remarks", texts(remarks));
    return json::Value{std::move(its)};
}

std::vector<core::NamedView> belt_views() {
    return {{"belt_plan", [](const core::Session &session, const json::Value &args) { return belt_plan(*session.document().snapshot(), args, [] { return false; }); }, true}};
}

std::vector<core::ApartView> belt_apart_views() { return {{"belt_plan", &belt_plan}}; }

} // namespace assembly
