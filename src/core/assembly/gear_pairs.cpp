#include "core/assembly/gear_pairs.h"

#include "core/assembly/instance_commands.h"
#include "core/assembly/instances.h"
#include "core/assembly/lists.h"
#include "core/assembly/mates.h"
#include "core/assembly/motion_links.h"
#include "core/eval/model_gears.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace assembly {
namespace {

using core::Model;
using kernel::Motion;

constexpr double DEGREES = 180 / std::numbers::pi;

std::optional<GearAt> gear_on(const Model &model, const std::string &id) {
    GearAt result{.joint = find_mate(model, id), .part = nullptr, .gear = nullptr};
    if (!result.joint || result.joint->type != solver::Type::revolute || result.joint->moving.place != result.joint->moving.body())
        return std::nullopt;
    const auto instance = find(model, result.joint->moving.place);
    if (!instance)
        return std::nullopt;
    const auto part = std::ranges::find_if(model.parts, [&](const auto &one) { return one->id == instance->source; });
    if (part == model.parts.end())
        return std::nullopt;
    result.part = *part;
    for (const auto &feature : (*part)->features)
        if (feature->type == eval::model_gears::GEAR && !feature->suppressed)
            result.gear = feature;
    return result.gear ? std::optional(result) : std::nullopt;
}

/** Where an instance stands in the sub-assembly it belongs to. */
Motion body_at(const Model &model, const std::string &id) { return motion_of(find(model, id)->at); }

/** Where the frame of a still end stands there. */
Motion still_frame(const Model &model, const Mate &joint) { return kernel::then(motion_of(joint.still.frame), host_at(model, joint)); }

/** A place in other axes, as Stands has it. */
Stands seen(const Motion &one, const Motion &from) {
    const auto at = kernel::then(one, back(from));
    const double tilt = std::clamp(std::abs(at.turn[8]), 0.0, 1.0);
    return {.distance = std::hypot(at.shift.x, at.shift.y),
            .direction = std::atan2(at.shift.y, at.shift.x) * DEGREES,
            .turn = std::atan2(at.turn[3], at.turn[0]) * DEGREES,
            .height = at.shift.z,
            .way = at.turn[8] < 0 ? -1.0 : 1.0,
            .lean = std::acos(tilt) * DEGREES};
}

} // namespace

std::optional<Clash> insert(Model &model, const std::string &parent, json::Object source, const Motion &at) {
    source.insert_or_assign("at", numbers(at_of(at)));
    if (!parent.empty())
        source.insert_or_assign("into", json::Value{parent});
    const auto commands = instance_commands();
    const auto command = std::ranges::find_if(commands, [](const auto &one) { return std::string_view(one.name) == "insert_instance"; });
    auto placed = command->apply(model, json::Value{std::move(source)});
    if (auto *refused = std::get_if<core::Refusal>(&placed))
        return Clash{std::move(refused->reason)};
    model = std::get<core::Applied>(std::move(placed)).model;
    return std::nullopt;
}

Motion gear_at(const Model &model, const GearAt &gear) { return body_at(model, gear.instance()); }

Motion host_at(const Model &model, const Mate &joint) {
    const auto there = reached(model, joint.parent, joint.still.place);
    return there ? kernel::then(there->in_body, body_at(model, joint.still.body())) : Motion{};
}

double nozzle_of(const Model &model) {
    if (!model.printer)
        return 0.4;
    const auto found = model.printer->values.find("nozzle");
    return found == model.printer->values.end() ? 0.4 : found->second;
}

void keep(Model &model, Mate joint) {
    for (auto &one : model.mates)
        if (one->id == joint.id) {
            one = std::make_shared<const Mate>(std::move(joint));
            return;
        }
}

std::optional<GearPair> pair_of(const Model &model, const MotionLink &link) {
    if (link.kind != LinkKind::gears || link.drivers.size() != 1)
        return std::nullopt;
    const auto pinion = gear_on(model, link.drivers.front()), gear = gear_on(model, link.driven);
    if (!pinion || !gear || pinion->joint->parent != gear->joint->parent)
        return std::nullopt;
    return GearPair{std::make_shared<const MotionLink>(link), *pinion, *gear};
}

std::optional<GearPair> pair_at(const Model &model, const std::string &mate) {
    for (const auto &link : model.links)
        if (link->driven == mate || std::ranges::find(link->drivers, mate) != link->drivers.end())
            if (auto pair = pair_of(model, *link))
                return pair;
    return std::nullopt;
}

features::gear::Pair teeth_of(const Model &model, const GearPair &pair) {
    const auto one = eval::model_gears::teeth_of(model, *pair.pinion.gear), other = eval::model_gears::teeth_of(model, *pair.gear.gear);
    return {.pinion = one.count, .gear = other.count, .module = other.module, .angle = other.angle, .backlash = other.backlash};
}

Stands stands(const Model &model, const GearPair &pair) { return seen(body_at(model, pair.pinion.instance()), body_at(model, pair.gear.instance())); }

Stands placed(const Model &model, const GearPair &pair) { return seen(body_at(model, pair.pinion.instance()), still_frame(model, *pair.gear.joint)); }

features::gear::Standing standing(const Model &model, const GearPair &pair) {
    const auto its = stands(model, pair);
    const double each = per_degree(*pair.link, true, 0);
    return {.pinion = eval::model_gears::teeth_of(model, *pair.pinion.gear),
            .gear = eval::model_gears::teeth_of(model, *pair.gear.gear),
            .distance = its.distance,
            .direction = its.direction,
            .pinion_turn = its.turn,
            .gear_turn = 0,
            .per_turn = each == 0 ? 0 : its.way / each};
}

void mesh(Model &model, const GearPair &pair) {
    const auto its = stands(model, pair);
    const int teeth = eval::model_gears::teeth_of(model, *pair.pinion.gear).count, others = eval::model_gears::teeth_of(model, *pair.gear.gear).count;
    const double by = std::remainder(features::gear::pinion_turn(teeth, others, its.direction) - its.turn, 360.0 / teeth) * its.way;
    const auto turn = kernel::turned({{0, 0, 0}, {0, 0, 1}}, by);
    auto joint = *find_mate(model, pair.pinion.joint->id);
    const auto frame = motion_of(joint.moving.frame);
    joint.offset = at_of(kernel::then(kernel::then(frame, turn), kernel::then(back(frame), motion_of(joint.offset))));
    put_body(model, pair.pinion.instance(), kernel::then(turn, body_at(model, pair.pinion.instance())));
    keep(model, std::move(joint));
}

void put_pinion(Model &model, const GearPair &pair, double distance, double direction) {
    const auto was = placed(model, pair);
    const auto by_angle = [](double degrees, double far_off) {
        return kernel::Vec3{far_off * std::cos(degrees / DEGREES), far_off * std::sin(degrees / DEGREES), 0};
    };
    const auto from = by_angle(was.direction, was.distance), to = by_angle(direction, distance);
    // The way to go, turned into the axes of the sub-assembly.
    auto axes = still_frame(model, *pair.gear.joint);
    axes.shift = {0, 0, 0};
    const auto by = kernel::shifted(kernel::applied(axes, {to.x - from.x, to.y - from.y, 0}));
    auto joint = *find_mate(model, pair.pinion.joint->id);
    joint.still.frame = at_of(kernel::then(kernel::then(still_frame(model, joint), by), back(host_at(model, joint))));
    put_body(model, pair.pinion.instance(), kernel::then(body_at(model, pair.pinion.instance()), by));
    keep(model, std::move(joint));
}

} // namespace assembly
