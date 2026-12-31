#include "core/assembly/motion_link.h"

#include "core/assembly/lists.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <numbers>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace assembly {
namespace {

constexpr std::array<std::string_view, 4> KINDS{"gears", "belt", "screw", "rack"};
constexpr std::array<std::string_view, 4> SAID{"Gear pair", "Belt drive", "Lead screw", "Rack and pinion"};
constexpr std::array<std::string_view, LINK_SIZES> SIZES{"teeth", "driven_teeth", "pitch", "lead", "module"};

} // namespace

std::string_view name_of(LinkKind kind) { return KINDS[static_cast<std::size_t>(kind)]; }
std::string_view said(LinkKind kind) { return SAID[static_cast<std::size_t>(kind)]; }
std::string_view name_of(LinkSize size) { return SIZES[static_cast<std::size_t>(size)]; }

LinkKind link_kind_named(std::string_view name) {
    return static_cast<LinkKind>(std::distance(KINDS.begin(), std::ranges::find(KINDS, name)));
}

std::vector<LinkSize> sizes_of(LinkKind kind, bool turns) {
    switch (kind) {
    case LinkKind::gears:
        return {LinkSize::teeth, LinkSize::driven_teeth};
    case LinkKind::belt:
        return {LinkSize::teeth, turns ? LinkSize::driven_teeth : LinkSize::pitch};
    case LinkKind::screw:
        return {LinkSize::lead};
    case LinkKind::rack:
        break;
    }
    return {LinkSize::teeth, LinkSize::module};
}

double per_degree(const MotionLink &link, bool turns) {
    if (turns)
        return link.size(LinkSize::teeth) / link.size(LinkSize::driven_teeth);
    if (link.kind == LinkKind::screw)
        return link.size(LinkSize::lead) / 360;
    if (link.kind == LinkKind::belt)
        return link.size(LinkSize::teeth) * link.size(LinkSize::pitch) / 360;
    return std::numbers::pi * link.size(LinkSize::module) * link.size(LinkSize::teeth) / 360;
}
double per_degree(const MotionLink &link, bool turns, std::size_t driver) {
    return (link.opposed[driver] != link.reverse ? -1 : 1) * per_degree(link, turns);
}

static json::Value to_json(const BeltRun &belt) {
    auto known = belt.unknown;
    known.insert_or_assign("wheels", texts(belt.wheels));
    if (belt.closed)
        known.insert_or_assign("closed", json::Value{true});
    if (!belt.clamp.empty())
        known.insert_or_assign("clamp", json::Value{json::Object{{"instance", {belt.clamp}}, {"at", {json::Array{{belt.at[0]}, {belt.at[1]}, {belt.at[2]}}}}}});
    if (belt.loop)
        known.insert_or_assign("loop", json::Value{*belt.loop});
    if (belt.slot)
        known.insert_or_assign("slot", json::Value{*belt.slot});
    return {std::move(known)};
}

static BeltRun belt_run_of(const json::Value &value) {
    BeltRun belt;
    for (const auto &id : *value.member("wheels")->as<json::Array>())
        belt.wheels.push_back(*id.as<std::string>());
    belt.closed = flag(value, "closed");
    if (const auto *clamp = value.member("clamp")) {
        belt.clamp = *clamp->member("instance")->as<std::string>();
        const auto &at = *clamp->member("at")->as<json::Array>();
        for (std::size_t i = 0; i < std::min(at.size(), belt.at.size()); ++i)
            belt.at[i] = *at[i].as<double>();
    }
    for (const auto &[name, number] : {std::pair("loop", &belt.loop), std::pair("slot", &belt.slot)})
        if (const auto *given = value.member(name))
            *number = *given->as<double>();
    belt.unknown = *value.as<json::Object>();
    for (const char *name : {"wheels", "closed", "clamp", "loop", "slot"})
        belt.unknown.erase(name);
    return belt;
}

json::Value to_json(const MotionLink &link) {
    auto known = link.unknown;
    known.insert_or_assign("id", json::Value{link.id});
    known.insert_or_assign("name", json::Value{link.name});
    known.insert_or_assign("kind", json::Value{std::string(name_of(link.kind))});
    known.insert_or_assign("drivers", texts(link.drivers));
    known.insert_or_assign("driven", json::Value{link.driven});
    json::Object sizes;
    std::vector<std::string> typed;
    for (std::size_t i = 0; i < LINK_SIZES; ++i) {
        sizes.emplace(SIZES[i], json::Value{link.sizes[i]});
        if (link.typed[i])
            typed.emplace_back(SIZES[i]);
    }
    known.insert_or_assign("sizes", json::Value{std::move(sizes)});
    if (!typed.empty())
        known.insert_or_assign("typed", texts(typed));
    if (link.reverse)
        known.insert_or_assign("reverse", json::Value{true});
    json::Array opposed, offsets;
    for (const bool one : link.opposed)
        opposed.push_back({one});
    known.insert_or_assign("opposed", json::Value{std::move(opposed)});
    for (const double offset : link.offsets)
        offsets.push_back({offset});
    known.insert_or_assign("offsets", json::Value{std::move(offsets)});
    known.insert_or_assign("steps", json::Value{static_cast<double>(link.steps)});
    known.insert_or_assign("microsteps", json::Value{static_cast<double>(link.microsteps)});
    if (link.belt)
        known.insert_or_assign("belt", to_json(*link.belt));
    return {std::move(known)};
}

json::Value to_json(const MotorDrive &drive) {
    auto known = drive.unknown;
    known.insert_or_assign("id", json::Value{drive.id});
    known.insert_or_assign("mate", json::Value{drive.mate});
    known.insert_or_assign("speed", json::Value{drive.speed});
    if (drive.typed)
        known.insert_or_assign("typed", json::Value{true});
    return {std::move(known)};
}

MotionLink motion_link_of(const json::Value &value) {
    MotionLink link;
    link.id = *value.member("id")->as<std::string>();
    link.name = *value.member("name")->as<std::string>();
    link.kind = link_kind_named(*value.member("kind")->as<std::string>());
    for (const auto &id : *value.member("drivers")->as<json::Array>())
        link.drivers.push_back(*id.as<std::string>());
    link.driven = *value.member("driven")->as<std::string>();
    for (std::size_t i = 0; i < LINK_SIZES; ++i)
        if (const auto *size = value.member("sizes")->member(SIZES[i]))
            link.sizes[i] = *size->as<double>();
    if (const auto *typed = value.member("typed"))
        for (const auto &name : *typed->as<json::Array>())
            if (const auto found = std::ranges::find(SIZES, *name.as<std::string>()); found != SIZES.end())
                link.typed[static_cast<std::size_t>(std::distance(SIZES.begin(), found))] = true;
    for (const auto &one : *value.member("opposed")->as<json::Array>())
        link.opposed.push_back(*one.as<bool>());
    link.opposed.resize(link.drivers.size());
    link.reverse = flag(value, "reverse");
    for (const auto &offset : *value.member("offsets")->as<json::Array>())
        link.offsets.push_back(*offset.as<double>());
    link.offsets.resize(link.drivers.size());
    link.steps = static_cast<int>(*value.member("steps")->as<double>());
    link.microsteps = static_cast<int>(*value.member("microsteps")->as<double>());
    if (const auto *belt = value.member("belt"))
        link.belt = belt_run_of(*belt);
    link.unknown = *value.as<json::Object>();
    for (const char *name : {"id", "name", "kind", "drivers", "driven", "sizes", "typed", "opposed", "reverse", "offsets", "steps", "microsteps", "belt"})
        link.unknown.erase(name);
    return link;
}

MotorDrive motor_drive_of(const json::Value &value) {
    MotorDrive drive{.id = *value.member("id")->as<std::string>(),
                     .mate = *value.member("mate")->as<std::string>(),
                     .speed = *value.member("speed")->as<double>(),
                     .typed = flag(value, "typed"),
                     .unknown = *value.as<json::Object>()};
    for (const char *name : {"id", "mate", "speed", "typed"})
        drive.unknown.erase(name);
    return drive;
}

} // namespace assembly
