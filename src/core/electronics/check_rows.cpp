// The rows of the design check (SCR-ELEC-09): modules, emergency stops (R-ELEC-035), batteries (R-ELEC-036) and cables (R-ELEC-037) in one list.
#include "core/electronics/battery_check.h"
#include "core/electronics/cable_check.h"
#include "core/electronics/design_check.h"
#include "core/electronics/model_parts.h"
#include "core/electronics/spoken.h"
#include "core/electronics/stop_rule.h"
#include "core/eval/model_steps.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using Level = ModuleFinding::Level;

template <std::size_t count, class Word> json::Value word_of(const std::array<const char *, count> &words, Word word) {
    return {std::string(words.at(static_cast<std::size_t>(word)))};
}

json::Object row_of(const char *kind, Level level) {
    constexpr std::array LEVELS{"ok", "warning", "error"};
    return {{"kind", {std::string(kind)}}, {"level", word_of(LEVELS, level)}};
}

json::Value numbers(const kernel::Vec3 &at) { return eval::model_steps::numbers({at.x, at.y, at.z}); }

void add_modules(json::Array &rows, const std::vector<ModuleFinding> &findings) {
    constexpr std::array KINDS{"clearance", "port", "unchecked"};
    constexpr std::array STATES{"aligned", "off", "blocked", "open"};
    for (const auto &one : findings) {
        auto row = row_of(KINDS.at(static_cast<std::size_t>(one.kind)), one.level);
        row.insert({{"feature", {one.feature}}, {"name", {one.name}}, {"at", numbers(one.at)}});
        if (!one.other.empty())
            row.emplace("other", json::Value{one.other});
        if (one.kind == ModuleFinding::Kind::clearance)
            row.emplace("distance", json::Value{one.distance});
        if (one.kind == ModuleFinding::Kind::port) {
            row.emplace("port", json::Value{one.port});
            row.emplace("state", word_of(STATES, one.state));
            row.emplace("offset", json::Value{one.offset});
        }
        rows.push_back({std::move(row)});
    }
}

/** The body of a part, when it has one, and where it stands. */
void place(json::Object &row, const Model &model, const assembly::PlacedParts &parts, const std::string &designator) {
    const auto *part = part_named(*model.netlist, designator);
    if (!part || part->body.empty())
        return;
    row.emplace("feature", json::Value{part->body});
    const auto body = std::ranges::find(parts.bodies, part->body, &assembly::PlacedBody::body);
    if (body != parts.bodies.end() && body->solid)
        row.emplace("at", numbers(assembly::middle(body->box)));
}

void add_stops(json::Array &rows, const Model &model, const assembly::PlacedParts &parts, const Spoken &spoken) {
    using Kind = StopFinding::Kind;
    constexpr std::array STATES{"breaks", "only_tells", "bypassed", "loose", "nothing", "missing", "unsupplied"};
    for (const auto &one : check_stops(model)) {
        const bool wrong = one.kind == Kind::only_tells || one.kind == Kind::bypassed;
        auto row = row_of("stop", wrong ? Level::error : one.kind == Kind::loose ? Level::warning : Level::ok);
        row.emplace("state", word_of(STATES, one.kind));
        json::Array motors;
        for (const auto &motor : one.motors)
            motors.push_back({spoken.name(motor)});
        row.emplace("motors", json::Value{std::move(motors)});
        if (!one.relay.empty())
            row.emplace("relay", json::Value{spoken.relay(one.relay)});
        if (!one.controller.empty())
            row.emplace("controller", json::Value{spoken.name(one.controller)});
        const auto &about = !one.stop.empty() || one.motors.empty() ? one.stop : one.motors.front();
        row.emplace("name", json::Value{spoken.name(about)});
        row.emplace("designator", json::Value{about});
        place(row, model, parts, about);
        rows.push_back({std::move(row)});
    }
}

Level level_of(const BatteryFinding &one) {
    switch (one.kind) {
    case BatteryFinding::Kind::room:
        return one.other.empty() || one.distance >= LEAST_ROOM ? Level::ok : one.distance <= 0 ? Level::error : Level::warning;
    case BatteryFinding::Kind::points:
        return one.confirmed.size() < BATTERY_POINTS.size() ? Level::warning : Level::ok;
    default:
        return Level::warning;
    }
}

/** Another body, and what people read of it. */
void add_other(json::Object &row, const assembly::PlacedParts &parts, const std::string &other) {
    row.emplace("other", json::Value{other});
    const auto body = std::ranges::find_if(parts.bodies, [&](const assembly::PlacedBody &one) { return one.id() == other || one.body == other; });
    if (body != parts.bodies.end())
        row.emplace("other_name", json::Value{body->name});
}

void add_batteries(json::Array &rows, const std::vector<BatteryFinding> &findings, const assembly::PlacedParts &parts) {
    constexpr std::array STATES{"room", "edge", "screw", "points", "unknown"};
    for (const auto &one : findings) {
        auto row = row_of("battery", level_of(one));
        row.insert({{"feature", {one.feature}}, {"name", {one.name}}, {"at", numbers(one.at)}, {"state", word_of(STATES, one.kind)}});
        if (!one.other.empty()) {
            add_other(row, parts, one.other);
            row.emplace("distance", json::Value{one.distance});
        }
        if (one.kind == BatteryFinding::Kind::edge)
            row.emplace("angle", json::Value{one.angle});
        if (one.kind == BatteryFinding::Kind::points) {
            json::Array confirmed;
            for (const auto &point : one.confirmed)
                confirmed.push_back({point});
            row.emplace("confirmed", json::Value{std::move(confirmed)});
        }
        rows.push_back({std::move(row)});
    }
}

Level level_of(const CableFinding &one) {
    using Kind = CableFinding::Kind;
    switch (one.kind) {
    case Kind::tight:
    case Kind::through:
    case Kind::no_chain:
        return Level::error;
    case Kind::ok:
    case Kind::chain:
        return Level::ok;
    default:
        return Level::warning;
    }
}

void add_cables(json::Array &rows, const std::vector<CableFinding> &findings, const Model &model, const assembly::PlacedParts &parts, const Spoken &spoken) {
    using Kind = CableFinding::Kind;
    constexpr std::array STATES{"fine", "tight", "through", "asks", "chain", "no_chain", "no_bend", "unplaced", "open_ended"};
    for (const auto &one : findings) {
        auto row = row_of("cable", level_of(one));
        row.insert({{"state", word_of(STATES, one.kind)}, {"name", {one.kind == Kind::asks ? spoken.name(one.mover) : one.name}}});
        if (!one.cable.empty())
            row.emplace("cable", json::Value{one.cable});
        if (one.kind == Kind::tight) {
            row.emplace("radius", json::Value{one.radius});
            row.emplace("bend", json::Value{one.bend});
        }
        if (one.kind == Kind::through)
            add_other(row, parts, one.other);
        if (one.kind == Kind::chain)
            row.insert({{"travel", {one.travel}}, {"radius", {one.chain.radius}}, {"length", {one.chain.length}}, {"links", {static_cast<double>(one.chain.links)}}});
        if (one.kind == Kind::no_chain)
            row.emplace("reason", json::Value{one.other});
        if (one.kind == Kind::open_ended)
            row.emplace("joint", json::Value{one.other});
        if ((one.kind == Kind::tight || one.kind == Kind::through) && one.pose.movement)
            row.insert({{"joint", {one.pose.joint}}, {"position", {one.pose.position}}, {"turns", {one.pose.turns}}});
        if (one.kind == Kind::asks)
            place(row, model, parts, one.mover);
        else if (one.kind != Kind::unplaced)
            row.emplace("at", numbers(one.at));
        rows.push_back({std::move(row)});
    }
}

} // namespace

json::Value read_design_check(const Model &model, const json::Value & /*args*/, const std::function<bool()> &stop) {
    json::Array rows;
    if (const auto parts = assembly::placed_parts(model, stop)) {
        auto whole = model;
        adopt_parts(whole);
        const Spoken spoken(whole);
        if (whole.netlist)
            add_stops(rows, whole, *parts, spoken);
        add_batteries(rows, check_batteries(model, *parts, stop).value_or(std::vector<BatteryFinding>()), *parts);
        if (whole.netlist)
            add_cables(rows, check_cables(model, *parts, stop).value_or(std::vector<CableFinding>()), whole, *parts, spoken);
        add_modules(rows, design_check(model, *parts, stop).value_or(std::vector<ModuleFinding>()));
    }
    return {json::Object{{"rows", json::Value{std::move(rows)}}}};
}

} // namespace core::electronics
