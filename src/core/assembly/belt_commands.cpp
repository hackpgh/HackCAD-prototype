#include "core/assembly/belt_commands.h"

#include "core/assembly/belt_drive.h"
#include "core/assembly/gear_pairs.h"
#include "core/assembly/instances.h"
#include "core/assembly/link_commands.h"
#include "core/assembly/lists.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/mate_picks.h"
#include "core/assembly/motion_links.h"
#include "core/assembly/scene.h"
#include "core/assembly/shelf_parts.h"
#include "core/attach/body.h"
#include "core/features/fits.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Applied;
using core::Model;
using core::Refusal;
using kernel::Motion;
using kernel::Vec3;

/** A belt that runs across the way of what it pulls by more, in degrees, does not pull it. */
constexpr double ACROSS = 10;
/** An idler is not moved further than this for a closed loop, in mm. */
constexpr double FURTHEST = 1000;
/** Lengths that differ by less, in mm, are the same here. */
constexpr double SAME = 0.01;
/** Half the length of the clamp, which stays on the straight run. */
constexpr double HALF_CLAMP = 10;
/** A clamp that is further from its part, in mm, does not touch it. */
constexpr double TOUCHES = 0.1;

std::vector<double> lengths(const json::Value &args) {
    std::vector<double> all;
    if (const auto *list = args.member("stock"))
        for (const auto &one : *list->as<json::Array>())
            all.push_back(*one.as<double>());
    return all;
}

/** Moves a wheel by a motion of the sub-assembly; a joint that holds it goes on from the new place. */
std::optional<Clash> bring(Model &model, const std::string &parent, const std::string &way, const Motion &by) {
    const auto body = way.substr(0, way.find('/'));
    std::shared_ptr<const Mate> held;
    for (const auto &mate : model.mates) {
        if (mate->parent != parent || (mate->still.body() != body && mate->moving.body() != body))
            continue;
        if (held)
            return Clash{name_at(model, way) + " is held by several joints, so HackCAD cannot move it. Move what holds it by hand."};
        held = mate;
    }
    const auto stands = *stands_in(model, parent, body);
    if (held) {
        const auto still = stands_in(model, parent, held->still.place);
        if (!still)
            return Clash{"A part of the joint of " + name_at(model, way) + " is gone."};
        const auto end = kernel::then(motion_of(held->still.frame), *still);
        const auto offset = motion_of(held->offset);
        auto joint = *held;
        if (held->moving.body() == body) {
            joint.offset = at_of(kernel::then(kernel::then(kernel::then(offset, end), by), back(end)));
        } else {
            const auto now = kernel::then(end, by);
            joint.offset = at_of(kernel::then(kernel::then(offset, end), back(now)));
        }
        keep(model, std::move(joint));
    }
    put_body(model, body, kernel::then(stands, by));
    return solve(model, parent);
}

/** Sets all pulleys level with that of the motor, and parallel to it (C6). */
std::optional<Clash> line_up(Model &model, const BeltPath &path) {
    const auto axis = column(path.frame, 2);
    for (std::size_t i = 1; i < path.wheels.size(); ++i) {
        const auto &wheel = path.wheels[i];
        auto its = column(wheel.at, 2);
        if (dot(its, axis) < 0)
            its = {-its.x, -its.y, -its.z};
        const auto across = cross(its, axis);
        const double sine = std::sqrt(dot(across, across)), high = dot(add(wheel.at.shift, path.frame.shift, -1), axis);
        Motion by;
        if (sine > 1e-9)
            by = kernel::turned({wheel.at.shift, unit(across)}, std::asin(std::min(1.0, sine)) * 180 / std::numbers::pi);
        by = kernel::then(by, kernel::shifted({-axis.x * high, -axis.y * high, -axis.z * high}));
        if (sine <= 1e-9 && std::abs(high) < 1e-9)
            continue;
        if (auto clash = bring(model, path.parent, wheel.way, by))
            return clash;
    }
    return std::nullopt;
}

/** What a belt is made of while its command runs. */
struct Wanted {
    std::string parent;
    std::vector<std::string> ways;
    BeltRun run;
    std::vector<double> stock;
};

/** Brings the wheels where the arguments want them, and chooses the closed loop. */
std::variant<BeltPath, Clash> arranged(Model &model, const json::Value &args, Wanted &wanted, std::vector<std::string> &notices) {
    auto found = belt_path(model, wanted.parent, wanted.ways);
    if (auto *path = std::get_if<BeltPath>(&found); path && flag(args, "line_up") && (std::abs(path->off) > 1e-6 || path->lean > 1e-6)) {
        if (auto clash = line_up(model, *path))
            return std::move(*clash);
        notices.push_back("The pulleys are level with that of the motor now. Check that what holds them allows it.");
        found = belt_path(model, wanted.parent, wanted.ways);
    }
    const auto *path = std::get_if<BeltPath>(&found);
    if (!path)
        return found;
    if (path->lean > ACROSS)
        return Clash{path->wheels[path->lean_wheel].name + " leans " + features::number_text(std::round(path->lean * 10) / 10) +
                     "° against the pulley of the motor, so no belt runs over both. Turn it so that their axes are parallel."};
    if (!wanted.run.closed) {
        wanted.run.loop.reset();
        wanted.run.slot.reset();
        return found;
    }
    const auto last = path->flat.size() - 1;
    if (!wanted.stock.empty()) {
        const auto best = features::belt::nearest(path->flat, last, wanted.stock);
        if (!best)
            return Clash{"No closed loop of the library fits here. Take an open belt with a clamp, or type the length of a loop that you have."};
        wanted.run.loop = best->length;
    }
    if (!wanted.run.loop)
        return found;
    const auto move = features::belt::move_for(path->flat, last, *wanted.run.loop, FURTHEST);
    const auto &idler = path->wheels[last].name;
    if (!move)
        return Clash{"A loop of " + mm(*wanted.run.loop) + " does not go round these pulleys, wherever " + idler + " stands. Take another length."};
    if (wanted.run.slot && std::abs(*move) > *wanted.run.slot + SAME)
        return Clash{idler + " has to move " + move_words(*move) + " for the loop of " + mm(*wanted.run.loop) + ", and its slot allows only " + mm(*wanted.run.slot) +
                     ". Move what holds it, or take another loop."};
    if (!flag(args, "move_idler") || std::abs(*move) < 1e-6)
        return found;
    const auto way = unit(kernel::turned_by(path->frame, {path->flat[last].at.x - path->flat[0].at.x, path->flat[last].at.y - path->flat[0].at.y, 0}));
    if (auto clash = bring(model, wanted.parent, wanted.ways[last], kernel::shifted({way.x * *move, way.y * *move, way.z * *move})))
        return std::move(*clash);
    notices.push_back(idler + " was moved " + move_words(*move) + ". Check that its slot or its holes allow it.");
    return belt_path(model, wanted.parent, wanted.ways);
}

/** How the belt goes through the part that it pulls: the clamp at the run beside it, or the part itself (C5). */
std::optional<Clash> clamp_on(Model &model, const json::Value &args, const BeltPath &path, const std::string &pulled, const Mate &slider, BeltRun &run,
                              std::vector<std::string> &notices) {
    const auto travel = joint_axis(model, slider);
    const auto box = box_in(model, core::attach::bodies_of(model), path.parent, pulled);
    const auto centre = box ? middle(*box) : stands_in(model, path.parent, pulled)->shift;
    auto held = nearest_run(path, centre, travel);
    if (!std::isfinite(held.off))
        return Clash{"No straight run of this belt goes along the way of " + name_at(model, pulled) + ", so it cannot pull it. Turn the pulleys, or put them in a line along the rail."};
    const auto way = way_of(path, held.run);
    if (const double lean = std::acos(std::min(1.0, std::abs(dot(way, travel)))) * 180 / std::numbers::pi; lean > PARALLEL)
        notices.push_back("The belt runs " + features::number_text(std::round(lean * 10) / 10) + "° across the way of " + name_at(model, pulled) + ", so it gets tighter as that moves.");
    const auto &its = path.loop.runs[held.run];
    const double length = its.length();
    const double from = std::hypot(held.at.x - its.start.x, held.at.y - its.start.y);
    const double kept = std::clamp(from, std::min(HALF_CLAMP, length / 2), std::max(length - HALF_CLAMP, length / 2));
    held.at = {its.start.x + (its.end.x - its.start.x) * kept / length, its.start.y + (its.end.y - its.start.y) * kept / length};
    const auto point = kernel::applied(path.frame, {held.at.x, held.at.y, 0});
    const auto itself = shelf_part_at(model, path.parent, pulled);
    const auto *part = itself && itself->tagged("clamp") ? nullptr : args.member("clamp_part"); // one clamp holds the belt
    auto holder = pulled;
    if (part) {
        if (auto clash = insert(model, path.parent, shelf_source(*part), {}))
            return clash;
        holder = model.instances.back()->id;
        const auto clamp = shelf_part_at(model, path.parent, holder);
        const auto belt = clamp ? clamp->connector("belt") : std::nullopt;
        const auto seat = clamp ? clamp->connector("seat") : std::nullopt;
        if (!belt || !seat)
            return Clash{"This part is no clamp for a belt."};
        // Its seat faces the part that it goes on.
        auto up = column(path.frame, 2);
        if (dot(add(centre, point, -1), up) > 0)
            up = {-up.x, -up.y, -up.z};
        const auto at = kernel::then(back(*belt), motion_of(frame_of(point, up, way)));
        put_body(model, holder, at);
        fasten(model, path.parent, pulled, holder);
        if (box) {
            const double foot = dot(kernel::then(*seat, at).shift, up), face = extent(*box, up)[1];
            if (foot - face > TOUCHES)
                notices.push_back("The clamp is " + mm(foot - face) + " away from " + name_at(model, pulled) + ". Put a spacer between them, or move the pulleys.");
            else if (face - foot > TOUCHES)
                notices.push_back("The clamp may run into " + name_at(model, pulled) + " by up to " + mm(face - foot) + ". Move the pulleys, or make room for it.");
        }
        notices.push_back("The clamp still needs its two M3 screws: drill their holes into " + name_at(model, pulled) + ".");
    }
    const auto in = kernel::applied(back(*stands_in(model, path.parent, holder)), point);
    run.clamp = holder.substr(holder.rfind('/') + 1);
    run.at = {in.x, in.y, in.z};
    return std::nullopt;
}

void read_run(const json::Value &args, BeltRun &run) {
    if (args.member("closed"))
        run.closed = flag(args, "closed");
    for (const auto &[name, number] : {std::pair("loop", &run.loop), std::pair("slot", &run.slot)})
        if (const auto *given = args.member(name))
            *number = *given->as<double>();
}

/** The settings of a link among the arguments. */
json::Object link_settings(const json::Value &args) {
    json::Object its;
    for (const char *name : {"name", "steps", "microsteps"})
        if (const auto *given = args.member(name))
            its.emplace(name, *given);
    return its;
}

std::variant<BeltPlan, Clash> finished(Applied made, const std::string &id, BeltRun run) {
    auto link = *find_link(made.model, id);
    link.belt = std::move(run);
    take_stated(made.model, link);
    take_hold(made.model, link);
    if (auto clash = against(made.model, link))
        return std::move(*clash);
    for (auto &one : made.model.links)
        if (one->id == id)
            one = std::make_shared<const MotionLink>(link);
    return BeltPlan{.link = id, .made = std::move(made)};
}

std::variant<BeltPlan, Clash> add_belt(const Model &before, const json::Value &args) {
    Applied result{before, {}};
    auto &model = result.model;
    Wanted wanted{.parent = text_in(args, "into"), .ways = {text_in(args, "pulley")}, .run = {}, .stock = lengths(args)};
    if (const auto *idlers = args.member("idlers"))
        for (const auto &one : *idlers->as<json::Array>())
            wanted.ways.push_back(*one.as<std::string>());
    read_run(args, wanted.run);
    for (std::size_t i = 0; i < wanted.ways.size(); ++i) {
        if (std::find(wanted.ways.begin(), wanted.ways.begin() + static_cast<std::ptrdiff_t>(i), wanted.ways[i]) != wanted.ways.begin() + static_cast<std::ptrdiff_t>(i))
            return Clash{name_at(model, wanted.ways[i]) + " was picked twice. Click another pulley."};
        if (auto wheel = belt_wheel(model, wanted.parent, wanted.ways[i]); auto *clash = std::get_if<Clash>(&wheel))
            return std::move(*clash);
        wanted.run.wheels.push_back(wanted.ways[i].substr(wanted.ways[i].rfind('/') + 1));
    }
    const auto pulley = name_at(model, wanted.ways[0]);
    const auto driver = joint_moving(model, wanted.parent, wanted.ways[0].substr(0, wanted.ways[0].find('/')), solver::Type::revolute, false);
    if (!driver)
        return Clash{pulley + " turns in no joint, so no motor can drive it. Give it a Revolute joint on the shaft of its motor first, or put the motor at the end of a rail with its pulley on."};
    if (wanted.ways.size() < 2)
        return Clash{"A belt goes round two pulleys at least. Click the idler or the second pulley."};
    const auto pulled = text_in(args, "clamp");
    std::shared_ptr<const Mate> driven;
    if (!pulled.empty()) {
        if (!stands_in(model, wanted.parent, pulled))
            return missing("clamp", pulled);
        driven = joint_moving(model, wanted.parent, pulled.substr(0, pulled.find('/')), solver::Type::slider, true);
        if (!driven)
            return Clash{name_at(model, pulled) + " slides in no joint, so the belt cannot pull it along. Give it a Slider joint on its rail first."};
    } else if (!wanted.run.closed) {
        return Clash{"Click the part that the belt pulls: its ends are clamped there."};
    } else {
        driven = joint_moving(model, wanted.parent, wanted.ways[1].substr(0, wanted.ways[1].find('/')), solver::Type::revolute, false);
        if (!driven)
            return Clash{name_at(model, wanted.ways[1]) + " turns in no joint, so this belt drives nothing. Give it a Revolute joint, or click the part that the belt pulls."};
    }
    auto found = arranged(model, args, wanted, result.notices);
    if (auto *clash = std::get_if<Clash>(&found))
        return std::move(*clash);
    if (!pulled.empty())
        if (auto clash = clamp_on(model, args, std::get<BeltPath>(found), pulled, *driven, wanted.run, result.notices))
            return std::move(*clash);
    auto its = link_settings(args);
    its.emplace("kind", json::Value{std::string("belt")});
    its.emplace("drivers", json::Value{json::Array{{driver->id}}});
    its.emplace("driven", json::Value{driven->id});
    auto tried = try_link(model, "add_link", {std::move(its)});
    if (auto *clash = std::get_if<Clash>(&tried))
        return std::move(*clash);
    auto &linked = std::get<Applied>(tried);
    linked.notices = std::move(result.notices);
    const auto id = linked.model.links.back()->id;
    return finished(std::move(linked), id, std::move(wanted.run));
}

std::variant<BeltPlan, Clash> edit_belt(const Model &before, const json::Value &args) {
    const auto id = text_in(args, "link");
    const auto was = find_link(before, id);
    if (!was)
        return missing("link", id);
    const auto its = joined(before, *was);
    if (!was->belt || !its)
        return Clash{"HackCAD does not know the pulleys of this link. Delete it, and make the belt drive again by clicking them."};
    Wanted wanted{.parent = its->parent, .ways = {}, .run = *was->belt, .stock = lengths(args)};
    for (const auto &wheel : wanted.run.wheels)
        wanted.ways.push_back(way_to(before, its->parent, wheel));
    read_run(args, wanted.run);
    if (!wanted.run.closed && wanted.run.clamp.empty())
        return Clash{"An open belt needs a part that holds its ends. Delete this belt drive, and make it again with a click on the part that it pulls."};
    auto settings = link_settings(args);
    settings.emplace("link", json::Value{id});
    auto tried = try_link(before, "edit_link", {std::move(settings)});
    if (auto *clash = std::get_if<Clash>(&tried))
        return std::move(*clash);
    auto &result = std::get<Applied>(tried);
    if (auto found = arranged(result.model, args, wanted, result.notices); auto *clash = std::get_if<Clash>(&found))
        return std::move(*clash);
    return finished(std::move(result), id, std::move(wanted.run));
}

template <std::variant<BeltPlan, Clash> (*WORK)(const Model &, const json::Value &)>
std::variant<Applied, Refusal> run(const Model &model, const json::Value &args) {
    auto plan = WORK(model, args);
    if (auto *clash = std::get_if<Clash>(&plan))
        return Refusal{std::move(clash->reason)};
    return std::get<BeltPlan>(std::move(plan)).made;
}

} // namespace

std::variant<BeltPlan, Clash> plan_belt(const Model &model, const std::string &type, const json::Value &args) {
    return type == "add_belt_drive" ? add_belt(model, args) : edit_belt(model, args);
}

std::optional<double> idler_move(const Model &model, const MotionLink &link) {
    const auto path = link.belt && link.belt->closed && link.belt->loop ? belt_path(model, link) : std::nullopt;
    return path ? features::belt::move_for(path->flat, path->flat.size() - 1, *link.belt->loop, FURTHEST) : std::nullopt;
}

std::string move_words(double move) {
    std::array<char, 32> text{};
    std::snprintf(text.data(), text.size(), "%.1f mm", std::abs(move));
    return std::string(text.data()) + (move < 0 ? " towards the motor" : " away from the motor");
}

std::vector<core::Command> belt_commands() {
    return {{"add_belt_drive", &run<&add_belt>, &core::always_needs_bodies}, {"edit_belt_drive", &run<&edit_belt>}};
}

} // namespace assembly
