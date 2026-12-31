#include "core/electronics/cables.h"

#include "core/electronics/boards.h"
#include "core/electronics/cable_curve.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/model_parts.h"
#include "core/electronics/pins.h"
#include "core/eval/model_steps.h"
#include "core/json_fields.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::number_of;
using json_fields::text_of;
using Outcome = std::variant<Applied, Refusal>;

/** The thickest cable, the widest bend and the furthest point, in mm, and the most points of one. */
constexpr double THICKEST = 100, WIDEST = 1000, FURTHEST = 100000;
constexpr std::size_t MOST_POINTS = 50;

bool within(double value, double most) { return std::isfinite(value) && value > 0 && value <= most; }

std::vector<kernel::Vec3> points_of(const json::Value *list) {
    std::vector<kernel::Vec3> points;
    if (const auto *all = list ? list->as<json::Array>() : nullptr)
        for (const auto &one : *all) {
            const auto *three = one.as<json::Array>();
            const auto at = [&](std::size_t i) {
                const auto *number = three && i < three->size() ? (*three)[i].as<double>() : nullptr;
                return number ? *number : NAN;
            };
            points.push_back({at(0), at(1), at(2)});
        }
    return points;
}

/** Takes over what `args` says of a cable; what it does not name stays. */
void change(Cable &cable, const json::Value &args) {
    if (args.member("name"))
        cable.name = text_of(args, "name");
    if (args.member("thickness"))
        cable.thickness = number_of(args, "thickness", 0);
    if (const auto *bend = args.member("bend")) {
        const auto *radius = bend->as<double>();
        cable.bend = radius ? std::optional(*radius) : std::nullopt;
    }
    if (args.member("way"))
        cable.way = text_of(args, "way");
    if (const auto *points = args.member("points"))
        cable.points = points_of(points);
}

/** Why a cable cannot go through a chain (C6); nothing when it can, or does not. */
std::optional<Refusal> chain_refused(const Cable &cable) {
    if (cable.way != "chain")
        return std::nullopt;
    if (!cable.bend)
        return Refusal{"A cable chain is chosen by how far a cable may be bent. Enter the smallest bend radius of " + cable.name + " from its data sheet first."};
    if (!chain_radius(*cable.bend))
        return Refusal{cable.name + " must not be bent below " + shown(*cable.bend) + " mm, and the widest cable chain here bends to " + shown(CHAIN_RADII.back()) + " mm. No chain fits it."};
    return std::nullopt;
}

Outcome keep(Applied result, Netlist netlist, const Cable &cable) {
    if (auto refused = chain_refused(cable))
        return *refused;
    if (auto problem = cables_problem(netlist.cables))
        return Refusal{*problem};
    return keep_netlist(std::move(result), std::move(netlist));
}

std::string free_id(const std::vector<Cable> &cables) {
    std::size_t number = 1;
    while (std::ranges::find(cables, "cable-" + std::to_string(number), &Cable::id) != cables.end())
        ++number;
    return "cable-" + std::to_string(number);
}

Outcome add_cable(const Model &before, const json::Value &args) {
    Applied result{before, ""};
    adopt_parts(result.model);
    if (!result.model.netlist)
        return Refusal{"There are no electronic parts to join with a cable yet."};
    auto netlist = *result.model.netlist;
    Cable cable{.id = free_id(netlist.cables), .name = {}, .from = text_of(args, "from"), .to = text_of(args, "to")};
    for (const auto &pin : {cable.from, cable.to})
        if (!has_pin(netlist, pin))
            return Refusal{"There is no pin " + pin + "."};
    change(cable, args);
    if (cable.name.empty()) {
        const PinBook book(result.model);
        const auto *part = part_named(netlist, designator_of(cable.to));
        const auto known = book.library(*part);
        cable.name = "Cable to " + (known ? known->name : part->designator);
    }
    result.name = cable.name;
    netlist.cables.push_back(cable);
    return keep(std::move(result), std::move(netlist), cable);
}

/** Changes the list of cables at the one that `args` names. */
template <typename Change> Outcome with_cable(const Model &before, const json::Value &args, const Change &change_it) {
    Applied result{before, ""};
    adopt_parts(result.model);
    auto netlist = result.model.netlist ? *result.model.netlist : Netlist{};
    const auto id = text_of(args, "cable");
    const auto found = std::ranges::find(netlist.cables, id, &Cable::id);
    if (found == netlist.cables.end())
        return Refusal{"There is no cable " + id + "."};
    result.name = found->name;
    const auto after = change_it(netlist, found);
    return keep(std::move(result), std::move(netlist), after);
}

Outcome edit_cable(const Model &before, const json::Value &args) {
    return with_cable(before, args, [&](Netlist &, auto cable) {
        change(*cable, args);
        return *cable;
    });
}

Outcome delete_cable(const Model &before, const json::Value &args) {
    return with_cable(before, args, [](Netlist &netlist, auto cable) {
        netlist.cables.erase(cable);
        return Cable{};
    });
}

} // namespace

json::Value cables_json(const std::vector<Cable> &cables) {
    json::Array all;
    for (const auto &cable : cables) {
        json::Object fields{{"id", {cable.id}}, {"name", {cable.name}}, {"from", {cable.from}}, {"to", {cable.to}}, {"thickness", {cable.thickness}}};
        if (cable.bend)
            fields.emplace("bend", json::Value{*cable.bend});
        if (!cable.way.empty())
            fields.emplace("way", json::Value{cable.way});
        if (!cable.points.empty()) {
            json::Array points;
            for (const auto &at : cable.points)
                points.push_back(eval::model_steps::numbers({at.x, at.y, at.z}));
            fields.emplace("points", json::Value{std::move(points)});
        }
        all.push_back({std::move(fields)});
    }
    return {std::move(all)};
}

std::vector<Cable> cables_of(const json::Value *list) {
    std::vector<Cable> cables;
    if (const auto *all = list ? list->as<json::Array>() : nullptr)
        for (const auto &one : *all) {
            Cable cable{.id = text_of(one, "id"), .name = {}, .from = text_of(one, "from"), .to = text_of(one, "to")};
            change(cable, one);
            cables.push_back(std::move(cable));
        }
    return cables;
}

std::optional<std::string> cables_problem(const std::vector<Cable> &cables) {
    std::set<std::string_view> ids;
    for (const auto &cable : cables) {
        if (cable.id.empty() || !ids.insert(cable.id).second)
            return "Each cable needs an ID of its own.";
        if (cable.name.empty())
            return "A cable needs a name.";
        if (designator_of(cable.from) == designator_of(cable.to))
            return cable.name + " begins and ends at the same part. A cable joins two parts.";
        if (!within(cable.thickness, THICKEST))
            return "The thickness of " + cable.name + " must be more than 0 and at most " + shown(THICKEST) + " mm.";
        if (cable.bend && !within(*cable.bend, WIDEST))
            return "The smallest bend radius of " + cable.name + " must be more than 0 and at most " + shown(WIDEST) + " mm.";
        if (cable.way != "" && cable.way != "free" && cable.way != "chain")
            return cable.name + " travels in a way that is not known: " + cable.way + ".";
        const auto far_off = [](const kernel::Vec3 &at) { return !(std::max({std::abs(at.x), std::abs(at.y), std::abs(at.z)}) <= FURTHEST) || std::isnan(at.x + at.y + at.z); };
        if (cable.points.size() > MOST_POINTS || std::ranges::any_of(cable.points, far_off))
            return "The points of " + cable.name + " cannot be used: at most " + std::to_string(MOST_POINTS) + ", each with three numbers.";
    }
    return std::nullopt;
}

std::vector<Command> cable_commands() { return {{"add_cable", &add_cable}, {"edit_cable", &edit_cable}, {"delete_cable", &delete_cable}}; }

} // namespace core::electronics
