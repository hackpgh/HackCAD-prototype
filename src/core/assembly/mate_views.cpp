#include "core/assembly/mate_views.h"

#include "core/assembly/instances.h"
#include "core/assembly/lists.h"
#include "core/assembly/mate.h"
#include "core/assembly/mate_commands.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/mates.h"
#include "core/assembly/placing_ends.h"
#include "core/assembly/placing_rules.h"
#include "core/assembly/placing_views.h"
#include "core/assembly/solver.h"
#include "core/assembly/touching.h"
#include "core/attach/body.h"
#include "core/electronics/linked_gone.h"
#include "core/kernel/motion.h"
#include "core/params/names.h"
#include "core/params/parameters.h"
#include "core/session.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Model;
using solver::Type;

/** Why the pick of an end was not found again. */
std::string lost(const Model &model, const End &end) {
    if (const auto gone = core::electronics::GoneItems(model).named_in(end.name.path); !gone.empty())
        return gone + " This joint holds the place where it was. Pick another place.";
    return "What was picked on " + name_at(model, end.place) + " is no longer there, so this joint holds the place where it was. Pick it again.";
}

/** Whether a limit no longer follows its formula, because the lowest would be above the highest or the formula has no value. */
bool stuck(const Model &model, const Mate &mate) {
    const auto &names = solver::freedoms(mate.type);
    for (std::size_t i = 0; i < names.size(); ++i)
        for (const auto *limit : {&mate.limits[i].lowest, &mate.limits[i].highest}) {
            if (!*limit || !(*limit)->formula)
                continue;
            const auto now = core::params::field_value(core::params::Names(model), core::params::PROJECT, *(*limit)->formula,
                                                       solver::is_turn(names[i]) ? core::params::Kind::angle : core::params::Kind::length);
            const auto *size = std::get_if<core::params::Quantity>(&now);
            if (!size || size->value != (*limit)->value)
                return true;
        }
    return false;
}

json::Object shown(const Model &model, const Mate &mate) {
    const auto there = reached(model, mate.parent, mate.still.place);
    const auto body = find(model, mate.still.body());
    const auto on = there && body ? kernel::then(there->in_body, motion_of(body->at)) : kernel::Motion{};
    json::Object its{{"id", {mate.id}},
                     {"type", {std::string(name_of(mate.type))}},
                     {"name", {pair_words(model, mate)}},
                     {"words", {said(mate.type)}},
                     {"still", to_json(mate.still)},
                     {"moving", to_json(mate.moving)},
                     {"axis", numbers(at_of(kernel::then(motion_of(mate.still.frame), on)))}};
    if (!mate.parent.empty())
        its.emplace("parent", json::Value{mate.parent});
    if (mate.automatic)
        its.emplace("automatic", json::Value{true});
    json::Array freedoms;
    const auto kept = to_json(mate); // has the limits as they are kept
    const auto *limits = kept.member("limits");
    const auto &names = solver::freedoms(mate.type);
    for (std::size_t i = 0; i < names.size(); ++i) {
        const std::string name(names[i]);
        json::Object one{{"name", {name}}, {"turn", {solver::is_turn(name)}}, {"value", {mate.values[i]}}};
        if (const auto *ends = limits ? limits->member(name) : nullptr)
            for (const char *end : {"lowest", "highest"})
                if (const auto *limit = ends->member(end)) {
                    json::Object shown{{"value", *limit->member("value")}};
                    if (const auto *formula = limit->member("formula"))
                        shown.emplace("formula", json::Value{core::params::formula_text(*formula)});
                    one.emplace(end, json::Value{std::move(shown)});
                }
        freedoms.push_back({std::move(one)});
    }
    its.emplace("freedoms", json::Value{std::move(freedoms)});
    if (!mate.still.state.empty())
        its.emplace("problem", json::Value{lost(model, mate.still)});
    else if (!mate.moving.state.empty())
        its.emplace("problem", json::Value{lost(model, mate.moving)});
    else if (stuck(model, mate))
        its.emplace("problem", json::Value{std::string("A limit cannot follow its formula, so both stay as they were.")});
    return its;
}

json::Value mates_view(const core::Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    std::set<std::string> needless;
    std::map<std::string, Against> conflicts; // by the ID of the joint: what it contradicts
    json::Array free, list;
    for (const auto &parent : jointed(*model)) {
        const auto there = held(*model, parent);
        if (there.assembly.links.empty())
            continue;
        if (const auto clash = disagreement(*model, parent)) {
            for (const auto &one : clash->mates)
                conflicts.emplace(one, against_one(*model, *clash, one));
            continue;
        }
        for (const auto link : solver::not_needed(there.assembly))
            if (link < there.mates.size())
                needless.insert(there.mates[link]);
        const auto ways = solver::free_movements(there.assembly);
        const auto roots = solver::roots(there.assembly);
        for (std::size_t i = 0; i < ways.size(); ++i)
            if (roots[i] != i)
                free.push_back({json::Object{{"instance", {there.bodies[i]}}, {"ways", {static_cast<double>(ways[i])}}}});
    }
    for (const auto &mate : model->mates) {
        auto its = shown(*model, *mate);
        if (needless.contains(mate->id))
            its.emplace("notNeeded", json::Value{true});
        if (const auto found = conflicts.find(mate->id); found != conflicts.end()) {
            its.insert_or_assign("problem", json::Value{"It contradicts " + found->second.words + ". Change or delete one of them."});
            its.emplace("conflicts", texts(found->second.ids));
        }
        list.push_back({std::move(its)});
    }
    return {json::Object{{"mates", {std::move(list)}}, {"free", {std::move(free)}}}};
}

json::Value pick_view(const core::Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &id = *args.member("body")->as<std::string>();
    const auto kind = *part_named(*args.member("on")->as<std::string>());
    const auto number = static_cast<std::uint32_t>(*args.member("number")->as<double>());
    const auto refused = [](std::string reason) { return json::Value{json::Object{{"suits", {json::Array{}}}, {"reason", {std::move(reason)}}}}; };
    const auto body = core::attach::bodies_of(*model)(id);
    if (!body)
        return refused("This part has no shape to join.");
    const auto name = body->name_of(kind, number, id);
    const auto found = name ? found_on(*body, kind, number) : std::nullopt;
    if (!found)
        return refused("A joint cannot use this. Pick a flat face, a straight edge, a corner or something round.");
    json::Array suits;
    for (const auto type : {Type::fastened, Type::slider, Type::revolute, Type::cylindrical, Type::planar, Type::ball})
        if (suited(type, *found))
            suits.push_back({std::string(name_of(type))});
    return {json::Object{{"name", core::attach::to_json(*name)}, {"sort", {std::string(name_of(found->sort))}}, {"words", {found->words}}, {"suits", {std::move(suits)}}}};
}

json::Value preview(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    const auto &type = *args.member("type")->as<std::string>();
    auto tried = try_command(model, type, *args.member("args"));
    if (const auto *clash = std::get_if<Clash>(&tried)) {
        json::Object its{{"holds", {false}}, {"reason", {clash->reason}}, {"placed", {json::Array{}}}};
        if (!clash->mates.empty())
            its.emplace("conflicts", texts(clash->mates));
        if (!clash->placings.empty())
            its.emplace("placings", texts(clash->placings));
        if (clash->measured)
            its.emplace("measured", json::Value{*clash->measured});
        return {std::move(its)};
    }
    const auto &after = std::get<core::Applied>(tried).model;
    json::Array placed;
    for (std::size_t i = 0; i < after.instances.size(); ++i) // a trial adds and removes none
        if (after.instances[i]->at != model.instances[i]->at)
            placed.push_back({json::Object{{"instance", {after.instances[i]->id}}, {"at", numbers(after.instances[i]->at)}}});
    json::Object its{{"holds", {true}}, {"placed", {std::move(placed)}}};
    if (type == "add_placing" || type == "edit_placing") {
        const auto *id = args.member("args")->member("placing");
        its.emplace("placing", json::Value{shown(after, id ? *find_placing(after, *id->as<std::string>()) : *after.placings.back())});
    } else if (type != "move_instances") {
        const auto *id = args.member("args")->member("mate");
        its.emplace("mate", json::Value{shown(after, id ? *find_mate(after, *id->as<std::string>()) : *after.mates.back())});
    }
    return {std::move(its)};
}

json::Value upkeep(const Model &model, const json::Value & /*args*/, const std::function<bool()> &stop) {
    json::Array pairs;
    for (const auto &pair : loose_pairs(model, stop))
        pairs.push_back({json::Object{{"still", {pair.still}}, {"moving", {pair.moving}}}});
    const auto now = read_all_again(model);
    const bool behind = !std::ranges::equal(now, model.mates) || !std::ranges::equal(placings_read_again(model), model.placings);
    return {json::Object{{"behind", {behind}}, {"pairs", {std::move(pairs)}}}};
}

bool never() { return false; }

} // namespace

std::vector<core::NamedView> mate_views() {
    return {{"mates", &mates_view},
            {"mate_pick", &pick_view, true},
            {"mate_preview", [](const core::Session &session, const json::Value &args) { return preview(*session.document().snapshot(), args, &never); }, true},
            {"mate_upkeep", [](const core::Session &session, const json::Value &args) { return upkeep(*session.document().snapshot(), args, &never); }, true}};
}

std::vector<core::ApartView> mate_apart_views() { return {{"mate_preview", &preview}, {"mate_upkeep", &upkeep}}; }

} // namespace assembly
