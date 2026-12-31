#include "core/assembly/rail_end.h"

#include "core/assembly/gear_pairs.h"
#include "core/assembly/instances.h"
#include "core/assembly/lists.h"
#include "core/assembly/mate_commands.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/mate_picks.h"
#include "core/assembly/mates.h"
#include "core/assembly/scene.h"
#include "core/assembly/shelf_parts.h"
#include "core/command_support.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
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

/** Room, in mm, between a motor and the pulley on its shaft. */
constexpr double ROOM = 0.5;
/** Faces and points that are nearer than this, in mm, are at the same place. */
constexpr double SAME = 1e-3;
/** An idler that leans by more against the shaft does not count; the cosine of 10 degrees. */
constexpr double UPRIGHT = 0.985;

/** The first guess goes to whole millimetres, outwards. */
double whole(double length) { return std::ceil(length - 1e-6); }

/** A place where it is put, with everything that the plan has to say. */
struct Snapped {
    Applied made;
    RailEnd end;
    bool back = true;
    double out = 0, beside = 0;
    std::string pulley = {}; ///< The instance; empty without one.
};

/** The joints that hold on to a motor. */
struct Held {
    std::vector<std::string> own; ///< To the end of a rail; the new one takes their place.
    std::vector<std::string> goes_along; ///< The bodies on its shaft.
    std::string by;               ///< Something else that it is fixed to.
};
Held held(const Model &model, const std::string &parent, const std::string &body) {
    Held all;
    for (const auto &mate : model.mates) {
        if (mate->parent != parent || (mate->still.body() != body && mate->moving.body() != body))
            continue;
        const auto &other = mate->still.body() == body ? mate->moving : mate->still;
        if (mate->type == solver::Type::revolute)
            all.goes_along.push_back(other.body());
        else if (!rail_ends(model, parent, other.place).empty())
            all.own.push_back(mate->id);
        else
            all.by = other.place;
    }
    return all;
}

/** How far the rail and the wheels on it reach to a side. */
struct Reach {
    Box rail;
    double wheels = 0; ///< From the middle of the rail; 0 without wheels.
};
std::optional<Reach> reach(const Model &model, const core::attach::Bodies &bodies, const std::string &parent, const std::string &rail, const Motion &into, double side) {
    const auto box = box_in(model, bodies, parent, rail, into);
    if (!box)
        return std::nullopt;
    Reach all{.rail = *box};
    for (const auto &one : model.instances) {
        const auto way = way_to(model, parent, one->id);
        const auto part = way.empty() || way == rail ? std::nullopt : shelf_part_at(model, parent, way);
        if (!part || !part->tagged("wheel"))
            continue;
        const auto its = box_in(model, bodies, parent, way, into);
        // A wheel rolls on the rail when it is beside it, wherever along it that is.
        const auto beside = [](double low, double high, double from, double to, double most) { return low < to + most && high > from - most; };
        if (!its || !beside(its->low.x, its->high.x, box->low.x, box->high.x, 0) || !beside(its->low.y, its->high.y, box->low.y, box->high.y, its->high.x - its->low.x) ||
            !beside(its->low.z, its->high.z, box->low.z, box->high.z, its->high.x - its->low.x))
            continue;
        all.wheels = std::max(all.wheels, side > 0 ? its->high.y : -its->low.y);
    }
    return all;
}

/** How high the belt of the idler beside a motor runs, in the frame of the rail's end; nothing without an idler. */
std::optional<double> idler_level(const Model &model, const std::string &parent, const Motion &into, double beside) {
    std::optional<double> level;
    double best = std::numeric_limits<double>::infinity();
    for (const auto &one : model.instances) {
        const auto way = way_to(model, parent, one->id);
        const auto part = way.empty() ? std::nullopt : shelf_part_at(model, parent, way);
        const auto belt = part && part->part.id.find("idler") != std::string::npos ? part->connector("belt") : std::nullopt;
        if (!belt)
            continue;
        const auto at = kernel::then(kernel::then(*belt, *stands_in(model, parent, way)), into);
        if (std::abs(column(at, 2).z) < UPRIGHT || std::abs(at.shift.y - beside) >= best)
            continue;
        best = std::abs(at.shift.y - beside);
        level = at.shift.z;
    }
    return level;
}

std::optional<double> number(const json::Value &args, const char *name) {
    const auto *given = args.member(name);
    return given ? std::optional(*given->as<double>()) : std::nullopt;
}

std::variant<RailEnd, Clash> chosen_end(const Model &model, const std::string &parent, const std::string &rail, const json::Value &args) {
    if (!stands_in(model, parent, rail))
        return missing("rail", rail);
    const auto ends = rail_ends(model, parent, rail);
    if (ends.empty())
        return Clash{name_at(model, rail) + " is no rail or extrusion of the library, so it has no end that a motor snaps to."};
    if (const auto name = text_in(args, "end"); !name.empty())
        return *std::ranges::find(ends, name, &RailEnd::name);
    const auto at = core::attach::vector_from(args.member("at"));
    if (!at)
        return ends.front();
    return *std::ranges::min_element(ends, {}, [&](const RailEnd &one) {
        const auto way = add(*at, one.frame.shift, -1);
        return dot(way, way);
    });
}

std::variant<Snapped, Clash> snapped(const Model &before, const json::Value &args) {
    const auto parent = text_in(args, "into"), motor = text_in(args, "motor"), rail = text_in(args, "rail");
    const auto part = shelf_part_at(before, parent, motor);
    if (!stands_in(before, parent, motor))
        return missing("motor", motor);
    const double shaft = part ? part->value("shaft_length") : 0;
    const auto seat = part ? part->connector("seat") : std::nullopt;
    if (!seat || shaft <= 0)
        return Clash{name_at(before, motor) + " is no motor of the library with a shaft, so it does not snap to a rail."};
    auto end = chosen_end(before, parent, rail, args);
    if (auto *clash = std::get_if<Clash>(&end))
        return std::move(*clash);
    Snapped result{.made = {before, {}}, .end = std::get<RailEnd>(std::move(end)), .back = text_in(args, "side") != "front"};
    auto &model = result.made.model;
    auto &notices = result.made.notices;
    const auto body = motor.substr(0, motor.find('/'));
    const auto holds = held(model, parent, body);
    if (!holds.by.empty())
        return Clash{name_at(model, motor) + " is joined to " + name_at(model, holds.by) + " already. Delete that joint first, then drag the motor to the end of the rail."};
    std::erase_if(model.mates, [&](const auto &mate) { return std::ranges::find(holds.own, mate->id) != holds.own.end(); });

    const auto bodies = core::attach::bodies_of(before);
    const auto into = back(result.end.frame);
    const double side = result.back ? 1 : -1;
    const auto room = reach(model, bodies, parent, rail, into, side);
    // The motor in its own axes, with its shaft along z.
    const Motion up = kernel::turned({{0, 0, 0}, {1, 0, 0}}, 180);
    const auto its = box_in(model, bodies, parent, motor, kernel::then(back(kernel::then(*seat, *stands_in(model, parent, motor))), up));
    if (!room || !its)
        return Clash{"The rail or the motor has no shape yet."};

    const auto *pulley = args.member("pulley");
    if (pulley && !holds.goes_along.empty()) {
        notices.push_back("There is a pulley on the shaft of " + name_at(model, motor) + " already, so none was added.");
        pulley = nullptr;
    }
    std::string on_shaft;
    std::optional<Motion> belt;
    double wide = std::max({its->high.x, its->high.y, -its->low.x, -its->low.y});
    if (pulley) {
        if (auto clash = insert(model, parent, shelf_source(*pulley), {}))
            return std::move(*clash);
        on_shaft = model.instances.back()->id;
        const auto shelf = shelf_part_at(model, parent, on_shaft);
        belt = shelf ? shelf->connector("belt") : std::nullopt;
        if (!belt)
            return Clash{"This part is no pulley for a belt."};
        if (const auto box = box_in(model, core::attach::bodies_of(model), parent, on_shaft))
            wide = std::max({wide, box->high.x, box->high.y});
    }

    const double across = side > 0 ? room->rail.high.y : -room->rail.low.y, reaches = std::max(across, room->wheels);
    result.out = number(args, "out").value_or(std::max(SNAP_OUT, whole(wide + SNAP_CLEAR)));
    result.beside = number(args, "beside").value_or(std::max(SNAP_BESIDE, whole(reaches + wide + SNAP_CLEAR)));
    if (result.beside < reaches + wide + SNAP_CLEAR - SAME && result.out < wide + SNAP_CLEAR - SAME)
        notices.push_back("The motor is less than 2 mm from " + std::string(result.beside < across + wide + SNAP_CLEAR - SAME ? "the rail" : "where the wheels on the rail pass") +
                          ". Take a larger offset.");

    double foot = room->rail.low.z;
    double height = part->value("boss") + ROOM;
    const auto level = belt ? idler_level(model, parent, into, side * result.beside) : std::nullopt;
    if (level) {
        height = std::clamp(*level - foot - belt->shift.z, height, std::max(height, shaft - belt->shift.z));
        const double needed = *level - height - belt->shift.z;
        if (std::abs(needed - foot) > SAME)
            notices.push_back("The motor stands " + mm(std::abs(needed - foot)) + (needed > foot ? " higher" : " lower") +
                              " than the underside of the rail, so that the belt is level with the idler.");
        foot = needed;
    }

    const auto was = *stands_in(model, parent, body);
    const Motion place = kernel::then(up, kernel::shifted({result.end.out * result.out, side * result.beside, foot}));
    const auto stands = kernel::then(place, result.end.frame);
    // The place may be inside of the body that moves.
    const auto now = kernel::then(back(kernel::then(kernel::then(*seat, *stands_in(model, parent, motor)), back(was))), stands);
    put_body(model, body, now);
    for (const auto &one : holds.goes_along)
        put_body(model, one, kernel::then(kernel::then(*stands_in(model, parent, one), back(was)), now));

    auto face = end_face(model, bodies, parent, rail, result.end);
    if (!face)
        return Clash{"HackCAD does not find the end face of " + name_at(model, rail) + "."};
    Mate joint{.id = "mate-" + core::command_support::next_number(model, "mate"), .parent = parent, .type = solver::Type::fastened, .still = std::move(*face),
               .moving = End{.place = motor}};
    const auto ending = kernel::then(motion_of(joint.still.frame), *stands_in(model, parent, rail));
    joint.offset = at_of(kernel::then(*stands_in(model, parent, motor), back(ending)));
    model.mates.push_back(std::make_shared<const Mate>(std::move(joint)));

    if (pulley) {
        // Its axis is the shaft, which looks along z of the end.
        const auto at = kernel::then(kernel::shifted({result.end.out * result.out, side * result.beside, foot + height}), result.end.frame);
        put_body(model, on_shaft, at);
        Mate turns{.id = "mate-" + core::command_support::next_number(model, "mate"), .parent = parent, .type = solver::Type::revolute, .still = End{.place = motor},
                   .moving = End{.place = on_shaft}};
        turns.still.frame = at_of(kernel::then(at, back(*stands_in(model, parent, motor))));
        model.mates.push_back(std::make_shared<const Mate>(std::move(turns)));
        result.pulley = on_shaft;
    }
    if (auto clash = solve(model, parent))
        return std::move(*clash);
    result.made.name = name_at(model, motor);
    return result;
}

} // namespace

std::vector<RailEnd> rail_ends(const Model &model, const std::string &parent, const std::string &place) {
    const auto part = shelf_part_at(model, parent, place);
    const auto stands = stands_in(model, parent, place);
    if (!part || !stands || (!part->tagged("rail") && !part->tagged("linear rail")))
        return {};
    std::vector<RailEnd> ends;
    for (const auto &[one, other] : {std::pair("end 1", "end 2"), std::pair("seat", "far end")}) {
        const auto first = part->connector(one), last = part->connector(other);
        if (!first || !last)
            continue;
        const auto start = kernel::then(*first, *stands), end = kernel::then(*last, *stands);
        auto along = unit(add(end.shift, start.shift, -1));
        // The same side is the back at both ends, and whichever way round the rail was drawn.
        const auto most = std::ranges::max({along.x, along.y, along.z}, {}, [](double way) { return std::abs(way); });
        const bool turned = most < 0;
        if (turned)
            along = {-along.x, -along.y, -along.z};
        const Vec3 up = std::abs(along.z) > 0.9 ? Vec3{0, -1, 0} : Vec3{0, 0, 1};
        const auto z = unit(add(up, along, -dot(up, along)));
        ends.push_back({.name = "start", .out = turned ? 1.0 : -1.0, .frame = motion_of(frame_of(start.shift, z, along))});
        ends.push_back({.name = "end", .out = turned ? -1.0 : 1.0, .frame = motion_of(frame_of(end.shift, z, along))});
        break;
    }
    return ends;
}

std::optional<End> end_face(const Model &model, const core::attach::Bodies &bodies, const std::string &parent, const std::string &place, const RailEnd &end) {
    const auto there = reached(model, parent, place);
    const auto stands = stands_in(model, parent, place);
    const auto step = there ? library_part_of(model, there->instance->source) : nullptr;
    const auto body = step ? bodies(step->id) : nullptr;
    if (!body || !stands)
        return std::nullopt;
    const auto into = back(*stands);
    const auto point = kernel::applied(into, end.frame.shift);
    const auto x = kernel::turned_by(into, column(end.frame, 0));
    const Vec3 out{x.x * end.out, x.y * end.out, x.z * end.out};
    for (std::uint32_t face = 1; kernel::looks(body->shape(), kernel::Part::face, {face}); ++face) {
        const auto found = found_on(*body, kernel::Part::face, face);
        if (!found || found->sort != Sort::plane)
            continue;
        const auto frame = motion_of(found->frame);
        if (dot(column(frame, 2), out) < 1 - 1e-6 || std::abs(dot(add(frame.shift, point, -1), out)) > SAME)
            continue;
        if (auto name = body->name_of(kernel::Part::face, face, step->id))
            return End{.place = place, .on = "face", .name = std::move(*name), .sort = Sort::plane, .frame = found->frame};
    }
    return std::nullopt;
}

std::variant<Applied, Refusal> snap_motor(const Model &before, const json::Value &args) {
    auto done = snapped(before, args);
    if (auto *clash = std::get_if<Clash>(&done))
        return Refusal{std::move(clash->reason)};
    return std::get<Snapped>(std::move(done)).made;
}

json::Value snap_plan(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    const auto done = snapped(model, args);
    if (const auto *clash = std::get_if<Clash>(&done))
        return {json::Object{{"fits", {false}}, {"reason", {clash->reason}}, {"remarks", {json::Array{}}}}};
    const auto &plan = std::get<Snapped>(done);
    const auto parent = text_in(args, "into");
    json::Object all{{"fits", {true}},
                     {"remarks", texts(plan.made.notices)},
                     {"end", {plan.end.name}},
                     {"side", {std::string(plan.back ? "back" : "front")}},
                     {"out", {plan.out}},
                     {"beside", {plan.beside}},
                     {"place", numbers(at_of(plan.end.frame))},
                     {"motor", numbers(at_of(*stands_in(plan.made.model, parent, text_in(args, "motor"))))}};
    if (!plan.pulley.empty())
        all.emplace("pulley", numbers(at_of(*stands_in(plan.made.model, parent, plan.pulley))));
    return {std::move(all)};
}

json::Value snap_ends(const Model &model, const json::Value &args) {
    const auto parent = text_in(args, "into");
    json::Array ends, motors;
    for (const auto &one : model.instances) {
        if (one->parent != parent)
            continue;
        const auto part = shelf_part_at(model, parent, one->id);
        if (part && part->connector("seat") && part->value("shaft_length") > 0)
            motors.push_back({one->id});
        for (const auto &end : rail_ends(model, parent, one->id)) {
            const auto &at = end.frame.shift;
            ends.push_back({json::Object{{"rail", {one->id}}, {"end", {end.name}}, {"at", {json::Array{{at.x}, {at.y}, {at.z}}}}}});
        }
    }
    return {json::Object{{"ends", {std::move(ends)}}, {"motors", {std::move(motors)}}}};
}

} // namespace assembly
