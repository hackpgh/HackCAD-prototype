/**
 * @file
 * The table of the module `assembly`, and its views as JSON.
 */
#include "core/assembly/assembly.h"

#include "core/assembly/belt_commands.h"
#include "core/assembly/belt_views.h"
#include "core/assembly/build_order.h"
#include "core/assembly/gear_commands.h"
#include "core/assembly/gear_views.h"
#include "core/assembly/instance_commands.h"
#include "core/assembly/interface_commands.h"
#include "core/assembly/interface_views.h"
#include "core/assembly/interference.h"
#include "core/assembly/interference_json.h"
#include "core/assembly/lift_commands.h"
#include "core/assembly/lift_views.h"
#include "core/assembly/link_commands.h"
#include "core/assembly/link_views.h"
#include "core/assembly/lists.h"
#include "core/assembly/mate_commands.h"
#include "core/assembly/mate_views.h"
#include "core/assembly/part_weight.h"
#include "core/assembly/placing_commands.h"
#include "core/assembly/placing_views.h"
#include "core/assembly/offers.h"
#include "core/assembly/placed_parts.h"
#include "core/assembly/rail_end.h"
#include "core/assembly/scene.h"
#include "core/assembly/study_commands.h"
#include "core/assembly/study_views.h"
#include "core/assembly/test_fit.h"
#include "core/session.h"
#include "core/stock/library.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using core::Model;

std::string name_in(const Scene &scene, const std::string &id) {
    const auto *item = scene.item(id);
    return item ? item->name : id;
}

/** An apart view that was stopped gives null, which nobody reads. */
json::Value test_fit(const Model &model, const json::Value & /*args*/, const std::function<bool()> &stop) {
    const auto scene = scene_of(model, stop);
    const auto places = scene ? places_of(*scene, model.units, stop) : std::nullopt;
    if (!places)
        return {};
    json::Array list;
    for (const auto &one : *places) {
        json::Object its{{"kind", {std::string(one.overlap ? "overlap" : "gap")}},
                         {"first", {one.first}},
                         {"second", {one.second}},
                         {"firstName", {name_in(*scene, one.first)}},
                         {"secondName", {name_in(*scene, one.second)}},
                         {"mm", {one.size}},
                         {"size", stock::shown_length(one.size, model.units)},
                         {"at", point_json(add({}, add(one.block.from, one.block.to), 0.5))},
                         {"block", {json::Object{{"from", point_json(one.block.from)},
                                                 {"to", point_json(one.block.to)},
                                                 {"u", point_json(one.block.u)},
                                                 {"v", point_json(one.block.v)},
                                                 {"wide", {one.block.wide}},
                                                 {"high", {one.block.high}}}}},
                         {"fix", {!one.joint.empty() && one.reason.empty()}}};
        if (!one.joint.empty()) {
            its.emplace("joint", json::Value{one.joint});
            its.emplace("jointName", json::Value{one.joint_name});
        }
        if (!one.reason.empty())
            its.emplace("reason", json::Value{one.reason});
        list.push_back({std::move(its)});
    }
    return {json::Object{{"joints", {static_cast<double>(scene->joints.size())}}, {"places", {std::move(list)}}}};
}

/** Such as `Left side, Front and Back`. */
std::string listed(const Scene &scene, const std::vector<std::string> &bodies) {
    std::string all;
    for (std::size_t i = 0; i < bodies.size(); ++i)
        all += (i == 0 ? "" : i + 1 == bodies.size() ? " and " : ", ") + name_in(scene, bodies[i]);
    return all;
}

json::Value build_order(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const bool of_assembly = args.member("of") && *args.member("of")->as<std::string>() == "assembly" && !model.instances.empty();
    std::optional<PlacedOrder> found;
    if (of_assembly) {
        std::vector<std::string> open;
        if (const auto *given = args.member("open"))
            for (const auto &one : *given->as<json::Array>())
                open.push_back(*one.as<std::string>());
        found = placed_order(model, open, stop);
    } else if (auto scene = scene_of(model, stop)) {
        if (auto steps = order_of(*scene, model, stop))
            found = {std::move(*scene), std::move(*steps)};
    }
    if (!found)
        return {};
    const auto *scene = &found->scene;
    const auto *steps = &found->steps;
    json::Array list;
    for (const auto &one : *steps) {
        json::Object its{{"body", {one.body}},
                         {"name", {name_in(*scene, one.body)}},
                         {"way", point_json(one.way)},
                         {"own", point_json(one.own)},
                         {"offset", point_json(one.offset)}};
        if (!one.onto.empty()) {
            its.emplace("onto", json::Value{name_in(*scene, one.onto)});
            its.emplace("joint", json::Value{one.joint});
        }
        json::Array with;
        for (const auto &item : scene->items) // the screws of its joints, which come with the part that they go through
            for (const auto &joint : scene->joints)
                if (item.owner == joint.id && joint.second == one.body)
                    with.push_back({item.id});
        if (!with.empty())
            its.emplace("with", json::Value{std::move(with)});
        if (!one.blocked.empty())
            its.emplace("warning", json::Value{name_in(*scene, one.body) + " does not go in: " + listed(*scene, one.blocked) +
                                               (one.blocked.size() == 1 ? " is" : " are") + " in the way."});
        list.push_back({std::move(its)});
    }
    return {json::Object{{"changed", {has_order(model, scene->plan, of_assembly)}}, {"steps", {std::move(list)}}}};
}

json::Value interference_view(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    Checking what;
    if (const auto *positions = args.member("positions"))
        what.positions = *positions->as<std::string>() == "open" ? Positions::open : *positions->as<std::string>() == "closed" ? Positions::closed : Positions::shown;
    if (const auto *references = args.member("references"))
        what.references = *references->as<bool>();
    const auto found = interference(model, what, stop);
    if (!found)
        return {};
    json::Object all{{"placed", {found->placed}},
                     {"checked", {static_cast<double>(found->checked)}},
                     {"overlaps", overlaps_json(found->overlaps)},
                     {"meant", overlaps_json(found->meant)},
                     {"unchecked", unchecked_json(found->unchecked)},
                     {"notReached", texts(found->not_reached)},
                     {"stand", stand_json(found->stand)},
                     {"key", {found->key}}};
    if (found->nearest) {
        auto its = pair_json(*found->nearest);
        its.emplace("mm", json::Value{found->nearest->distance});
        its.emplace("size", stock::shown_length(found->nearest->distance, model.units));
        its.emplace("at", point_json(found->nearest->at));
        all.emplace("nearest", json::Value{std::move(its)});
    }
    return {std::move(all)};
}

bool never() { return false; }

} // namespace

std::vector<core::Command> commands() {
    auto all = instance_commands();
    const auto of_joints = mate_commands();
    all.insert(all.end(), of_joints.begin(), of_joints.end());
    const auto of_interfaces = interface_commands();
    all.insert(all.end(), of_interfaces.begin(), of_interfaces.end());
    const auto of_placings = placing_commands();
    all.insert(all.end(), of_placings.begin(), of_placings.end());
    const auto of_links = link_commands();
    all.insert(all.end(), of_links.begin(), of_links.end());
    const auto of_gears = gear_commands();
    all.insert(all.end(), of_gears.begin(), of_gears.end());
    const auto of_belts = belt_commands();
    all.insert(all.end(), of_belts.begin(), of_belts.end());
    const auto of_weights = weight_commands();
    all.insert(all.end(), of_weights.begin(), of_weights.end());
    const auto of_lifts = lift_commands();
    all.insert(all.end(), of_lifts.begin(), of_lifts.end());
    const auto of_studies = study_commands();
    all.insert(all.end(), of_studies.begin(), of_studies.end());
    all.push_back({"snap_motor", &snap_motor, &core::always_needs_bodies});
    const auto of_offers = offer_commands();
    all.insert(all.end(), of_offers.begin(), of_offers.end());
    all.insert(all.end(), {{"fix_fit", &fix_fit, &core::always_needs_bodies}, {"set_build_order", &set_order}});
    return all;
}

std::vector<core::NamedView> views() {
    auto all = mate_views();
    const auto of_interfaces = interface_views();
    all.insert(all.end(), of_interfaces.begin(), of_interfaces.end());
    const auto of_placings = placing_views();
    all.insert(all.end(), of_placings.begin(), of_placings.end());
    const auto of_links = link_views();
    all.insert(all.end(), of_links.begin(), of_links.end());
    const auto of_gears = gear_views();
    all.insert(all.end(), of_gears.begin(), of_gears.end());
    const auto of_belts = belt_views();
    all.insert(all.end(), of_belts.begin(), of_belts.end());
    const auto of_lifts = lift_views();
    all.insert(all.end(), of_lifts.begin(), of_lifts.end());
    const auto of_studies = study_views();
    all.insert(all.end(), of_studies.begin(), of_studies.end());
    all.push_back({"snap_plan", [](const core::Session &session, const json::Value &args) { return snap_plan(*session.document().snapshot(), args, [] { return false; }); }, true});
    all.push_back({"snap_ends", [](const core::Session &session, const json::Value &args) { return snap_ends(*session.document().snapshot(), args); }, true});
    const auto of_offers = offer_views();
    all.insert(all.end(), of_offers.begin(), of_offers.end());
    all.insert(all.end(),
               {{"test_fit", [](const core::Session &session, const json::Value &args) { return test_fit(*session.document().snapshot(), args, &never); }, true},
                {"build_order", [](const core::Session &session, const json::Value &args) { return build_order(*session.document().snapshot(), args, &never); }, true},
                {"interference", [](const core::Session &session, const json::Value &args) { return interference_view(*session.document().snapshot(), args, &never); }, true},
                {"interference_key", [](const core::Session &session, const json::Value & /*args*/) { return json::Value{json::Object{{"key", {interference_key(*session.document().snapshot())}}}}; }},
                {"assembly", &instances_view}});
    return all;
}

std::vector<core::ApartView> apart_views() {
    auto all = mate_apart_views();
    const auto of_links = link_apart_views();
    all.insert(all.end(), of_links.begin(), of_links.end());
    const auto of_gears = gear_apart_views();
    all.insert(all.end(), of_gears.begin(), of_gears.end());
    const auto of_belts = belt_apart_views();
    all.insert(all.end(), of_belts.begin(), of_belts.end());
    const auto of_lifts = lift_apart_views();
    all.insert(all.end(), of_lifts.begin(), of_lifts.end());
    const auto of_studies = study_apart_views();
    all.insert(all.end(), of_studies.begin(), of_studies.end());
    all.push_back({"snap_plan", &snap_plan});
    const auto of_offers = offer_apart_views();
    all.insert(all.end(), of_offers.begin(), of_offers.end());
    all.insert(all.end(), {{"test_fit", &test_fit}, {"build_order", &build_order}, {"interference", &interference_view}});
    return all;
}

} // namespace assembly
