#include "core/electronics/design_check.h"

#include "core/assembly/instances.h"
#include "core/assembly/placed_parts.h"
#include "core/electronics/board_form.h"
#include "core/electronics/modules.h"
#include "core/eval/model_steps.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"
#include "core/kernel/thread.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using assembly::PlacedBody;
using kernel::Vec3;

constexpr double TOUCH = 1e-4;  // closer than this is a touch
constexpr double AHEAD = 30;    // how far in front of a port an opening is looked for
constexpr double BEHIND = 3;    // a plug may stand in its opening
constexpr double WIDEST = 40;   // half of the widest opening that is measured
constexpr double AWAY = 15;     // how far beside a port an opening is looked for
constexpr double STEP = 0.5;

Vec3 along(const Vec3 &from, const Vec3 &way, double by) { return {from.x + way.x * by, from.y + way.y * by, from.z + way.z * by}; }

/** The steps whose faces hold a module: what its mount added to the body, by the start of their names. */
std::vector<std::string> mounts_of(const Model &model, const std::string &module) {
    std::vector<std::string> mounts;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (const auto *of = eval::model_steps::text_of(feature->params, "of"); feature->type == "footprint" && of && *of == module)
                mounts.push_back(feature->id + "/");
    return mounts;
}

/** The faces of a body that hold the module: its mount, or its standoffs on a mounting plate. */
std::vector<std::uint32_t> holding(const naming::FaceNames &faces, const std::vector<std::string> &mounts, const std::string &module) {
    const auto holds = [&](const std::string &name) {
        return std::ranges::any_of(mounts, [&](const auto &mount) { return name.starts_with(mount); }) ||
               std::ranges::any_of(std::array{"stand-", "bore-", "room-"}, [&](const char *piece) { return name.find(piece + module + "-") != std::string::npos; });
    };
    std::vector<std::uint32_t> found;
    for (std::size_t i = 0; i < faces.size(); ++i)
        if (std::ranges::any_of(faces[i], holds))
            found.push_back(static_cast<std::uint32_t>(i + 1));
    return found;
}

/** Looks through the bodies in front of a port, along lines beside its middle. */
class Front {
  public:
    Front(const std::vector<const PlacedBody *> &bodies, const kernel::Motion &at, const library::Port &port, double up)
        : middle_(kernel::applied(at, {port.at.x, port.at.y, up})), out_(kernel::turned_by(at, {port.direction.x, port.direction.y, 0})),
          side_(kernel::turned_by(at, {-port.direction.y, port.direction.x, 0})), up_(kernel::turned_by(at, {0, 0, 1})) {
        const auto from = along(middle_, out_, -BEHIND), to = along(middle_, out_, AHEAD);
        const auto reach = assembly::box_around({from, to});
        for (const auto *body : bodies)
            if (assembly::share(body->box, reach, -(WIDEST + AWAY)))
                bodies_.push_back(body);
    }

    const Vec3 &middle() const { return middle_; }

    /** The first body that is in the way at a place beside the middle; null for none. */
    const PlacedBody *wall(double side, double up) const {
        const auto from = along(along(middle_, side_, side), up_, up);
        const PlacedBody *nearest = nullptr;
        double least = AHEAD;
        for (const auto *body : bodies_) {
            const auto back = assembly::back(body->at);
            const auto met = kernel::crossings(body->solid->shape, kernel::applied(back, from), kernel::turned_by(back, out_));
            for (const double way : met ? *met : std::vector<double>())
                if (way > -BEHIND && way < least) {
                    least = way;
                    nearest = body;
                }
        }
        return nearest;
    }

    /** How far the opening goes from a place beside the middle, to one side (`side`) or up (`up`); nothing when no wall ends it. */
    std::optional<double> edge(double from_side, double from_up, double side, double up) const {
        for (double way = STEP; way <= WIDEST; way += STEP) {
            if (!wall(from_side + side * way, from_up + up * way))
                continue;
            double free = way - STEP, blocked = way;
            while (blocked - free > 0.01) {
                const double half = (free + blocked) / 2;
                (wall(from_side + side * half, from_up + up * half) ? blocked : free) = half;
            }
            return (free + blocked) / 2;
        }
        return std::nullopt;
    }

  private:
    Vec3 middle_, out_, side_, up_;
    std::vector<const PlacedBody *> bodies_;
};

/** The middle of the opening around a free place, beside the middle of the port; nothing when no wall is around it. */
std::optional<std::array<double, 2>> opening(const Front &front, double side, double up) {
    const auto left = front.edge(side, up, -1, 0), right = front.edge(side, up, 1, 0);
    const auto under = front.edge(side, up, 0, -1), over = front.edge(side, up, 0, 1);
    if (!left && !right && !under && !over)
        return std::nullopt;
    // Only a pair of edges has a middle: a notch that is open at the top says nothing about the height.
    return std::array{side + (left && right ? (*right - *left) / 2 : 0), up + (under && over ? (*over - *under) / 2 : 0)};
}

/** The nearest place beside a blocked middle that is free and has a wall around it. */
std::optional<std::array<double, 2>> beside(const Front &front) {
    for (double way = STEP; way <= AWAY; way += STEP)
        for (const auto &[side, up] : std::array<std::array<double, 2>, 4>{{{way, 0}, {-way, 0}, {0, way}, {0, -way}}}) {
            if (front.wall(side, up))
                continue;
            const auto found = opening(front, side, up);
            const auto beyond = [&](double dx, double dy) { return front.edge(side, up, dx, dy).has_value(); };
            if (found && beyond(side == 0 ? 1 : (side > 0 ? 1 : -1), 0) && beyond(0, up < 0 ? -1 : 1)) // not the end of the wall
                return found;
        }
    return std::nullopt;
}

ModuleFinding look_at_port(const Front &front, const Module &module, const library::Port &port) {
    ModuleFinding found{.feature = module.feature, .name = module.name, .kind = ModuleFinding::Kind::port, .port = port.name, .at = front.middle()};
    const auto *wall = front.wall(0, 0);
    if (wall)
        found.other = wall->body;
    const auto hole = wall ? beside(front) : opening(front, 0, 0);
    if (!hole) {
        found.state = wall ? ModuleFinding::State::blocked : ModuleFinding::State::open;
    } else {
        const auto [side, up] = *hole;
        found.offset = port.up ? std::hypot(side, up) : std::abs(side); // without a stated height only sideways
        found.state = found.offset > MOST_OFFSET ? ModuleFinding::State::off : ModuleFinding::State::aligned;
    }
    if (found.state == ModuleFinding::State::off || found.state == ModuleFinding::State::blocked)
        found.level = ModuleFinding::Level::warning;
    return found;
}

/** The room that the module takes: its body, and for a typed board the block up to its tallest parts. */
kernel::Result<kernel::Shape> room_of(const Module &module, const PlacedBody &body) {
    if (!module.part.empty())
        return body.solid->shape;
    const auto block = block_of(module.outline, module.height + module.below, module.feature);
    if (!block)
        return block.failure();
    auto lying = kernel::placed(block->shape, kernel::then(kernel::shifted({0, 0, -module.below}), module.at));
    if (!lying)
        return lying.failure();
    return std::move(lying->shape);
}

/** The least room between a module and the bodies around it. */
ModuleFinding look_around(const Model &model, const Module &module, const PlacedBody &own, const std::vector<const PlacedBody *> &others) {
    ModuleFinding found{.feature = module.feature, .name = module.name, .kind = ModuleFinding::Kind::unchecked};
    const auto middle = found.at = assembly::middle(own.box);
    const bool inside = std::ranges::any_of(others, [&](const auto *body) { return assembly::share(body->box, {middle, middle}, -TOUCH); });
    if (!inside)
        return found;
    const auto room = room_of(module, own);
    const auto mounts = mounts_of(model, module.feature);
    std::optional<double> least;
    for (const auto *body : others) {
        if (!room)
            break;
        const auto there = kernel::placed(*room, kernel::then(own.at, assembly::back(body->at)));
        const auto apart = there ? kernel::gap_beside(there->shape, body->solid->shape, holding(body->solid->faces, mounts, module.feature)) : there.failure();
        if (apart && *apart && (!least || **apart < *least)) {
            least = **apart;
            found.other = body->body;
        }
    }
    if (!least)
        return found;
    found.kind = ModuleFinding::Kind::clearance;
    found.distance = *least < TOUCH ? 0 : *least;
    found.level = found.distance == 0 ? ModuleFinding::Level::error : found.distance < LEAST_ROOM ? ModuleFinding::Level::warning : ModuleFinding::Level::ok;
    return found;
}

} // namespace

std::optional<std::vector<ModuleFinding>> design_check(const Model &model, const std::function<bool()> &stop) {
    const auto parts = assembly::placed_parts(model, stop);
    if (!parts)
        return std::nullopt;
    std::vector<ModuleFinding> findings;
    for (const auto &own : parts->bodies) {
        const auto *step = step_named(model, own.body);
        const auto module = step ? module_of(model, *step) : std::nullopt;
        if (!module || !own.solid || own.solid->mesh)
            continue;
        std::vector<const PlacedBody *> others;
        for (const auto &other : parts->bodies)
            if (&other != &own && other.solid && !other.solid->mesh)
                others.push_back(&other);
        if (stop())
            return std::nullopt;
        findings.push_back(look_around(model, *module, own, others));
        const auto at = kernel::then(module->at, own.at);
        for (const auto &port : module->ports) {
            if (stop())
                return std::nullopt;
            findings.push_back(look_at_port(Front(others, at, port, port.up.value_or(module->underside + module->thickness)), *module, port));
        }
    }
    return findings;
}

json::Value read_design_check(const Model &model, const json::Value & /*args*/, const std::function<bool()> &stop) {
    constexpr std::array LEVELS{"ok", "warning", "error"}, KINDS{"clearance", "port", "unchecked"};
    constexpr std::array STATES{"aligned", "off", "blocked", "open"};
    json::Array rows;
    for (const auto &one : design_check(model, stop).value_or(std::vector<ModuleFinding>())) {
        json::Object row{{"feature", json::Value{one.feature}},
                         {"name", json::Value{one.name}},
                         {"kind", json::Value{std::string(KINDS.at(static_cast<std::size_t>(one.kind)))}},
                         {"level", json::Value{std::string(LEVELS.at(static_cast<std::size_t>(one.level)))}},
                         {"at", eval::model_steps::numbers({one.at.x, one.at.y, one.at.z})}};
        if (!one.other.empty())
            row.emplace("other", json::Value{one.other});
        if (one.kind == ModuleFinding::Kind::clearance)
            row.emplace("distance", json::Value{one.distance});
        if (one.kind == ModuleFinding::Kind::port) {
            row.emplace("port", json::Value{one.port});
            row.emplace("state", json::Value{std::string(STATES.at(static_cast<std::size_t>(one.state)))});
            row.emplace("offset", json::Value{one.offset});
        }
        rows.push_back({std::move(row)});
    }
    return {json::Object{{"rows", json::Value{std::move(rows)}}}};
}

} // namespace core::electronics
