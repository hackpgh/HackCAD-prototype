#include "core/assembly/mate_commands.h"

#include "core/assembly/instances.h"
#include "core/assembly/lists.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/mates.h"
#include "core/assembly/motion_links.h"
#include "core/command_support.h"
#include "core/exchange/import_commands.h"
#include "core/params/names.h"
#include "core/params/sizes.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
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
using solver::Type;
using State = naming::Outcome::State;

Clash no(std::string reason) { return {std::move(reason)}; }

std::string text_in(const json::Value &args, const char *name) {
    const auto *given = args.member(name);
    return given ? *given->as<std::string>() : std::string();
}

std::vector<std::string> list_in(const json::Value &args, const char *name) {
    std::vector<std::string> ids;
    for (const auto &id : *args.member(name)->as<json::Array>())
        if (std::ranges::find(ids, *id.as<std::string>()) == ids.end())
            ids.push_back(*id.as<std::string>());
    return ids;
}

/** A motion of the arguments; why not when it bends, mirrors or stretches. */
std::variant<Motion, Clash> place_in(const json::Value &value) {
    if (auto wrong = core::exchange::not_a_place(value))
        return no(std::move(wrong->reason));
    At at{};
    std::ranges::transform(*value.as<json::Array>(), at.begin(), [](const auto &number) { return *number.template as<double>(); });
    return motion_of(at);
}

/** Takes over a joint with an ID, or adds it. */
void keep(Model &model, Mate mate) {
    auto kept = std::make_shared<const Mate>(std::move(mate));
    const auto found = std::ranges::find_if(model.mates, [&](const auto &one) { return one->id == kept->id; });
    if (found == model.mates.end())
        model.mates.push_back(std::move(kept));
    else
        *found = std::move(kept);
}

// ----------------------------------------------------------------------------------------------------------- the two ends

/** An end while a joint is made: where its frame stands in the sub-assembly. */
struct Picked {
    End end;
    bool centred = false;
    std::string source; ///< The part.
    Motion body;        ///< Where the instance that moves stands.
    Motion in_body;     ///< Where the part is in it.

    Motion part() const { return kernel::then(in_body, body); }
    Motion frame() const { return kernel::then(motion_of(end.frame), part()); }
};

/** Reads a pick. What does not suit the type stays without a sort, for the message. */
std::variant<Picked, Clash> picked(const Model &model, const core::attach::Bodies &bodies, const std::string &parent, Type type, const json::Value &pick,
                                   const char *field, bool &unsuited) {
    Picked result;
    result.end.place = text_in(pick, "place");
    const auto there = reached(model, parent, result.end.place);
    if (!there)
        return missing(field, result.end.place);
    result.source = there->instance->source;
    result.in_body = there->in_body;
    result.body = motion_of(find(model, result.end.body())->at);
    if (pick.member("on"))
        result.end.on = text_in(pick, "on");
    const auto kind = part_named(result.end.on);
    if (!kind)
        return result;
    const auto name = core::attach::part_name_from(pick.member("name"));
    if (!name)
        return no("`args." + std::string(field) + "` says no name of what was picked.");
    const auto *part = core::attach::part_of(model, name->feature);
    if (!part || part->id != result.source)
        return no("What was picked is not on " + there->instance->name + ".");
    const auto body = bodies(name->feature);
    if (!body)
        return no(there->instance->name + " has no shape to join.");
    const auto outcome = body->find(*kind, *name);
    if (outcome.state != State::found)
        return no("What was picked on " + there->instance->name + " is no longer there. Pick it again.");
    auto found = found_on(*body, *kind, outcome.numbers.front());
    found = found ? suited(type, std::move(*found)) : std::nullopt;
    if (!found) {
        unsuited = true;
        return result;
    }
    result.end.name = *name;
    result.end.name.seen = body->looks(*kind, outcome.numbers, name->path);
    result.end.sort = found->sort;
    result.end.frame = found->frame;
    result.centred = found->centred;
    return result;
}

/** Gives a whole part the frame of the other end as it stands there; on a flat joint it lies below the origin of the part. */
void follow(Picked &whole, const Picked &other, Type type) {
    auto frame = other.frame();
    if (type == Type::planar) {
        const auto origin = kernel::applied(back(frame), whole.part().shift);
        frame.shift = kernel::applied(frame, {origin.x, origin.y, 0});
    }
    whole.end.frame = at_of(kernel::then(frame, back(whole.part())));
}

/** Where the moving frame goes in the still one so that both ends come together, turned as little as it can be. */
Motion together(const Picked &still, const Picked &moving, Type type, Motion offset) {
    const auto sort = still.end.sort;
    if (sort != moving.end.sort || sort == Sort::whole)
        return offset;
    if (sort == Sort::point) {
        offset.shift = {0, 0, 0};
        return offset;
    }
    // The way of the moving end in the still frame, and the pole that it is nearer to; two flat faces look at each other when in doubt.
    const kernel::Vec3 way{offset.turn[2], offset.turn[5], offset.turn[8]};
    const double pole = way.z > (sort == Sort::plane ? 1e-9 : -1e-9) ? 1 : -1;
    kernel::Vec3 axis{way.y * pole, -way.x * pole, 0}; // way x pole
    const double sine = std::hypot(axis.x, axis.y);
    if (sine > 1e-12) {
        const double degrees = std::atan2(sine, way.z * pole) * 180 / 3.14159265358979323846;
        const auto turn = kernel::turned({{0, 0, 0}, {axis.x / sine, axis.y / sine, 0}}, degrees);
        const auto shift = offset.shift;
        offset.shift = {0, 0, 0};
        offset = kernel::then(offset, turn);
        offset.shift = shift;
    }
    if (sort == Sort::line) {
        offset.shift.x = offset.shift.y = 0;
        if (still.centred && moving.centred)
            offset.shift.z = 0;
    } else if (type != Type::slider) {
        offset.shift.z = 0;
    }
    return offset;
}

/** Half a turn of the still frame about its x: the line points the other way. */
Motion half_turn() { return kernel::turned({{0, 0, 0}, {1, 0, 0}}, 180); }

/** Makes both ends of a joint from what was picked. With all values at 0 the parts stand as they do now, or come together. */
std::optional<Clash> join(Model &model, Mate &mate, const json::Value &still_pick, const json::Value &moving_pick, const json::Value &args) {
    const auto bodies = core::attach::bodies_of(model);
    bool unsuited = false;
    auto one = picked(model, bodies, mate.parent, mate.type, still_pick, "still", unsuited);
    if (auto *clash = std::get_if<Clash>(&one))
        return std::move(*clash);
    auto other = picked(model, bodies, mate.parent, mate.type, moving_pick, "moving", unsuited);
    if (auto *clash = std::get_if<Clash>(&other))
        return std::move(*clash);
    auto &still = std::get<Picked>(one), &moving = std::get<Picked>(other);
    if (still.end.body() == moving.end.body())
        return no(name_at(model, still.end.body()) + " cannot be joined to itself. Pick two different parts.");
    const bool none = still.end.sort == Sort::whole && moving.end.sort == Sort::whole;
    if (unsuited || (none && mate.type != Type::fastened))
        return no((mate.type == Type::fastened ? "A Fixed joint needs " : "A " + said(mate.type) + " joint needs ") + needs(mate.type) +
                  (unsuited ? " on both parts. Pick one instead of what is picked now." : ". Pick one on either part."));
    if (moving.end.sort == Sort::whole)
        follow(moving, still, mate.type);
    else if (still.end.sort == Sort::whole)
        follow(still, moving, mate.type);
    auto offset = kernel::then(moving.frame(), back(still.frame()));
    if (const auto *given = args.member("offset")) {
        const auto place = place_in(*given);
        if (const auto *clash = std::get_if<Clash>(&place))
            return *clash;
        offset = std::get<Motion>(place);
    } else if (flag(args, "align")) {
        offset = together(still, moving, mate.type, offset);
    }
    const auto place = kernel::then(back(kernel::then(motion_of(moving.end.frame), moving.in_body)), kernel::then(offset, still.frame()));
    put_body(model, moving.end.body(), place);
    mate.still = std::move(still.end);
    mate.moving = std::move(moving.end);
    mate.offset = at_of(offset);
    mate.values = {};
    return std::nullopt;
}

/** The other way along the line: the zero stays where it is. */
void turn_round(Mate &mate) {
    const auto was = mate;
    mate.still.frame = at_of(kernel::then(half_turn(), motion_of(mate.still.frame)));
    mate.offset = at_of(kernel::then(motion_of(mate.offset), back(half_turn())));
    solver::Link link{.moving = 1, .type = mate.type, .on_still = {}, .on_moving = {}, .pivot = {}, .ranges = {}, .values = {}};
    if (mate.type == Type::planar)
        link.pivot = {was.offset[9], was.offset[10], 0};
    const auto motion = kernel::then(half_turn(), kernel::then(solver::motion_at(link, was.values), back(half_turn())));
    if (mate.type == Type::planar)
        link.pivot = {mate.offset[9], mate.offset[10], 0};
    mate.values = solver::values_at(link, motion, {-was.values[0], -was.values[1], -was.values[2]});
}

// ------------------------------------------------------------------------------------------------------ limits and values

/** Takes the limits of the arguments; null takes one away. */
std::optional<Clash> limit(Model &model, Mate &mate, const json::Value &args) {
    const auto *given = args.member("limits");
    if (!given)
        return std::nullopt;
    for (const auto &[name, ends] : *given->as<json::Object>()) {
        const auto freedom = freedom_named(mate.type, name);
        if (!freedom)
            return no("A " + said(mate.type) + " joint has no movement called " + name + ".");
        auto &limits = mate.limits[*freedom];
        for (const auto &[end, field] : {std::pair("lowest", &Limits::lowest), std::pair("highest", &Limits::highest)}) {
            const auto *value = ends.member(end);
            if (!value)
                continue;
            if (const auto *number = value->as<double>()) {
                limits.*field = Limit{*number};
            } else if (const auto *formula = value->as<std::string>()) {
                const auto kind = solver::is_turn(name) ? core::params::Kind::angle : core::params::Kind::length;
                auto taken = core::params::take_place(model, core::params::PROJECT, *formula, kind);
                if (const auto *refused = std::get_if<Refusal>(&taken))
                    return no(std::string("The ") + end + " limit: " + refused->reason);
                auto &kept = std::get<core::params::Taken>(taken);
                limits.*field = Limit{kept.value, std::move(kept.kept)};
            } else {
                (limits.*field).reset();
            }
        }
        if (limits.lowest && limits.highest && limits.lowest->value > limits.highest->value)
            return no("The lowest limit, " + value_words(model, name, limits.lowest->value) + ", is above the highest, " + value_words(model, name, limits.highest->value) + ".");
    }
    return std::nullopt;
}

/** Holds the joints of the sub-assembly of one, and brings that one to the values of the arguments. */
std::optional<Clash> hold(Model &model, const std::string &id, const json::Value &args) {
    const auto mate = find_mate(model, id);
    if (auto clash = solve(model, mate->parent, id)) {
        std::erase(clash->mates, id);
        if (clash->mates.empty())
            return clash;
        auto type = said(mate->type);
        type.front() = static_cast<char>(std::tolower(static_cast<unsigned char>(type.front())));
        clash->reason = "This " + type + (mate->type == Type::fastened ? " joint and " : " and ");
        for (std::size_t i = 0; i < clash->mates.size(); ++i)
            clash->reason += (i == 0 ? "" : i + 1 == clash->mates.size() ? " and " : ", ") + words(model, *find_mate(model, clash->mates[i]));
        clash->reason += " contradict each other, so nothing was moved.";
        return clash;
    }
    const auto *values = args.member("values");
    if (!values)
        return std::nullopt;
    const auto there = held(model, mate->parent);
    std::vector<solver::Drive> drives;
    for (const auto &[name, value] : *values->as<json::Object>()) {
        const auto freedom = freedom_named(mate->type, name);
        if (!freedom)
            return no("A " + said(mate->type) + " joint has no movement called " + name + ".");
        drives.push_back({.link = *there.link(id), .freedom = *freedom, .value = *value.as<double>()});
    }
    put(model, there, solver::drive(there.assembly, drives));
    return std::nullopt;
}

/** Takes away the joints that HackCAD made between the two parts, and those that it made to hold the moving one (R-ASM-006 C7). */
void drop_automatic(Model &model, const Mate &mate) {
    const auto still = mate.still.body(), moving = mate.moving.body();
    std::erase_if(model.mates, [&](const auto &one) {
        return one->automatic && one->id != mate.id && one->parent == mate.parent &&
               (one->moving.body() == moving || (one->still.body() == moving && one->moving.body() == still));
    });
}

// ----------------------------------------------------------------------------------------------------------- the commands

Tried add_mate(const Model &before, const json::Value &args) {
    Applied result{before, {}};
    Mate mate{.type = *type_named(text_in(args, "type"))};
    mate.parent = text_in(args, "into");
    if (!mate.parent.empty() && !find_group(before, mate.parent))
        return missing("into", mate.parent);
    if (auto clash = join(result.model, mate, *args.member("still"), *args.member("moving"), args))
        return std::move(*clash);
    if (flag(args, "reverse"))
        turn_round(mate);
    if (auto clash = limit(result.model, mate, args))
        return std::move(*clash);
    mate.id = "mate-" + next_number(result.model, "mate");
    drop_automatic(result.model, mate);
    result.name = words(before, mate);
    const auto id = mate.id;
    keep(result.model, std::move(mate));
    if (auto clash = hold(result.model, id, args))
        return std::move(*clash);
    return result;
}

Tried edit_mate(const Model &before, const json::Value &args) {
    const auto &id = text(args, "mate");
    const auto was = find_mate(before, id);
    if (!was)
        return missing("mate", id);
    Applied result{before, {}};
    Mate mate = *was;
    mate.automatic = false; // whoever changes it makes it their own
    const auto *type = args.member("type");
    const auto *still = args.member("still"), *moving = args.member("moving");
    if (type || still || moving) {
        if (type)
            mate.type = *type_named(*type->as<std::string>());
        if (auto clash = join(result.model, mate, still ? *still : to_json(was->still), moving ? *moving : to_json(was->moving), args))
            return std::move(*clash);
        // The movements that it still has keep what they stand at, so that their limits stay where they are.
        const auto &old_names = solver::freedoms(was->type), &names = solver::freedoms(mate.type);
        mate.limits = {};
        for (std::size_t i = 0; i < names.size(); ++i)
            if (const auto old = std::ranges::find(old_names, names[i]); old != old_names.end()) {
                const auto from = static_cast<std::size_t>(old - old_names.begin());
                mate.limits[i] = was->limits[from];
                mate.values[i] = was->values[from];
            }
        solver::Link link{.moving = 1, .type = mate.type, .on_still = {}, .on_moving = {}, .pivot = {}, .ranges = {}, .values = {}};
        if (mate.type == Type::planar) // it turns about where its own frame stands
            link.pivot = {mate.offset[9] - mate.values[0], mate.offset[10] - mate.values[1], 0};
        mate.offset = at_of(kernel::then(motion_of(mate.offset), back(solver::motion_at(link, mate.values))));
    } else if (args.member("offset")) {
        const auto given = place_in(*args.member("offset"));
        if (const auto *clash = std::get_if<Clash>(&given))
            return *clash;
        mate.offset = at_of(std::get<Motion>(given));
    }
    if (flag(args, "reverse"))
        turn_round(mate);
    if (auto clash = limit(result.model, mate, args))
        return std::move(*clash);
    drop_automatic(result.model, mate);
    result.name = words(before, mate);
    const bool elsewhere = json::write(to_json(mate.still)) != json::write(to_json(was->still)) ||
                           json::write(to_json(mate.moving)) != json::write(to_json(was->moving)) || mate.offset != was->offset || mate.type != was->type;
    keep(result.model, std::move(mate));
    if (elsewhere)
        take_hold_of(result.model, id);
    if (auto clash = hold(result.model, id, args))
        return std::move(*clash);
    return result;
}

Tried delete_mates(const Model &before, const json::Value &args) {
    const auto ids = list_in(args, "mates");
    if (ids.empty())
        return no("`args.mates` is empty.");
    Applied result{before, {}};
    for (const auto &id : ids) {
        const auto mate = find_mate(before, id);
        if (!mate)
            return missing("mates", id);
        result.name = ids.size() == 1 ? words(before, *mate) : std::to_string(ids.size()) + " joints";
        if (mate->automatic)
            for (auto &one : result.model.instances)
                if (one->id == mate->moving.body()) {
                    auto loose = *one;
                    loose.loose = true;
                    one = std::make_shared<const Instance>(std::move(loose));
                }
    }
    std::erase_if(result.model.mates, [&](const auto &one) { return std::ranges::find(ids, one->id) != ids.end(); });
    return result;
}

/**
 * Gives other parts of the same source the joint of the first (R-ASM-005 C7). One that stands to another part of the same source as the
 * first one stands to its own is joined to that one; else it is joined to the same part, from where it stands.
 */
Tried repeat_mate(const Model &before, const json::Value &args) {
    const auto first = find_mate(before, text(args, "mate"));
    if (!first)
        return missing("mate", text(args, "mate"));
    const auto model_one = find(before, first->moving.body());
    const auto still_one = find(before, first->still.body());
    if (!model_one || !still_one)
        return no("A part of the first joint is no longer there.");
    Applied result{before, {}};
    const auto ids = list_in(args, "instances");
    const auto place_with = [](const std::string &place, const std::string &body) {
        const auto rest = place.find('/');
        return rest == std::string::npos ? body : body + place.substr(rest);
    };
    for (const auto &id : ids) {
        const auto one = find(before, id);
        if (!one)
            return missing("instances", id);
        if (one->parent != first->parent || one->source != model_one->source || id == model_one->id)
            return no(one->name + " is not another " + model_one->name + " beside it, so it cannot have the same joint.");
        Mate mate = *first;
        mate.id = "mate-" + next_number(result.model, "mate");
        mate.automatic = false;
        mate.moving.place = place_with(first->moving.place, id);
        double nearest = std::numeric_limits<double>::infinity();
        for (const auto &other : before.instances) {
            if (other->parent != first->parent || other->source != still_one->source || other->id == id)
                continue;
            Mate tried = mate;
            tried.still.place = place_with(first->still.place, other->id);
            const auto still = reached(before, tried.parent, tried.still.place), moving = reached(before, tried.parent, tried.moving.place);
            const auto on_still = kernel::then(motion_of(tried.still.frame), kernel::then(still->in_body, motion_of(other->at)));
            const auto on_moving = kernel::then(back(motion_of(tried.offset)), kernel::then(motion_of(tried.moving.frame), kernel::then(moving->in_body, motion_of(one->at))));
            solver::Link link{.moving = 1, .type = tried.type, .on_still = {}, .on_moving = {}, .pivot = {}, .ranges = {}, .values = {}};
            if (tried.type == Type::planar)
                link.pivot = {tried.offset[9], tried.offset[10], 0};
            const auto motion = kernel::then(on_moving, back(on_still));
            const auto miss = solver::miss_at(link, motion);
            constexpr double SAME = 0.01; // mm and degrees
            const double away = std::hypot(motion.shift.x, motion.shift.y, motion.shift.z);
            if (miss.way > SAME || miss.turn > SAME || away >= nearest)
                continue;
            nearest = away;
            tried.values = solver::values_at(link, motion, first->values);
            mate = std::move(tried);
        }
        if (nearest == std::numeric_limits<double>::infinity()) { // from where it stands, on a line of its own
            const auto moving = reached(before, mate.parent, mate.moving.place), still = reached(before, mate.parent, mate.still.place);
            const auto on_moving = kernel::then(motion_of(mate.moving.frame), kernel::then(moving->in_body, motion_of(one->at)));
            const auto line = kernel::then(back(motion_of(mate.offset)), on_moving);
            End whole{.place = mate.still.place};
            whole.frame = at_of(kernel::then(line, back(kernel::then(still->in_body, motion_of(still_one->at)))));
            mate.still = std::move(whole);
            mate.values = {};
        }
        drop_automatic(result.model, mate);
        const auto added = mate.id;
        keep(result.model, std::move(mate));
        if (auto clash = hold(result.model, added, json::Value{json::Object{}}))
            return std::move(*clash);
    }
    if (ids.empty())
        return no("`args.instances` is empty.");
    result.name = said(first->type) + ": " + called(before, ids);
    return result;
}

/** Holds parts that touch another one and hang on nothing (R-ASM-006 C6). A pair of which one was joined meanwhile is passed over. */
Tried add_automatic_mates(const Model &before, const json::Value &args) {
    Applied result{before, "Fixed joints"};
    result.follows = true;
    for (const auto &pair : *args.member("pairs")->as<json::Array>()) {
        const auto still = find(before, text(pair, "still")), moving = find(before, text(pair, "moving"));
        if (!still || !moving)
            return missing("pairs", text(pair, still ? "moving" : "still"));
        if (still->parent != moving->parent || still == moving)
            return no("Only parts that are side by side can be joined.");
        const bool joined = std::ranges::any_of(result.model.mates, [&](const auto &one) {
            const auto a = one->still.body(), b = one->moving.body();
            return (a == still->id && b == moving->id) || (b == still->id && a == moving->id) || b == moving->id;
        });
        if (joined || moving->loose)
            continue;
        Mate mate{.id = "mate-" + next_number(result.model, "mate"), .parent = still->parent};
        mate.still.place = still->id;
        mate.moving.place = moving->id;
        mate.moving.frame = at_of(kernel::then(motion_of(still->at), back(motion_of(moving->at))));
        mate.automatic = true;
        keep(result.model, std::move(mate));
    }
    return result;
}

/** Reads the frames of all picks again after shapes have changed. Each part goes on standing at the values that its joints have. */
Tried settle_mates(const Model &before, const json::Value & /*args*/) {
    Applied result{before, "Joints"};
    result.follows = true;
    result.model.mates = read_all_again(before);
    for (const auto &parent : jointed(result.model))
        solve(result.model, parent); // where they no longer hold, every part stays and the view says so
    return result;
}

template <Tried (*TRY)(const Model &, const json::Value &)> core::command_support::Outcome run(const Model &before, const json::Value &args) {
    return plain(TRY(before, args));
}

/** Whether a joint names what was picked, or its type is changed, for which its picks are read again. */
bool names_parts(const json::Value &args) {
    const auto named = [&](const char *end) {
        const auto *pick = args.member(end);
        return pick && pick->member("name");
    };
    return named("still") || named("moving") || (args.member("mate") && (args.member("type") || args.member("still") || args.member("moving")));
}

} // namespace

Clash missing(const char *field, const std::string &id) { return no(core::project_commands::unknown(field, id).reason); }

core::command_support::Outcome plain(Tried tried) {
    if (auto *clash = std::get_if<Clash>(&tried))
        return Refusal{std::move(clash->reason)};
    return std::get<Applied>(std::move(tried));
}

Tried move_tried(const Model &before, const json::Value &args) {
    const auto ids = list_in(args, "instances");
    if (auto wrong = not_together(before, ids))
        return no(std::move(wrong->reason));
    const auto by = place_in(*args.member("by"));
    if (const auto *clash = std::get_if<Clash>(&by))
        return *clash;
    std::optional<kernel::Vec3> grip;
    if (const auto *given = args.member("grip")) {
        grip = core::attach::vector_from(given);
        if (!grip)
            return no("`grip` must be three numbers.");
    }
    Applied result{before, called(before, ids)};
    if (auto clash = move(result.model, ids, std::get<Motion>(by), grip))
        return std::move(*clash);
    return result;
}

std::string called(const Model &model, const std::vector<std::string> &ids) {
    return ids.size() == 1 ? find(model, ids.front())->name : std::to_string(ids.size()) + " parts";
}

std::optional<Refusal> not_together(const Model &model, const std::vector<std::string> &ids) {
    if (ids.empty())
        return Refusal{"`args.instances` is empty."};
    for (const auto &id : ids)
        if (!find(model, id))
            return core::project_commands::unknown("instances", id);
    const auto &parent = find(model, ids.front())->parent;
    if (std::ranges::any_of(ids, [&](const auto &id) { return find(model, id)->parent != parent; }))
        return Refusal{"These parts are not in the same sub-assembly."};
    return std::nullopt;
}

Tried try_command(const Model &model, const std::string &type, const json::Value &args) {
    if (type == "add_mate")
        return add_mate(model, args);
    if (type == "edit_mate")
        return edit_mate(model, args);
    return move_tried(model, args);
}

std::vector<core::Command> mate_commands() {
    return {{"add_mate", &run<&add_mate>, &names_parts},
            {"edit_mate", &run<&edit_mate>, &names_parts},
            {"delete_mates", &run<&delete_mates>},
            {"repeat_mate", &run<&repeat_mate>},
            {"add_automatic_mates", &run<&add_automatic_mates>},
            {"settle_mates", &run<&settle_mates>, &core::always_needs_bodies}};
}

} // namespace assembly
