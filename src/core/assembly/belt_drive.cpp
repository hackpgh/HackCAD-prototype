#include "core/assembly/belt_drive.h"

#include "core/assembly/instances.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/motion_links.h"
#include "core/assembly/scene.h"
#include "core/assembly/shelf_parts.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {

using core::Model;
using features::belt::Fault;
using features::belt::Point;
using kernel::Motion;
using kernel::Vec3;

namespace {

constexpr double DEGREES = 180 / std::numbers::pi;
/** A run that goes along a direction differs from it by at most this, in degrees. */
constexpr double MOST_LEAN = 10;
/** A piece of the belt on a pulley is straight over at most this angle, in radians. */
constexpr double PIECE = std::numbers::pi / 12;

/** What is fixed to a body of a sub-assembly, itself first. */
std::vector<std::string> fixed_to(const Model &model, const std::string &parent, const std::string &body) {
    std::vector<std::string> all{body};
    for (std::size_t i = 0; i < all.size(); ++i)
        for (const auto &mate : model.mates) {
            if (mate->type != solver::Type::fastened || mate->parent != parent)
                continue;
            const auto still = mate->still.body(), moving = mate->moving.body();
            const auto &other = still == all[i] ? moving : moving == all[i] ? still : all[i];
            if (std::ranges::find(all, other) == all.end())
                all.push_back(other);
        }
    return all;
}

/** 1 when a joint counts how the body moves, -1 when it counts how the other part moves past it. */
double side_of(const Model &model, const Mate &mate, const std::string &body) {
    const auto all = fixed_to(model, mate.parent, body);
    return std::ranges::find(all, mate.moving.body()) != all.end() ? 1 : -1;
}

Clash wrong_with(const Fault &fault, const std::vector<BeltWheel> &wheels) {
    const auto &first = wheels[std::min(fault.first, wheels.size() - 1)].name, &second = wheels[std::min(fault.second, wheels.size() - 1)].name;
    switch (fault.kind) {
    case Fault::Kind::few:
        return Clash{"A belt goes round two pulleys at least. Click the pulley of the motor and then an idler or a second pulley."};
    case Fault::Kind::overlap:
        return Clash{first + " and " + second + " are so close that no belt goes round them. Move them apart."};
    case Fault::Kind::inside:
        break;
    }
    return Clash{"The belt goes round the outside of all pulleys and does not reach " + first + ". Leave it out, or move it outwards."};
}

} // namespace

bool BeltPath::in_line() const { return std::abs(off) <= IN_LINE && lean <= PARALLEL; }

std::variant<BeltWheel, Clash> belt_wheel(const Model &model, const std::string &parent, const std::string &way) {
    const auto stands = stands_in(model, parent, way);
    const auto name = name_at(model, way);
    if (!stands)
        return Clash{"A pulley of this belt is gone."};
    const auto part = shelf_part_at(model, parent, way);
    const auto belt = part ? part->connector("belt") : std::nullopt;
    const double teeth = part ? part->value("teeth") : 0;
    if (!belt || teeth <= 0)
        return Clash{name + " is no pulley for a belt. Take a GT2 pulley or idler from the library."};
    const double pitch = part->value("pitch");
    return BeltWheel{.way = way, .name = name, .at = kernel::then(*belt, *stands), .teeth = teeth, .pitch = pitch > 0 ? pitch : 2};
}

std::variant<BeltPath, Clash> belt_path(const Model &model, const std::string &parent, const std::vector<std::string> &ways) {
    BeltPath path;
    path.parent = parent;
    for (const auto &way : ways) {
        auto wheel = belt_wheel(model, parent, way);
        if (auto *clash = std::get_if<Clash>(&wheel))
            return std::move(*clash);
        path.wheels.push_back(std::get<BeltWheel>(std::move(wheel)));
    }
    if (path.wheels.size() < 2)
        return wrong_with({}, path.wheels.empty() ? std::vector<BeltWheel>(1) : path.wheels);
    const auto &first = path.wheels[0].at;
    const auto axis = column(first, 2);
    path.frame = motion_of(frame_of(first.shift, axis, add(path.wheels[1].at.shift, first.shift, -1)));
    const auto into = back(path.frame);
    for (std::size_t i = 0; i < path.wheels.size(); ++i) {
        const auto &wheel = path.wheels[i];
        const auto at = kernel::applied(into, wheel.at.shift);
        path.flat.push_back({{at.x, at.y}, features::belt::pitch_radius(wheel.teeth, path.wheels[0].pitch)});
        if (std::abs(at.z) > std::abs(path.off)) {
            path.off = at.z;
            path.off_wheel = i;
        }
        const double lean = std::acos(std::min(1.0, std::abs(dot(axis, column(wheel.at, 2))))) * DEGREES;
        if (lean > path.lean) {
            path.lean = lean;
            path.lean_wheel = i;
        }
    }
    auto loop = features::belt::loop_round(path.flat);
    if (const auto *fault = std::get_if<Fault>(&loop))
        return wrong_with(*fault, path.wheels);
    path.loop = std::get<features::belt::Loop>(std::move(loop));
    return path;
}

std::optional<BeltPath> belt_path(const Model &model, const MotionLink &link) {
    const auto its = link.belt ? joined(model, link) : std::nullopt;
    if (!its)
        return std::nullopt;
    std::vector<std::string> ways;
    for (const auto &id : link.belt->wheels)
        ways.push_back(way_to(model, its->parent, id));
    if (std::ranges::find(ways, std::string()) != ways.end())
        return std::nullopt;
    auto path = belt_path(model, its->parent, ways);
    auto *found = std::get_if<BeltPath>(&path);
    return found ? std::optional(std::move(*found)) : std::nullopt;
}

OnBelt nearest_run(const BeltPath &path, const Vec3 &point, const std::optional<Vec3> &along_way) {
    const auto at = kernel::applied(back(path.frame), point);
    OnBelt best;
    best.off = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < path.loop.runs.size(); ++i) {
        const auto &run = path.loop.runs[i];
        const double length = run.length();
        if (length < 1e-9 || (along_way && std::abs(dot(way_of(path, i), *along_way)) < std::cos(MOST_LEAN / DEGREES)))
            continue;
        const Point way{(run.end.x - run.start.x) / length, (run.end.y - run.start.y) / length};
        const double along = std::clamp((at.x - run.start.x) * way.x + (at.y - run.start.y) * way.y, 0.0, length);
        const Point there{run.start.x + way.x * along, run.start.y + way.y * along};
        const double off = std::hypot(at.x - there.x, at.y - there.y, at.z);
        if (off < best.off - 1e-6)
            best = {.run = i, .at = there, .off = off};
    }
    return best;
}

Vec3 way_of(const BeltPath &path, std::size_t run) {
    const auto &its = path.loop.runs[run];
    return unit(kernel::turned_by(path.frame, {its.end.x - its.start.x, its.end.y - its.start.y, 0}));
}

std::optional<OnBelt> at_clamp(const Model &model, const MotionLink &link, const BeltPath &path) {
    const auto way = link.belt && !link.belt->clamp.empty() ? way_to(model, path.parent, link.belt->clamp) : std::string();
    const auto stands = way.empty() ? std::nullopt : stands_in(model, path.parent, way);
    if (!stands)
        return std::nullopt;
    const auto &at = link.belt->at;
    return nearest_run(path, kernel::applied(*stands, {at[0], at[1], at[2]}));
}

std::optional<bool> belt_opposed(const Model &model, const MotionLink &link) {
    const auto path = belt_path(model, link);
    if (!path)
        return std::nullopt;
    const auto driver = find_mate(model, link.drivers.front()), driven = find_mate(model, link.driven);
    const auto body_of = [](const std::string &way) { return way.substr(0, way.find('/')); };
    const auto up = column(path->frame, 2);
    const double turning = side_of(model, *driver, body_of(path->wheels[0].way)) * dot(joint_axis(model, *driver), up);
    if (driven->type == solver::Type::revolute)
        return turning * side_of(model, *driven, body_of(path->wheels[1].way)) * dot(joint_axis(model, *driven), up) < 0;
    const auto held = at_clamp(model, link, *path);
    if (!held)
        return std::nullopt;
    const auto clamp = body_of(way_to(model, path->parent, link.belt->clamp));
    return turning * side_of(model, *driven, clamp) * dot(joint_axis(model, *driven), way_of(*path, held->run)) < 0;
}

Vec3 joint_axis(const Model &model, const Mate &mate) {
    const auto still = stands_in(model, mate.parent, mate.still.place);
    return still ? column(kernel::then(motion_of(mate.still.frame), *still), 2) : Vec3{0, 0, 1};
}

std::shared_ptr<const Mate> joint_moving(const Model &model, const std::string &parent, const std::string &body, solver::Type type, bool through_fixed) {
    const auto all = through_fixed ? fixed_to(model, parent, body) : std::vector<std::string>{body};
    std::shared_ptr<const Mate> other;
    for (const auto &one : all)
        for (const auto &mate : model.mates) {
            if (mate->type != type || mate->parent != parent)
                continue;
            if (mate->moving.body() == one)
                return mate;
            if (mate->still.body() == one && !other)
                other = mate;
        }
    return other;
}

bool sweep_belt(const Model &model, MotionLink &link) {
    if (!link.belt)
        return false;
    auto &belt = *link.belt;
    const auto first = belt.wheels.empty() ? std::string() : belt.wheels.front();
    bool changed = std::erase_if(belt.wheels, [&](const auto &id) { return !find(model, id); }) > 0;
    if (!belt.clamp.empty() && !find(model, belt.clamp)) {
        belt.clamp.clear();
        changed = true;
    }
    if (belt.wheels.size() < 2 || belt.wheels.front() != first || link.kind != LinkKind::belt) {
        link.belt.reset();
        changed = true;
    }
    return changed;
}

std::vector<BoughtBelt> belts_of(const Model &model) {
    std::vector<BoughtBelt> all;
    for (const auto &link : model.links) {
        const auto path = belt_path(model, *link);
        if (!path)
            continue;
        BoughtBelt belt{.name = link->name, .length = path->loop.length, .closed = link->belt->closed};
        if (belt.closed && link->belt->loop)
            belt.length = *link->belt->loop;
        for (const auto &leaf : leaves(model))
            if (leaf.path == path->wheels[0].way || leaf.path.ends_with("/" + path->wheels[0].way))
                ++belt.count;
        if (belt.count > 0)
            all.push_back(std::move(belt));
    }
    return all;
}

std::vector<kernel::Shape> belt_shapes(const Model &model, const BeltPath &path) {
    // Where the sub-assembly stands in the project: that of a pulley there, less where the pulley stands in it.
    std::optional<Motion> world;
    if (path.parent.empty())
        world = Motion{};
    else
        for (const auto &leaf : leaves(model))
            if (leaf.path.ends_with("/" + path.wheels[0].way)) {
                world = kernel::then(back(*stands_in(model, path.parent, path.wheels[0].way)), leaf.at);
                break;
            }
    std::vector<kernel::Shape> all;
    if (!world)
        return all;
    const auto add_piece = [&](const Point &from, const Point &to) {
        const double length = std::hypot(to.x - from.x, to.y - from.y);
        const auto box = length < 1e-3 ? kernel::Result<kernel::Shape>(kernel::Failure{.error = kernel::Error::empty_result, .reason = {}})
                                       : kernel::box(length, BELT_TEETH + BELT_BACK, BELT_WIDTH);
        if (!box)
            return;
        // The belt goes counter-clockwise, so its teeth are to the left.
        const Vec3 x{(to.x - from.x) / length, (to.y - from.y) / length, 0}, y{-x.y, x.x, 0};
        const auto corner = add({from.x, from.y, -BELT_WIDTH / 2}, y, -BELT_BACK);
        const auto at = kernel::then(kernel::then(motion_of(frame_of(corner, {0, 0, 1}, x)), path.frame), *world);
        if (auto placed = kernel::placed(*box, at))
            all.push_back(std::move(placed->shape));
    };
    for (const auto &run : path.loop.runs)
        add_piece(run.start, run.end);
    for (const auto &arc : path.loop.arcs) {
        const auto &wheel = path.flat[arc.wheel];
        const int pieces = std::max(1, static_cast<int>(std::ceil(arc.wrap / PIECE)));
        const auto on = [&](int i) {
            const double angle = arc.from + arc.wrap * i / pieces;
            return Point{wheel.at.x + wheel.radius * std::cos(angle), wheel.at.y + wheel.radius * std::sin(angle)};
        };
        for (int i = 0; i < pieces; ++i)
            add_piece(on(i), on(i + 1));
    }
    return all;
}

} // namespace assembly
