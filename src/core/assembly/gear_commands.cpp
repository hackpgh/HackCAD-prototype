#include "core/assembly/gear_commands.h"

#include "core/assembly/gear_motors.h"
#include "core/assembly/gear_pairs.h"
#include "core/assembly/instances.h"
#include "core/assembly/lists.h"
#include "core/assembly/mate_commands.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/mate_picks.h"
#include "core/assembly/motion_links.h"
#include "core/attach/body.h"
#include "core/command_support.h"
#include "core/eval/model_gears.h"
#include "core/eval/plan.h"
#include "core/features/fits.h"
#include "core/kernel/measure.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using namespace core::command_support;
using core::Applied;
using core::Model;
using core::Refusal;
using features::gear::Choice;
using features::gear::Wish;
using kernel::Motion;
using kernel::Vec3;

constexpr double PARALLEL = 1e-6; ///< 1 less the cosine: a twelfth of a degree.
constexpr std::string_view PINION = "Pinion ", GEAR_NAME = "Gear ", TEETH = "T";

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 less(const Vec3 &a, const Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 along(const Vec3 &from, const Vec3 &way, double by) { return {from.x + way.x * by, from.y + way.y * by, from.z + way.z * by}; }
Vec3 axis_of(const Motion &frame) { return {frame.turn[2], frame.turn[5], frame.turn[8]}; }

/** The place on an axis of a frame that is nearest to the middle of what was picked: its origin is only somewhere on the line. */
Motion moved_to(Motion frame, const Vec3 &height_of) {
    frame.shift = along(frame.shift, axis_of(frame), dot(less(height_of, frame.shift), axis_of(frame)));
    return frame;
}

// --------------------------------------------------------------------------------------------------- where the gears stand

/** The shaft that a gear is pushed on, in mm. */
struct Shaft {
    double diameter = 0, flat = 0; ///< `flat` as it is measured, from the flat to the far side. 0: none.
    std::string body;              ///< For the press fit, whose overlap is meant.
};

/** One gear before it is there. */
struct Seat {
    Picked on;
    Motion stands; ///< In the sub-assembly.
    Shaft shaft;
};
struct Site {
    Seat pinion, gear;
    bool on_shafts = false;
    double distance = 0; ///< Between shafts.
    Vec3 middle;         ///< Of a picked face, where the pair goes when nobody says.
};

/** What was picked, measured on its body. */
std::optional<kernel::Size> size_of(const core::attach::Bodies &bodies, const Picked &pick) {
    const auto body = bodies(pick.end.name.feature);
    const auto kind = part_named(pick.end.on);
    if (!body || !kind)
        return std::nullopt;
    const auto found = body->find(*kind, pick.end.name);
    if (found.numbers.empty())
        return std::nullopt;
    const auto size = kernel::size_of(body->shape(), *kind, found.numbers.front());
    return size ? std::optional(*size) : std::nullopt;
}

/** Whether a line is the axis of a hole of this diameter, and not of something that stands out. */
bool is_hole(const kernel::Shape &shape, const Motion &axis, double diameter) {
    const auto bores = kernel::bores(shape);
    return bores && std::ranges::any_of(*bores, [&](const kernel::Bore &bore) {
               const auto off = less(bore.start, axis.shift);
               const double far_along = dot(off, axis_of(axis));
               return std::abs(bore.diameter - diameter) < 1e-3 && 1 - std::abs(dot(bore.direction, axis_of(axis))) < PARALLEL &&
                      std::max(0.0, dot(off, off) - far_along * far_along) < 1e-6;
           });
}

/** The body that a pick is on. */
std::string body_with(const Model &model, const Picked &pick) {
    const auto plan = eval::plan_of(model);
    for (const auto *body : bodies_of(plan, pick.source))
        if (std::ranges::any_of(body->steps, [&](const auto &step) { return step.id == pick.end.name.feature; }))
            return body->id;
    return pick.end.name.feature;
}

std::variant<Seat, Clash> on_shaft(const Model &model, const core::attach::Bodies &bodies, const std::string &parent, const json::Value &pick) {
    bool unsuited = false;
    auto read = picked(model, bodies, parent, solver::Type::revolute, pick, "shafts", unsuited);
    if (auto *clash = std::get_if<Clash>(&read))
        return std::move(*clash);
    Seat seat{.on = std::get<Picked>(std::move(read)), .stands = {}, .shaft = {}};
    const auto size = size_of(bodies, seat.on);
    if (unsuited || !size || (!size->radius && !size->centre))
        return Clash{"Pick the round side of a shaft, or the round edge at its end."};
    seat.stands = moved_to(seat.on.frame(), kernel::applied(seat.on.part(), size->at));
    const auto body = bodies(seat.on.end.name.feature);
    if (!size->radius || is_hole(body->shape(), motion_of(seat.on.end.frame), 2 * *size->radius))
        return seat;
    seat.shaft = {.diameter = 2 * *size->radius, .flat = 0, .body = body_with(model, seat.on)};
    const auto part = std::ranges::find_if(model.parts, [&](const auto &one) { return one->id == seat.on.source; });
    const auto stated = part == model.parts.end() ? std::nullopt : stated_by(model, **part, "shaft");
    if (stated && std::abs(*stated - seat.shaft.diameter) < 1e-3)
        if (const double off = stated_by(model, **part, "shaft_flat").value_or(0); off > 0)
            seat.shaft.flat = seat.shaft.diameter - off;
    return seat;
}

std::variant<Site, Clash> shafts(const Model &model, const std::string &parent, const json::Value &args) {
    const auto bodies = core::attach::bodies_of(model);
    const auto &picks = *args.member("shafts")->as<json::Array>();
    Site site{.pinion = {}, .gear = {}, .on_shafts = true, .distance = 0, .middle = {}};
    for (const auto &[seat, pick] : {std::pair(&site.pinion, &picks[0]), std::pair(&site.gear, &picks[1])}) {
        auto read = on_shaft(model, bodies, parent, *pick);
        if (auto *clash = std::get_if<Clash>(&read))
            return std::move(*clash);
        *seat = std::get<Seat>(std::move(read));
    }
    const auto way = axis_of(site.gear.stands);
    if (1 - std::abs(dot(way, axis_of(site.pinion.stands))) > PARALLEL)
        return Clash{"These two shafts are not parallel. Gears of this kind need shafts that are."};
    const auto apart = less(site.pinion.stands.shift, site.gear.stands.shift);
    const double higher = dot(apart, way);
    site.distance = std::sqrt(std::max(0.0, dot(apart, apart) - higher * higher));
    if (site.distance < 1e-3)
        return Clash{"Pick two shafts that are apart."};
    // Both gears go halfway between the middles of the shafts.
    site.pinion.stands.shift = along(site.pinion.stands.shift, way, -higher / 2);
    site.gear.stands.shift = along(site.gear.stands.shift, way, higher / 2);
    return site;
}

std::variant<Site, Clash> on_face(const Model &model, const std::string &parent, const json::Value &args) {
    const auto bodies = core::attach::bodies_of(model);
    bool unsuited = false;
    auto read = picked(model, bodies, parent, solver::Type::planar, *args.member("host"), "host", unsuited);
    if (auto *clash = std::get_if<Clash>(&read))
        return std::move(*clash);
    Site site;
    site.gear.on = std::get<Picked>(std::move(read));
    const auto size = size_of(bodies, site.gear.on);
    if (unsuited || !size || site.gear.on.end.sort != Sort::plane)
        return Clash{"Pick a flat face to put the gears on."};
    site.middle = kernel::applied(site.gear.on.part(), size->at);
    site.gear.stands = site.gear.on.frame();
    // The joints hold the part and not the face, so that the gears can stand anywhere on it.
    site.gear.on.end = End{.place = site.gear.on.end.place};
    site.pinion = site.gear;
    return site;
}

/** Sets the gears of a pair on a face: around its middle, or where the arguments want the large one. */
void spread(Site &site, const features::gear::Pair &pair, const json::Value &args) {
    const double degrees = args.member("direction") ? *args.member("direction")->as<double>() : 180;
    const double radians = degrees * std::numbers::pi / 180;
    const auto by = turned_by(site.gear.stands, {std::cos(radians) * pair.distance(), std::sin(radians) * pair.distance(), 0});
    const auto normal = axis_of(site.gear.stands);
    auto centre = along(site.middle, by, -0.5);
    if (const auto *at = args.member("at")) {
        const auto &all = *at->as<json::Array>();
        centre = {*all[0].as<double>(), *all[1].as<double>(), *all[2].as<double>()};
    }
    centre = along(centre, normal, dot(less(site.gear.stands.shift, centre), normal)); // onto the face
    site.gear.stands.shift = along(centre, normal, args.member("height") ? *args.member("height")->as<double>() : GEAR_LIFT);
    site.pinion.stands.shift = along(site.gear.stands.shift, by, 1);
}

// ---------------------------------------------------------------------------------------------------------- the wish

/** A list in the arguments that has another number of values than it needs. */
std::optional<Clash> short_list(const json::Value &args, const char *name, std::size_t count, std::string_view what) {
    const auto *list = args.member(name);
    if (!list || list->as<json::Array>()->size() == count)
        return std::nullopt;
    return Clash{"`args." + std::string(name) + "` needs " + std::string(what) + "."};
}

/** Takes over what the arguments say of the teeth; what they leave out is as it was, or as a new pair has it. */
GearPlan wished(const Model &model, const json::Value &args, const std::optional<features::gear::Pair> &was, bool printed, std::optional<double> distance) {
    const auto number = [&](const char *name, double otherwise) { return args.member(name) ? *args.member(name)->as<double>() : otherwise; };
    GearPlan plan{.choice = {}, .backlash = 0, .printed = printed, .distance = distance, .link = {}, .made = {model, {}}};
    Wish wish{.ratio = std::nullopt, .teeth = std::nullopt, .module = number("module", was ? was->module : 1), .angle = number("angle", was ? was->angle : 20),
              .backlash = 0, .distance = distance};
    if (args.member("backlash") || flag(args, "follow"))
        plan.printed = !args.member("backlash");
    wish.backlash = plan.printed ? eval::model_gears::printed_backlash(model, wish.module) : number("backlash", was ? was->backlash : 0);
    plan.backlash = wish.backlash;
    if (const auto *teeth = args.member("teeth")) {
        const auto &both = *teeth->as<json::Array>();
        wish.teeth = {static_cast<int>(*both[0].as<double>()), static_cast<int>(*both[1].as<double>())};
    } else if (args.member("ratio")) {
        wish.ratio = number("ratio", 3);
    } else if (was && distance && wish.module != was->module) {
        wish.ratio = was->ratio(); // between shafts, teeth of another size are others
    } else if (was) {
        wish.teeth = {was->pinion, was->gear};
    }
    plan.choice = features::gear::choose(wish);
    return plan;
}

std::string name_for(std::string_view what, int teeth) { return std::string(what) + std::to_string(teeth) + std::string(TEETH); }

/** The settings of the step of a gear. */
json::Object settings(const features::gear::Pair &pair, int teeth, bool printed) {
    json::Object all{{"module", json::Value{pair.module}}, {"teeth", json::Value{static_cast<double>(teeth)}}, {"angle", json::Value{pair.angle}}};
    if (!printed)
        all.emplace("backlash", json::Value{pair.backlash});
    return all;
}

// ------------------------------------------------------------------------------------------------------ making a pair

/** Makes the part of a gear, places it, and joins it to what it turns on; the ID of the joint. */
std::variant<std::string, Clash> make_gear(Model &model, const std::string &parent, const Seat &seat, std::string_view what, int teeth,
                                           const features::gear::Pair &pair, bool printed, double width) {
    auto params = settings(pair, teeth, printed);
    params.emplace("width", json::Value{width});
    if (seat.shaft.diameter > 0) {
        params.emplace("bore", json::Value{seat.shaft.diameter});
        if (seat.shaft.flat > 0)
            params.emplace("flat", json::Value{seat.shaft.flat});
        params.emplace("holds", json::Value{seat.shaft.body});
    }
    const auto number = next_number(model, eval::model_gears::GEAR);
    core::Feature step{.id = std::string(eval::model_gears::GEAR) + "-" + number,
                       .type = eval::model_gears::GEAR,
                       .name = core::project_commands::free_name(model, "Teeth"),
                       .params = std::move(params)};
    const std::string id = "part-" + next_number(model, "part");
    const auto name = core::project_commands::PartNames(model).take(name_for(what, teeth));
    model.parts.push_back(std::make_shared<const core::Part>(core::Part{id, name, {std::make_shared<const core::Feature>(std::move(step))}}));

    if (auto clash = insert(model, parent, {{"part", json::Value{id}}}, seat.stands))
        return std::move(*clash);

    Mate joint{.parent = parent, .type = solver::Type::revolute, .still = seat.on.end, .moving = End{.place = model.instances.back()->id}};
    const auto host = kernel::then(seat.on.in_body, seat.on.body);
    if (joint.still.sort == Sort::whole)
        joint.still.frame = at_of(kernel::then(seat.stands, back(host)));
    joint.offset = at_of(kernel::then(seat.stands, back(kernel::then(motion_of(joint.still.frame), host))));
    joint.id = "mate-" + next_number(model, "mate");
    model.mates.push_back(std::make_shared<const Mate>(joint));
    return joint.id;
}

/** Sets the gears of a pair to their distance and with their teeth in each other, and lets its link and its motor follow. */
std::optional<Clash> bring_together(Model &model, const std::string &id, std::optional<double> direction = {}) {
    const auto at = std::ranges::find_if(model.links, [&](const auto &one) { return one->id == id; });
    auto link = **at;
    const auto pair = pair_of(model, link);
    if (!pair)
        return Clash{"One of the gears is gone."};
    const auto motors = motors_of(model, *pair);
    if (!pair->fixed())
        put_pinion(model, *pair, teeth_of(model, *pair).distance(), direction.value_or(placed(model, *pair).direction));
    for (const auto &motor : motors)
        bring_motor(model, *pair, motor);
    mesh(model, *pair);
    take_stated(model, link);
    take_hold(model, link);
    if (auto clash = against(model, link))
        return clash;
    *at = std::make_shared<const MotionLink>(std::move(link));
    return std::nullopt;
}

/** A shaft that turns in a joint of its own makes the gear on it turn twice. */
std::optional<std::string> turns_already(const Model &model, const Seat &seat) {
    const auto body = seat.on.end.body();
    const auto joint = std::ranges::find_if(model.mates, [&](const auto &one) { return one->moving.body() == body && drive_freedom(one->type); });
    if (joint == model.mates.end())
        return std::nullopt;
    return find(model, body)->name + " turns in a joint of its own, and the gear turns on it. Delete the joint " + words(model, **joint) +
           ", or make it Fixed, so that only the gear turns.";
}

std::variant<GearPlan, Clash> add_gears(const Model &before, const json::Value &args) {
    if (auto clash = short_list(args, "teeth", 2, "the teeth of both gears"))
        return std::move(*clash);
    const auto parent = text_in(args, "into");
    if (!parent.empty() && !find_group(before, parent))
        return missing("into", parent);
    if (auto clash = short_list(args, "shafts", 2, "two shafts"))
        return std::move(*clash);
    if (auto clash = short_list(args, "at", 3, "x, y and z"))
        return std::move(*clash);
    if ((args.member("host") != nullptr) == (args.member("shafts") != nullptr))
        return Clash{"Gears stand on a flat face, `host`, or on two shafts, `shafts`."};
    auto read = args.member("shafts") ? shafts(before, parent, args) : on_face(before, parent, args);
    if (auto *clash = std::get_if<Clash>(&read))
        return std::move(*clash);
    auto site = std::get<Site>(std::move(read));
    auto plan = wished(before, args, std::nullopt, true, site.on_shafts ? std::optional(site.distance) : std::nullopt);
    if (!plan.choice.pair)
        return plan;
    const auto &pair = *plan.choice.pair;
    const double width = args.member("width") ? *args.member("width")->as<double>() : GEAR_WIDTH;
    if (site.on_shafts) {
        for (auto *seat : {&site.pinion, &site.gear}) // the middle of the gear on the middle of the shaft
            seat->stands.shift = along(seat->stands.shift, axis_of(seat->stands), -width / 2);
    } else {
        spread(site, pair, args);
    }
    auto &model = plan.made.model;
    MotionLink link{.kind = LinkKind::gears};
    auto made = make_gear(model, parent, site.pinion, PINION, pair.pinion, pair, plan.printed, width);
    if (auto *clash = std::get_if<Clash>(&made))
        return std::move(*clash);
    link.drivers.push_back(std::get<std::string>(made));
    made = make_gear(model, parent, site.gear, GEAR_NAME, pair.gear, pair, plan.printed, width);
    if (auto *clash = std::get_if<Clash>(&made))
        return std::move(*clash);
    link.driven = std::get<std::string>(made);
    link.id = plan.link = "link-" + next_number(model, "link");
    link.name = plan.made.name = free_name(before, args.member("name") ? text(args, "name") : std::string(said(LinkKind::gears)));
    model.links.push_back(std::make_shared<const MotionLink>(std::move(link)));
    if (auto clash = bring_together(model, plan.link))
        return std::move(*clash);
    if (site.on_shafts)
        for (const auto *seat : {&site.pinion, &site.gear})
            if (auto told = turns_already(before, *seat))
                plan.made.notices.push_back(std::move(*told));
    return plan;
}

// ---------------------------------------------------------------------------------------------------- changing a pair

/** Another pair in which one of these parts is a gear as well. */
std::shared_ptr<const MotionLink> also_in(const Model &model, const GearPair &pair) {
    for (const auto &link : model.links)
        if (const auto other = link->id == pair.link->id ? std::nullopt : pair_of(model, *link))
            for (const auto &mine : {pair.pinion.part, pair.gear.part})
                if (other->pinion.part == mine || other->gear.part == mine)
                    return link;
    return nullptr;
}

/** A name that says how many teeth there are says so of the new teeth. */
void renamed(std::string &name, int was, int now) {
    const auto end = " " + name_for("", was);
    const auto at = name.find(end);
    if (at != std::string::npos && (at + end.size() == name.size() || name[at + end.size()] == ' '))
        name.replace(at, end.size(), " " + name_for("", now));
}

void change_gear(Model &model, const GearAt &gear, const features::gear::Pair &pair, int was, int teeth, bool printed, const json::Value &args) {
    auto step = *gear.gear;
    step.params.erase("backlash");
    for (auto &[name, value] : settings(pair, teeth, printed))
        step.params.insert_or_assign(name, value);
    if (const auto *width = args.member("width"))
        step.params.insert_or_assign("width", *width);
    auto part = *gear.part;
    renamed(part.name, was, teeth);
    std::ranges::replace(part.features, gear.gear, std::make_shared<const core::Feature>(std::move(step)));
    std::ranges::replace(model.parts, gear.part, std::make_shared<const core::Part>(std::move(part)));
    for (auto &one : model.instances)
        if (one->id == gear.instance()) {
            auto instance = *one;
            renamed(instance.name, was, teeth);
            one = std::make_shared<const Instance>(std::move(instance));
        }
}

std::variant<GearPair, Clash> pair_named(const Model &model, const json::Value &args) {
    const auto &id = text(args, "link");
    const auto link = find_link(model, id);
    if (!link)
        return missing("link", id);
    if (auto pair = pair_of(model, *link))
        return std::move(*pair);
    return Clash{link->name + " is no pair of gears that HackCAD made."};
}

std::variant<GearPlan, Clash> edit_gears(const Model &before, const json::Value &args) {
    if (auto clash = short_list(args, "teeth", 2, "the teeth of both gears"))
        return std::move(*clash);
    const auto found = pair_named(before, args);
    if (const auto *clash = std::get_if<Clash>(&found))
        return *clash;
    const auto &pair = std::get<GearPair>(found);
    const auto was = teeth_of(before, pair);
    auto plan = wished(before, args, was, !pair.gear.gear->params.contains("backlash"),
                       pair.fixed() ? std::optional(placed(before, pair).distance) : std::nullopt);
    plan.link = pair.link->id;
    plan.made.name = pair.link->name;
    if (!plan.choice.pair)
        return plan;
    if (const auto other = also_in(before, pair))
        return Clash{"A gear of " + pair.link->name + " also runs in " + other->name + ", which would no longer fit. Delete that pair first, or make this one new."};
    const auto &now = *plan.choice.pair;
    for (const auto &[gear, teeth] : {std::pair(&pair.pinion, now.small_one()), std::pair(&pair.gear, now.large_one())})
        if (auto wrong = too_thin(before, teeth, number_in(*gear->gear, "bore")))
            return Clash{std::move(*wrong)};
    change_gear(plan.made.model, pair.pinion, now, was.pinion, now.pinion, plan.printed, args);
    change_gear(plan.made.model, pair.gear, now, was.gear, now.gear, plan.printed, args);
    if (auto clash = bring_together(plan.made.model, plan.link))
        return std::move(*clash);
    return plan;
}

/** Why there is no pair, with what would fit. */
std::string refusal(const Choice &choice) {
    auto reason = choice.problem;
    for (std::size_t i = 0; i < choice.offers.size(); ++i) {
        const auto &one = choice.offers[i];
        reason += i == 0 ? " These fit: " : i + 1 == choice.offers.size() ? " or " : ", ";
        reason += features::gear::ratio_text(one.ratio()) + " with " + std::to_string(one.pinion) + " and " + std::to_string(one.gear) + " teeth of module " +
                  features::number_text(one.module);
    }
    return choice.offers.empty() ? reason : reason + ".";
}

template <std::variant<GearPlan, Clash> (*PLAN)(const Model &, const json::Value &)> Outcome run(const Model &before, const json::Value &args) {
    auto planned = PLAN(before, args);
    if (auto *clash = std::get_if<Clash>(&planned))
        return Refusal{std::move(clash->reason)};
    auto &plan = std::get<GearPlan>(planned);
    if (!plan.choice.pair)
        return Refusal{refusal(plan.choice)};
    return std::move(plan.made);
}

/** Moves the pinion round the large gear, at the same distance (R-MOT-003 C9). */
Outcome move_gear(const Model &before, const json::Value &args) {
    const auto found = pair_named(before, args);
    if (const auto *clash = std::get_if<Clash>(&found))
        return Refusal{clash->reason};
    const auto &pair = std::get<GearPair>(found);
    if (pair.fixed())
        return Refusal{"These gears stand on shafts. Move the shafts instead."};
    Applied result{before, pair.link->name};
    if (auto clash = bring_together(result.model, pair.link->id, *args.member("direction")->as<double>()))
        return Refusal{std::move(clash->reason)};
    return result;
}

} // namespace

std::variant<GearPlan, Clash> plan_gears(const Model &model, const std::string &type, const json::Value &args) {
    return type == "add_gear_pair" ? add_gears(model, args) : edit_gears(model, args);
}

std::variant<GearPlan, Clash> plan_teeth(const Model &model, const json::Value &args) {
    if (auto clash = short_list(args, "teeth", 2, "the teeth of both gears"))
        return std::move(*clash);
    return wished(model, args, std::nullopt, true, std::nullopt);
}

std::vector<core::Command> gear_commands() {
    return {{"add_gear_pair", &run<&add_gears>, &core::always_needs_bodies},
            {"edit_gear_pair", &run<&edit_gears>},
            {"move_gear", &move_gear},
            {"drive_gear", &drive_gear, &core::always_needs_bodies}};
}

} // namespace assembly
