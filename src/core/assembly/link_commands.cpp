#include "core/assembly/link_commands.h"

#include "core/assembly/lists.h"
#include "core/assembly/mates.h"
#include "core/assembly/motion_link.h"
#include "core/assembly/motion_links.h"
#include "core/assembly/solver.h"
#include "core/command_support.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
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

constexpr double REACHED = 1e-6; ///< mm and degrees.

/** Takes over what the arguments say of a link; whether its ratio or its joints are now others. */
std::variant<bool, Clash> read(const Model &model, const json::Value &args, MotionLink &link) {
    const auto was = link;
    if (const auto *kind = args.member("kind"))
        link.kind = link_kind_named(*kind->as<std::string>());
    if (const auto *drivers = args.member("drivers")) {
        link.drivers.clear();
        for (const auto &id : *drivers->as<json::Array>())
            if (std::ranges::find(link.drivers, *id.as<std::string>()) == link.drivers.end())
                link.drivers.push_back(*id.as<std::string>());
        for (const auto &id : link.drivers)
            if (!find_mate(model, id))
                return missing("drivers", id);
    }
    if (const auto *driven = args.member("driven")) {
        link.driven = *driven->as<std::string>();
        if (!find_mate(model, link.driven))
            return missing("driven", link.driven);
    }
    if (const auto *follow = args.member("follow"))
        for (const auto &name : *follow->as<json::Array>())
            for (std::size_t i = 0; i < LINK_SIZES; ++i)
                if (name_of(static_cast<LinkSize>(i)) == *name.as<std::string>())
                    link.typed[i] = false;
    if (const auto *sizes = args.member("sizes")) {
        const auto take = [&](LinkSize size, double value) {
            link.sizes[static_cast<std::size_t>(size)] = value;
            link.typed[static_cast<std::size_t>(size)] = true;
        };
        for (std::size_t i = 0; i < LINK_SIZES; ++i)
            if (const auto *size = sizes->member(name_of(static_cast<LinkSize>(i))))
                take(static_cast<LinkSize>(i), *size->as<double>());
        if (const auto *starts = sizes->member("starts"))
            take(LinkSize::lead, link.size(LinkSize::pitch) * *starts->as<double>());
    }
    if (args.member("reverse"))
        link.reverse = flag(args, "reverse");
    if (const auto *steps = args.member("steps"))
        link.steps = static_cast<int>(*steps->as<double>());
    if (const auto *microsteps = args.member("microsteps"))
        link.microsteps = static_cast<int>(*microsteps->as<double>());
    if (!link.drivers.empty())
        take_stated(model, link);
    return link.kind != was.kind || link.drivers != was.drivers || link.driven != was.driven || link.sizes != was.sizes || link.reverse != was.reverse;
}

Tried add_link(const Model &before, const json::Value &args) {
    Applied result{before, {}};
    MotionLink link;
    if (auto read_it = read(before, args, link); auto *clash = std::get_if<Clash>(&read_it))
        return std::move(*clash);
    take_hold(before, link);
    if (auto clash = against(before, link))
        return std::move(*clash);
    link.id = "link-" + next_number(result.model, "link");
    link.name = free_name(before, args.member("name") ? text(args, "name") : std::string(said(link.kind)));
    result.name = link.name;
    result.model.links.push_back(std::make_shared<const MotionLink>(std::move(link)));
    return result;
}

Tried edit_link(const Model &before, const json::Value &args) {
    const auto &id = text(args, "link");
    const auto was = find_link(before, id);
    if (!was)
        return missing("link", id);
    auto link = *was;
    auto other = read(before, args, link);
    if (auto *clash = std::get_if<Clash>(&other))
        return std::move(*clash);
    Applied result{before, {}};
    std::erase_if(result.model.links, [&](const auto &one) { return one->id == id; });
    if (args.member("name"))
        link.name = free_name(result.model, text(args, "name"));
    else if (link.kind != was->kind && was->name.starts_with(said(was->kind)))
        link.name = free_name(result.model, std::string(said(link.kind)));
    if (std::get<bool>(other)) {
        take_hold(before, link);
        if (auto clash = against(before, link))
            return std::move(*clash);
    }
    result.name = link.name;
    result.model.links = before.links;
    *std::ranges::find(result.model.links, was) = std::make_shared<const MotionLink>(std::move(link));
    return result;
}

/** Takes entries out of a list of links or drives by the IDs in `args.<field>`; the first that is not there otherwise. */
template <typename T> std::optional<std::string> take_out(std::vector<std::shared_ptr<const T>> &all, const json::Value &args, const char *field) {
    for (const auto &id : *args.member(field)->as<json::Array>())
        if (std::erase_if(all, [&](const auto &one) { return one->id == *id.as<std::string>(); }) == 0)
            return *id.as<std::string>();
    return std::nullopt;
}
std::string counted(const json::Value &args, const char *field, const std::string &one, const char *many) {
    const auto count = args.member(field)->as<json::Array>()->size();
    return count == 1 ? one : std::to_string(count) + many;
}

core::command_support::Outcome delete_links(const Model &before, const json::Value &args) {
    Applied result{before, {}};
    if (const auto wrong = take_out(result.model.links, args, "links"))
        return core::project_commands::unknown("links", *wrong);
    const auto first = find_link(before, *args.member("links")->as<json::Array>()->front().as<std::string>());
    result.name = counted(args, "links", first->name, " links");
    return result;
}

core::command_support::Outcome delete_drives(const Model &before, const json::Value &args) {
    Applied result{before, {}};
    if (const auto wrong = take_out(result.model.drives, args, "drives"))
        return core::project_commands::unknown("drives", *wrong);
    const auto first = find_drive(before, *args.member("drives")->as<json::Array>()->front().as<std::string>());
    result.name = counted(args, "drives", words(before, *find_mate(before, first->mate)), " motors");
    return result;
}

std::string no_drive(const Mate &mate) {
    return "A motor can drive a joint that turns or slides: Revolute, Slider or Cylindrical. This one is " + said(mate.type) + ".";
}

core::command_support::Outcome add_drive(const Model &before, const json::Value &args) {
    const auto &id = text(args, "mate");
    const auto mate = find_mate(before, id);
    if (!mate)
        return core::project_commands::unknown("mate", id);
    if (!drive_freedom(mate->type))
        return Refusal{no_drive(*mate)};
    if (const auto other = driven_by(before, id)) {
        const auto theirs = words(before, *find_mate(before, other->mate));
        return Refusal{other->mate == id ? "This joint has a motor already."
                                         : "This joint goes together with " + theirs + ", which has a motor already. Drive that one, or delete its motor first."};
    }
    Applied result{before, words(before, *mate)};
    MotorDrive drive{.id = "drive-" + next_number(result.model, "drive"), .mate = id, .speed = mate->type == solver::Type::slider ? 10.0 : 60.0};
    if (const auto *speed = args.member("speed")) {
        drive.speed = *speed->as<double>();
        drive.typed = true;
    }
    take_stated(before, drive);
    result.model.drives.push_back(std::make_shared<const MotorDrive>(std::move(drive)));
    return result;
}

core::command_support::Outcome edit_drive(const Model &before, const json::Value &args) {
    const auto &id = text(args, "drive");
    const auto was = find_drive(before, id);
    if (!was)
        return core::project_commands::unknown("drive", id);
    auto drive = *was;
    if (const auto *speed = args.member("speed")) {
        drive.speed = *speed->as<double>();
        drive.typed = true;
    }
    if (flag(args, "follow"))
        drive.typed = false;
    take_stated(before, drive);
    Applied result{before, words(before, *find_mate(before, drive.mate))};
    *std::ranges::find(result.model.drives, was) = std::make_shared<const MotorDrive>(std::move(drive));
    return result;
}

core::command_support::Outcome drive_command(const Model &before, const json::Value &args) {
    auto tried = drive_joint(before, args);
    if (auto *clash = std::get_if<Clash>(&tried))
        return Refusal{std::move(clash->reason)};
    auto &driven = std::get<Driven>(tried);
    Applied result{std::move(driven.model), words(before, *find_mate(before, text(args, "mate")))};
    if (!driven.stopped.empty())
        result.notices.push_back(std::move(driven.stopped));
    return result;
}

template <Tried (*TRY)(const Model &, const json::Value &)> core::command_support::Outcome run(const Model &before, const json::Value &args) {
    return plain(TRY(before, args));
}

} // namespace

Tried try_link(const Model &model, const std::string &type, const json::Value &args) { return type == "add_link" ? add_link(model, args) : edit_link(model, args); }

std::variant<Driven, Clash> drive_joint(const Model &before, const json::Value &args) {
    const auto &id = text(args, "mate");
    const auto mate = find_mate(before, id);
    if (!mate)
        return missing("mate", id);
    const auto freedom = args.member("freedom") ? freedom_named(mate->type, text(args, "freedom")) : drive_freedom(mate->type);
    if (!freedom)
        return Clash{args.member("freedom") ? "A " + said(mate->type) + " joint has no movement called " + text(args, "freedom") + "." : no_drive(*mate)};
    const auto there = held(before, mate->parent);
    const auto link = there.link(id);
    if (!link)
        return Clash{"A part of this joint is gone."};
    const double value = *args.member("value")->as<double>();
    const auto solved = solver::drive(there.assembly, {{.link = *link, .freedom = *freedom, .value = value}});
    if (!solved.holds)
        return Clash{"The joints cannot all be held together, so nothing was moved."};
    Driven driven{.model = before, .value = solved.values[*link][*freedom]};
    put(driven.model, there, solved);
    if (std::abs(driven.value - value) <= REACHED)
        return driven;
    const auto freedom_name = solver::freedoms(mate->type)[*freedom];
    driven.stopped = words(before, *mate) + " stopped at " + value_words(before, freedom_name, driven.value);
    const auto *stop = solved.stop && solved.arrived ? &*solved.stop : nullptr;
    if (!stop) {
        driven.stopped += ": the parts cannot move further that way.";
        return driven;
    }
    const auto held_by = find_mate(before, there.mates[stop->way.link]);
    const auto &range = there.assembly.links[stop->way.link].ranges[stop->way.freedom];
    const auto end = value_words(before, solver::freedoms(held_by->type)[stop->way.freedom], stop->highest ? range.highest : range.lowest);
    driven.stopped += held_by == mate ? ", its " + std::string(stop->highest ? "highest" : "lowest") + " value."
                                      : ", because " + words(before, *held_by) + " is at its limit of " + end + ".";
    return driven;
}

std::vector<core::Command> link_commands() {
    return {{"add_link", &run<&add_link>}, {"edit_link", &run<&edit_link>},   {"delete_links", &delete_links},  {"add_drive", &add_drive},
            {"edit_drive", &edit_drive},   {"delete_drives", &delete_drives}, {"drive_joint", &drive_command}};
}

} // namespace assembly
