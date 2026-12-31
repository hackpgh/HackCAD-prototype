#include "core/assembly/link_views.h"

#include "core/assembly/belt_views.h"
#include "core/assembly/gear_views.h"
#include "core/assembly/link_commands.h"
#include "core/assembly/lists.h"
#include "core/assembly/mates.h"
#include "core/assembly/motion_link.h"
#include "core/assembly/motion_links.h"
#include "core/assembly/solver.h"
#include "core/session.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Model;

/** `3 : 1`, how often the driver turns for one turn, or `40 mm`, how far the driven joint goes for one. */
std::string amount_words(const Model &model, const MotionLink &link, bool turns) {
    const double per = per_degree(link, turns);
    return turns ? stock::decimals(1 / per) + " : 1" : stock::length_text(per * 360, model.units);
}

/** What the firmware of a machine is told (C8), with two decimals. */
std::string steps_words(double steps) {
    char text[64];
    std::snprintf(text, sizeof text, "%.2f", steps);
    return text;
}

json::Value joint(const Model &model, const std::string &id) {
    const auto mate = find_mate(model, id);
    json::Object its{{"mate", {id}}};
    if (mate)
        its.emplace("name", json::Value{pair_words(model, *mate)});
    return {std::move(its)};
}

/** The joints of a sub-assembly that cannot move because of what holds them: neither of their parts has a movement left. */
std::vector<std::string> stuck(const Model &model, const std::string &parent) {
    const auto there = held(model, parent);
    std::vector<std::string> all;
    if (there.mates.empty() || !solver::settle(there.assembly).holds)
        return all;
    const auto ways = solver::free_movements(there.assembly);
    for (std::size_t i = 0; i < there.mates.size(); ++i)
        if (const auto &link = there.assembly.links[i]; ways[link.still] == 0 && ways[link.moving] == 0)
            all.push_back(there.mates[i]);
    return all;
}

json::Value links_view(const core::Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    std::map<std::string, std::vector<std::string>> still; // by sub-assembly
    json::Array links, drives;
    for (const auto &link : model->links) {
        auto its = link_shown(*model, *link);
        if (const auto where = joined(*model, *link)) {
            const auto found = still.contains(where->parent) ? still.find(where->parent) : still.emplace(where->parent, stuck(*model, where->parent)).first;
            if (std::ranges::find(found->second, link->driven) != found->second.end())
                its.emplace("problem", json::Value{std::string("The other joints and links let these parts move no way, so this link moves nothing.")});
        }
        links.push_back({std::move(its)});
    }
    for (const auto &drive : model->drives) {
        const auto mate = find_mate(*model, drive->mate);
        const bool turns = mate->type != solver::Type::slider;
        json::Object its{{"id", {drive->id}},
                         {"mate", {drive->mate}},
                         {"name", {pair_words(*model, *mate)}},
                         {"speed", {drive->speed}},
                         {"turns", {turns}},
                         {"words", {turns ? stock::decimals(drive->speed) + " rpm" : stock::length_text(drive->speed, model->units) + " per second"}},
                         {"stated", {stated_speed(*model, drive->mate).has_value()}},
                         {"typed", {drive->typed}}};
        if (!mate->parent.empty())
            its.emplace("parent", json::Value{mate->parent});
        drives.push_back({std::move(its)});
    }
    return {json::Object{{"links", {std::move(links)}}, {"drives", {std::move(drives)}}}};
}

json::Value link_preview(const core::Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &its = *args.member("args");
    const auto tried = try_link(*model, *args.member("type")->as<std::string>(), its);
    if (const auto *clash = std::get_if<Clash>(&tried)) {
        json::Object no{{"holds", {false}}, {"reason", {clash->reason}}};
        if (!clash->mates.empty())
            no.emplace("conflicts", texts(clash->mates));
        return {std::move(no)};
    }
    const auto &after = std::get<core::Applied>(tried).model;
    const auto *id = its.member("link");
    return {json::Object{{"holds", {true}}, {"link", {link_shown(after, id ? *find_link(after, *id->as<std::string>()) : *after.links.back())}}}};
}

json::Value drive_preview(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    auto start = model;
    if (const auto *from = args.member("from"))
        for (auto &mate : start.mates)
            if (const auto *values = from->member(mate->id)) {
                auto moved = *mate;
                const auto &given = *values->as<json::Array>();
                for (std::size_t i = 0; i < std::min(given.size(), moved.values.size()); ++i)
                    moved.values[i] = *given[i].as<double>();
                mate = std::make_shared<const Mate>(std::move(moved));
            }
    const auto tried = drive_joint(start, args);
    if (const auto *clash = std::get_if<Clash>(&tried))
        return {json::Object{{"holds", {false}}, {"reason", {clash->reason}}, {"placed", {json::Array{}}}, {"values", {json::Object{}}}}};
    const auto &driven = std::get<Driven>(tried);
    json::Array placed;
    json::Object values;
    for (std::size_t i = 0; i < model.instances.size(); ++i)
        if (const auto &now = driven.model.instances[i]; now->at != model.instances[i]->at)
            placed.push_back({json::Object{{"instance", {now->id}}, {"at", numbers(now->at)}}});
    for (std::size_t i = 0; i < model.mates.size(); ++i)
        if (const auto &now = driven.model.mates[i]; now->values != model.mates[i]->values) {
            json::Array list;
            for (const double value : now->values)
                list.push_back({value});
            values.emplace(now->id, json::Value{std::move(list)});
        }
    json::Object its{{"holds", {true}}, {"value", {driven.value}}, {"placed", {std::move(placed)}}, {"values", {std::move(values)}}};
    if (!driven.stopped.empty())
        its.emplace("stopped", json::Value{driven.stopped});
    return {std::move(its)};
}

} // namespace

json::Object link_shown(const Model &model, const MotionLink &link) {
    const auto its = joined(model, link);
    const auto driven = find_mate(model, link.driven);
    const bool turns = its ? its->turns : link.kind == LinkKind::gears || (link.kind == LinkKind::belt && driven && driven->type == solver::Type::revolute);
    json::Array drivers, sizes;
    for (const auto &id : link.drivers)
        drivers.push_back(joint(model, id));
    const auto from_parts = stated(model, link);
    for (const auto size : sizes_of(link.kind, turns)) {
        json::Object one{{"name", {std::string(name_of(size))}}, {"value", {link.size(size)}}};
        const bool states = std::ranges::find(from_parts, size) != from_parts.end();
        one.emplace("stated", json::Value{states});
        one.emplace("typed", json::Value{link.typed[static_cast<std::size_t>(size)]});
        sizes.push_back({std::move(one)});
    }
    const double steps = link.steps * link.microsteps / (360 * per_degree(link, turns));
    const auto amount = amount_words(model, link, turns), each = steps_words(steps);
    json::Object all{{"id", {link.id}},
                     {"name", {link.name}},
                     {"kind", {std::string(name_of(link.kind))}},
                     {"drivers", {std::move(drivers)}},
                     {"driven", joint(model, link.driven)},
                     {"turns", {turns}},
                     {"sizes", {std::move(sizes)}},
                     {"amount", {amount}},
                     {"ratio", {turns ? amount : amount + " per turn"}},
                     {"reverse", {link.reverse}},
                     {"steps", {static_cast<double>(link.steps)}},
                     {"microsteps", {static_cast<double>(link.microsteps)}},
                     {"steps_each", {each}},
                     {"firmware", {each + (turns ? " steps per degree" : " steps per mm")}},
                     {"complete", {its.has_value()}}};
    if (its && !its->parent.empty())
        all.emplace("parent", json::Value{its->parent});
    if (auto gears = gears_shown(model, link))
        all.emplace("gears", std::move(*gears));
    if (auto belt = belt_shown(model, link))
        all.emplace("belt", std::move(*belt));
    if (!its) {
        all.emplace("problem", json::Value{incomplete(model, link)});
        // It is listed where a joint of it still is.
        auto ids = link.drivers;
        ids.push_back(link.driven);
        for (const auto &id : ids)
            if (const auto mate = find_mate(model, id); mate && !mate->parent.empty())
                all.emplace("parent", json::Value{mate->parent});
    }
    return all;
}

std::vector<core::NamedView> link_views() {
    return {{"links", &links_view},
            {"link_preview", &link_preview},
            {"drive_preview", [](const core::Session &session, const json::Value &args) { return drive_preview(*session.document().snapshot(), args, [] { return false; }); }}};
}

std::vector<core::ApartView> link_apart_views() { return {{"drive_preview", &drive_preview}}; }

} // namespace assembly
