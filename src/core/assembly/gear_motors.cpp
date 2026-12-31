#include "core/assembly/gear_motors.h"

#include "core/assembly/instances.h"
#include "core/assembly/link_commands.h"
#include "core/assembly/lists.h"
#include "core/assembly/mate_picks.h"
#include "core/assembly/motion_links.h"
#include "core/assembly/placed_parts.h"
#include "core/attach/body.h"
#include "core/command_support.h"
#include "core/eval/key.h"
#include "core/eval/model_gears.h"
#include "core/eval/plan.h"
#include "core/eval/model_library.h"
#include "core/features/fits.h"
#include "core/features/gear_teeth.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"
#include "core/kernel/motion.h"
#include "core/kernel/thread.h"
#include "core/library/build.h"

#include <algorithm>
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
using kernel::Motion;
using kernel::Vec3;

/** A motor on the side of its gear leaves this much room, in mm, above it. */
constexpr double ROOM = 0.5;
/** Lengths that differ by less, in mm, are the same here. */
constexpr double SAME = 0.01;
/** Room, in mm, that is left between the long holes, so that a wall is between them. */
constexpr double WALL = 1;

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 plus(const Vec3 &a, const Vec3 &b, double by) { return {a.x + b.x * by, a.y + b.y * by, a.z + b.z * by}; }
Vec3 cross(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3 column(const Motion &at, std::size_t which) { return {at.turn[which], at.turn[3 + which], at.turn[6 + which]}; }

/** What stands at `origin` with these axes; `x` is made square to `z` first. */
Motion frame_of(const Vec3 &origin, Vec3 x, const Vec3 &z) {
    x = plus(x, z, -dot(x, z));
    const double length = std::sqrt(dot(x, x));
    x = {x.x / length, x.y / length, x.z / length};
    const auto y = cross(z, x);
    Motion at;
    at.turn = {x.x, y.x, z.x, x.y, y.y, z.y, x.z, y.z, z.z};
    at.shift = origin;
    return at;
}

std::shared_ptr<const core::Part> part_with(const Model &model, const std::string &id) {
    const auto at = std::ranges::find_if(model.parts, [&](const auto &one) { return one->id == id; });
    return at == model.parts.end() ? nullptr : *at;
}

const GearAt &gear_of(const GearPair &pair, bool pinion) { return pinion ? pair.pinion : pair.gear; }

/** Where a motor stands in the sub-assembly: on the axis of its gear, its long holes pointing at the other gear. */
Motion motor_place(const Model &model, const GearPair &pair, const GearMotor &motor) {
    const auto gear = gear_at(model, gear_of(pair, motor.on_pinion)), other = gear_at(model, gear_of(pair, !motor.on_pinion));
    const auto axis = column(gear, 2);
    const auto z = Vec3{axis.x * motor.way, axis.y * motor.way, axis.z * motor.way};
    const auto line = frame_of(plus(gear.shift, axis, motor.height), plus(other.shift, gear.shift, -1), z);
    return kernel::then(kernel::turned({{0, 0, 0}, {0, 0, 1}}, -motor.slot), line);
}

/** The holes for the motor that a joint holds, in the part that carries it. */
std::shared_ptr<const core::Feature> mount_of(const core::Part &part, const std::string &mate) {
    for (const auto &feature : part.features)
        if (feature->type == eval::model_gears::MOUNT)
            if (const auto joint = feature->params.find("joint"); joint != feature->params.end() && joint->second.as<std::string>() &&
                                                                 *joint->second.as<std::string>() == mate)
                return feature;
    return nullptr;
}

std::shared_ptr<const core::Part> host_part(const Model &model, const Mate &joint) {
    const auto there = reached(model, joint.parent, joint.still.place);
    return there ? part_with(model, there->instance->source) : nullptr;
}

// ------------------------------------------------------------------------------------------------------------- the motor

/** A motor as its library part states it. Lengths in mm. */
struct Known {
    std::string part, body, name;
    double shaft = 0, flat = 0, length = 0, boss = 0; ///< `flat` is how much of the shaft it takes away.
    std::vector<library::PlacedCut> holes;
};

std::variant<Known, Clash> known(const Model &model, const std::string &instance) {
    Known motor;
    motor.part = find(model, instance)->source;
    const auto part = part_with(model, motor.part);
    motor.name = part->name;
    const auto stated = [&](const char *name) { return stated_by(model, *part, name).value_or(0); };
    motor.shaft = stated("shaft");
    motor.flat = stated("shaft_flat");
    motor.length = stated("shaft_length");
    motor.boss = stated("boss");
    if (motor.shaft <= 0 || motor.length <= 0)
        return Clash{motor.name + " does not say how thick and how long its shaft is. Take a motor of the library that does, such as a stepper motor."};
    const auto plan = eval::plan_of(model);
    const auto bodies = bodies_of(plan, motor.part);
    if (bodies.empty() || bodies.front()->steps.empty() || bodies.front()->steps.front().type != "library_part")
        return Clash{motor.name + " is no motor of the library."};
    const auto &step = bodies.front()->steps.front();
    motor.body = bodies.front()->id;
    const auto its = eval::model_library::part_of(step);
    if (!its)
        return Clash{its.failure().reason};
    auto cuts = library::cuts_of(*its, step.references.at("size"), eval::model_library::settings_of(step), {});
    if (auto *refusal = std::get_if<Refusal>(&cuts))
        return Clash{std::move(refusal->reason)};
    motor.holes = std::get<std::vector<library::PlacedCut>>(std::move(cuts));
    return motor;
}

/** Whether two of the holes would run into each other when they are drawn out along the x axis, or the y axis, of the motor. */
bool run_together(const std::vector<library::PlacedCut> &holes, double movement, bool along_y) {
    for (std::size_t i = 0; i < holes.size(); ++i)
        for (std::size_t k = 0; k < i; ++k) {
            double dx = std::abs(holes[i].at.x - holes[k].at.x), dy = std::abs(holes[i].at.y - holes[k].at.y);
            if (along_y)
                std::swap(dx, dy);
            if (std::hypot(std::max(0.0, dx - 2 * movement), dy) < (holes[i].diameter + holes[k].diameter) / 2 + WALL)
                return true;
        }
    return false;
}

// ------------------------------------------------------------------------------------------------------ what carries it

/** The body below a gear, and how far under the origin of the gear it ends. */
struct Below {
    std::string body, name;
    double start = 0, end = 0;
};

/** Looks straight down from around the axis of a gear, where the motor will sit. */
std::variant<Below, Clash> below(const Model &model, const GearAt &gear, const Motion &host, double around) {
    const auto there = reached(model, gear.joint->parent, gear.joint->still.place);
    const auto &name = there->instance->name;
    const auto plan = eval::plan_of(model);
    const auto bodies = core::attach::bodies_of(model);
    const auto from = kernel::then(gear_at(model, gear), back(host));
    std::optional<Below> found;
    for (const auto *body : bodies_of(plan, there->instance->source)) {
        const auto shape = bodies(body->id);
        if (!shape)
            continue;
        for (int i = 0; i < 8; ++i) {
            const double angle = i * std::numbers::pi / 4;
            const auto start = kernel::applied(from, {around * std::cos(angle), around * std::sin(angle), 1e-3});
            const auto crossed = kernel::crossings(shape->shape(), start, kernel::turned_by(from, {0, 0, -1}));
            if (!crossed || crossed->size() < 2)
                continue;
            const Below here{.body = body->id, .name = name, .start = (*crossed)[0] - 1e-3, .end = (*crossed)[1] - 1e-3};
            if (found && (found->body != here.body || std::abs(found->end - here.end) > SAME))
                return Clash{"The far side of " + name + " is not flat below the gear, so the motor cannot sit there. Put it on the side of the gear, or turn the gears."};
            found = here;
        }
        if (found && (body->steps.front().type == "library_part" || body->steps.front().type == "board_component"))
            return Clash{name + " is a bought part, and the motor needs holes in it. Put the motor on the side of the gear, or the gears on a part of your own."};
    }
    if (!found)
        return Clash{"There is nothing of " + name + " below this gear that a motor could hold on to. Turn the gears so that it is above the part."};
    return *found;
}

/** The other bodies that a motor takes room from, by what people read. */
std::vector<std::string> in_the_way(const Model &model, const std::string &motor, const std::string &gear) {
    std::vector<std::string> names;
    const auto all = placed_parts(model, [] { return false; });
    const auto is = [](const PlacedBody &one, const std::string &instance) { return one.path == instance || one.path.ends_with("/" + instance); };
    for (const auto &one : all->bodies) {
        if (!is(one, motor) || !one.solid)
            continue;
        for (const auto &other : all->bodies) {
            if (is(other, motor) || is(other, gear) || !other.solid || !share(one.box, other.box, 0))
                continue;
            const auto first = kernel::placed(one.solid->shape, one.at), second = kernel::placed(other.solid->shape, other.at);
            const auto common = first && second ? kernel::combine(kernel::Boolean::intersect, first->shape, second->shape) : kernel::Result<kernel::Shape>(kernel::Failure{.error = kernel::Error::empty_result, .reason = {}});
            const auto measured = common ? kernel::measure(*common) : kernel::Result<kernel::Measures>(common.failure());
            if (measured && measured->volume > SAME && std::ranges::find(names, other.name) == names.end())
                names.push_back(other.name);
        }
    }
    return names;
}

// ------------------------------------------------------------------------------------------------------------ the command

/** Takes a feature with other settings into the part that has it. */
void take(Model &model, const core::Part &part, const std::shared_ptr<const core::Feature> &was, core::Feature now) {
    auto changed = part;
    std::ranges::replace(changed.features, was, std::make_shared<const core::Feature>(std::move(now)));
    for (auto &one : model.parts)
        if (one->id == part.id) {
            one = std::make_shared<const core::Part>(std::move(changed));
            return;
        }
}

/** Cuts the holes for a motor into the part that carries it. */
void cut_holes(Model &model, const GearAt &gear, const Known &known, const GearMotor &motor, const Below &host, const Motion &at, double movement) {
    const auto part = host_part(model, *gear.joint);
    const auto number = next_number(model, eval::model_gears::MOUNT);
    const auto plan = eval::plan_of(model);
    core::Feature step{.id = std::string(eval::model_gears::MOUNT) + "-" + number,
                       .type = eval::model_gears::MOUNT,
                       .name = core::project_commands::free_name(model, "Holes for " + known.name),
                       .params = {{"of", json::Value{eval::body_in(plan, known.body)->steps.front().id}},
                                  {"body", json::Value{host.body}},
                                  {"joint", json::Value{motor.mate}},
                                  {"at", numbers(at_of(kernel::then(at, back(host_at(model, *gear.joint)))))},
                                  {"slot", json::Value{motor.slot}},
                                  {"depth", json::Value{host.end - host.start}},
                                  {"movement", json::Value{movement}}}};
    auto changed = *part;
    changed.features.push_back(std::make_shared<const core::Feature>(std::move(step)));
    std::ranges::replace(model.parts, part, std::make_shared<const core::Part>(std::move(changed)));
}

/** The bore of a gear for the shaft of a motor, which goes over the one that it has. */
void bore_for(Model &model, const GearAt &gear, const Known &motor) {
    auto step = *gear.gear;
    step.params.insert_or_assign("bore", json::Value{motor.shaft});
    step.params.erase("flat");
    if (motor.flat > 0)
        step.params.insert_or_assign("flat", json::Value{motor.shaft - motor.flat});
    step.params.insert_or_assign("holds", json::Value{motor.body});
    take(model, *gear.part, gear.gear, std::move(step));
}

std::string mm(double length) {
    return features::number_text(std::round(length * 100) / 100) + " mm";
}

std::string listed(const std::vector<std::string> &names) {
    std::string all;
    for (std::size_t i = 0; i < names.size(); ++i)
        all += (i == 0 ? "" : i + 1 == names.size() ? " and " : ", ") + names[i];
    return all;
}

/** How high the seat of a motor is on the side of its gear: above the gear, and no part of its shaft below it. */
double above(const Known &motor, double width) { return std::max(width + motor.boss + ROOM, motor.length); }

std::variant<Applied, Clash> driven(const Model &before, const json::Value &args) {
    const auto &id = text(args, "mate");
    const auto pair = pair_at(before, id);
    if (!find_mate(before, id))
        return missing("mate", id);
    if (!pair)
        return Clash{"This joint turns no gear of a pair that HackCAD made."};
    GearMotor motor;
    motor.on_pinion = pair->pinion.joint->id == id;
    const auto &gear = gear_of(*pair, motor.on_pinion);
    if (gear.on_shaft())
        return Clash{"This gear is on a shaft already. Give the joint of the gear a motor under Links instead."};
    for (const auto &one : motors_of(before, *pair))
        if (one.on_pinion == motor.on_pinion)
            return Clash{"This gear has a motor already: " + name_at(before, find_mate(before, one.mate)->moving.place) + ". Delete it and its holes first."};
    const double movement = args.member("movement") ? *args.member("movement")->as<double>() : MOTOR_MOVEMENT;

    Applied result{before, gear.part->name};
    auto &model = result.model;
    const auto &given = *args.member("motor");
    json::Object file{{"file", *given.member("file")}};
    if (const auto *size = given.member("size"))
        file.emplace("size", *size);
    if (auto clash = insert(model, gear.joint->parent, {{"library", json::Value{std::move(file)}}}, {}))
        return std::move(*clash);
    const auto instance = model.instances.back()->id;
    auto read = known(model, instance);
    if (auto *clash = std::get_if<Clash>(&read))
        return std::move(*clash);
    const auto &its = std::get<Known>(read);
    if (auto wrong = too_thin(model, eval::model_gears::teeth_of(model, *gear.gear), its.shaft))
        return Clash{std::move(*wrong)};
    const double width = number_in(*gear.gear, "width");
    std::optional<Below> host;
    if (text_in(args, "side") == "gear") {
        motor.way = 1;
        motor.height = above(its, width);
        result.notices.push_back("The motor is on the side of the gear, where nothing holds it yet: it needs a holder of its own.");
    } else {
        auto found = below(before, gear, host_at(before, *gear.joint), its.holes.empty() ? its.shaft : its.holes.front().diameter / 2 + movement + WALL);
        if (auto *clash = std::get_if<Clash>(&found))
            return std::move(*clash);
        host = std::get<Below>(std::move(found));
        motor.height = -host->end;
        const double inside = its.length - host->end;
        if (inside < width / 2 - 1e-6)
            return Clash{"The shaft of " + its.name + " is " + mm(width / 2 - inside) + " too short: " + host->name + " is " + mm(host->end - host->start) +
                         " thick here, and the shaft has to reach half of the gear, which is " + mm(width) +
                         " wide. Take a motor with a longer shaft, make the part thinner there, or put the motor on the side of the gear."};
        motor.slot = run_together(its.holes, movement, false) && !run_together(its.holes, movement, true) ? 90 : 0;
    }

    const auto at = motor_place(model, *pair, motor);
    put_body(model, instance, at);
    Mate joint{.id = "mate-" + next_number(model, "mate"), .parent = gear.joint->parent, .type = solver::Type::fastened,
               .still = End{.place = gear.joint->still.place}, .moving = End{.place = instance}};
    joint.still.frame = at_of(kernel::then(at, back(host_at(model, *gear.joint))));
    motor.mate = joint.id;
    model.mates.push_back(std::make_shared<const Mate>(std::move(joint)));
    if (host)
        cut_holes(model, gear, its, motor, *host, at, movement);
    bore_for(model, gear, its);

    if (const auto met = in_the_way(model, instance, gear.instance()); !met.empty())
        return Clash{its.name + " would run into " + listed(met) + ". " +
                     (host ? "Put it on the side of the gear, or turn the gears first." : "Put it on the other side, or turn the gears first.")};
    if (!driven_by(model, id)) {
        const auto commands = link_commands();
        const auto drive = std::ranges::find_if(commands, [](const auto &one) { return std::string_view(one.name) == "add_drive"; });
        auto done = drive->apply(model, json::Value{json::Object{{"mate", json::Value{id}}}});
        if (auto *refused = std::get_if<Refusal>(&done))
            return Clash{std::move(refused->reason)};
        model = std::get<Applied>(std::move(done)).model;
    } else {
        result.notices.push_back("These gears are driven already, so the drive stays as it is.");
    }
    return result;
}

} // namespace

double number_in(const core::Feature &feature, std::string_view name) {
    const auto found = feature.params.find(name);
    const auto *number = found == feature.params.end() ? nullptr : found->second.as<double>();
    return number ? *number : 0;
}

std::optional<std::string> too_thin(const Model &model, const features::gear::Teeth &teeth, double shaft) {
    if (shaft <= 0)
        return std::nullopt;
    const double wall = features::gear::root_radius(teeth) - shaft / 2, line = features::gear::line_width(nozzle_of(model));
    if (wall >= 2 * line)
        return std::nullopt;
    return "A shaft of " + mm(shaft) + " leaves no wall inside " + std::to_string(teeth.count) + " teeth of module " + features::number_text(teeth.module) +
           " that this printer can make: it needs " + mm(2 * line) + ". Take more or larger teeth.";
}

std::vector<GearMotor> motors_of(const Model &model, const GearPair &pair) {
    std::vector<GearMotor> all;
    for (const bool pinion : {true, false}) {
        const auto &gear = gear_of(pair, pinion);
        const auto at = gear_at(model, gear);
        const auto host = host_part(model, *gear.joint);
        for (const auto &mate : model.mates) {
            if (mate->type != solver::Type::fastened || mate->parent != gear.joint->parent || mate->still.body() != gear.joint->still.body() ||
                mate->moving.place != mate->moving.body())
                continue;
            const auto body = find(model, mate->moving.place);
            const auto part = body ? part_with(model, body->source) : nullptr;
            const auto from = body ? kernel::then(motion_of(body->at), back(at)) : Motion{};
            if (!part || std::hypot(from.shift.x, from.shift.y) > SAME || 1 - std::abs(from.turn[8]) > 1e-6 || !stated_by(model, *part, "shaft"))
                continue;
            const auto holes = host ? mount_of(*host, mate->id) : nullptr;
            all.push_back({.on_pinion = pinion, .mate = mate->id, .height = from.shift.z, .way = from.turn[8] < 0 ? -1.0 : 1.0,
                           .slot = holes ? number_in(*holes, "slot") : 0});
        }
    }
    return all;
}

void bring_motor(Model &model, const GearPair &pair, const GearMotor &motor) {
    const auto at = motor_place(model, pair, motor);
    auto joint = *find_mate(model, motor.mate);
    const auto in_host = at_of(kernel::then(at, back(host_at(model, joint))));
    joint.still.frame = in_host;
    joint.moving = End{.place = joint.moving.place};
    joint.offset = at_of({});
    put_body(model, joint.moving.place, at);
    if (const auto host = host_part(model, joint))
        if (const auto holes = mount_of(*host, motor.mate)) {
            auto step = *holes;
            step.params.insert_or_assign("at", numbers(in_host));
            take(model, *host, holes, std::move(step));
        }
    keep(model, std::move(joint));
}

std::variant<Applied, Refusal> drive_gear(const Model &before, const json::Value &args) {
    auto done = driven(before, args);
    if (auto *clash = std::get_if<Clash>(&done))
        return Refusal{std::move(clash->reason)};
    return std::get<Applied>(std::move(done));
}

} // namespace assembly
