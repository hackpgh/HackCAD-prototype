#include "core/cam/machine.h"

#include "core/cam/gcode_template.h"
#include "core/cam/held_back.h"
#include "core/eval/key.h"
#include "core/json_fields.h"
#include "core/profile_layers.h"
#include "core/schema.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using json_fields::number_of;
using json_fields::text_of;
using json_fields::yes;

constexpr char BYTES[] = {
#include "machines.inc" // made by CMake: the files of data/machines, each with a zero at the end
};

constexpr std::array<const char *, 3> AXES{"x", "y", "z"}, AXIS_NAMES{"X", "Y", "Z"};

/** A member as a value of a machine: something that is no number counts as a wrong one, not as a missing one. */
Value value_of(const json::Value *object, std::string_view name) {
    const auto *found = object ? object->member(name) : nullptr;
    if (!found)
        return {};
    const auto *number = found->as<double>();
    return number ? *number : std::numeric_limits<double>::quiet_NaN();
}

/** The opposite: JSON has no way to write what is not a number. */
void put(json::Object &object, const char *name, const Value &value) {
    if (value)
        object.emplace(name, std::isfinite(*value) ? json::Value{*value} : json::Value{std::string("not a number")});
}

/** What is wrong with a value that must be over 0; nothing when it is right. */
std::optional<std::string> fault(const Value &value) {
    if (!value)
        return "missing";
    if (!std::isfinite(*value))
        return "not a number";
    return *value > 0 ? std::nullopt : std::optional<std::string>("must be over 0");
}

/** The two speeds of the spindle count as one value: a member reads them together on its plate. */
std::optional<std::string> spindle_fault(const Machine &machine) {
    const auto low = fault(machine.lowest), high = fault(machine.highest);
    if (low && high && *low == *high)
        return low;
    if (low)
        return "lowest speed " + *low;
    if (high)
        return "highest speed " + *high;
    if (*machine.lowest > *machine.highest)
        return "the lowest speed is over the highest";
    return {};
}

/** What a machine that changes bits within a file has to say about it (R-CAM-004 C3, R-CAM-026 C8). */
std::vector<Blocker> change_blockers(const Machine &machine) {
    std::vector<Blocker> result;
    if (!has_block(machine.dialect, "bit_change"))
        result.push_back({"bit-change block", "missing"});
    if (machine.z_remeasure.empty())
        result.push_back({"how Z is measured after a bit change", "missing"});
    if (machine.z_remeasure == "bitsetter") {
        if (!machine.bitsetter)
            result.push_back({"how Z is measured after a bit change", "the machine has no bitsetter"});
        if (machine.bitsetter_start.empty())
            result.push_back({"who starts the bitsetter", "missing"});
    }
    if (machine.z_remeasure == "probe" && !machine.probe)
        result.push_back({"how Z is measured after a bit change", "the machine has no probe"});
    return result;
}

/** A machine from a file, or why it cannot be used, naming the field. */
std::variant<Machine, std::string> read_machine(const ProfileFile &file) {
    const auto read = json_of(file);
    if (const auto *problem = std::get_if<std::string>(&read))
        return *problem;
    const auto &content = std::get<json::Value>(read);
    if (auto problem = schema::check(content, *schema::definition("machine_file")))
        return *std::move(problem);
    return machine_of(content);
}

void add_layer(Machines &machines, const std::vector<ProfileFile> &files, MachineOwner owner) {
    add_profile_layer(machines.machines, machines.faulty, files, read_machine, &Machine::owner, owner);
}

const Machines &built_in() {
    static const auto loaded = built_in_profiles<Machines>(
        {BYTES, sizeof BYTES}, "The built-in machine cannot be used: ",
        [](Machines &result, const std::vector<ProfileFile> &files) { add_layer(result, files, MachineOwner::built_in); });
    return loaded;
}

constexpr const char *owner_name(MachineOwner owner) {
    switch (owner) {
    case MachineOwner::space:
        return "space";
    case MachineOwner::member:
        return "member";
    case MachineOwner::built_in:
        break;
    }
    return "builtIn";
}

json::Value text(const std::string &value) { return {value}; }

json::Value axes_json(const Machine &machine) {
    json::Object axes;
    for (std::size_t i = 0; i < AXES.size(); ++i)
        axes.emplace(AXES[i], json::Value{json::Object{{"direction", {machine.axes[i].direction}}, {"scale", {machine.axes[i].scale}}}});
    return {std::move(axes)};
}

json::Value template_json(const Template &dialect) {
    json::Object blocks;
    for (const auto &[name, block] : dialect.blocks)
        blocks.emplace(name, text(block));
    json::Object result{{"name", text(dialect.name)}, {"extension", text(dialect.extension)}, {"blocks", {std::move(blocks)}}};
    if (!dialect.controller.empty())
        result.emplace("controller", text(dialect.controller));
    if (!dialect.commands.empty()) {
        json::Array commands;
        for (const auto &one : dialect.commands)
            commands.push_back(text(one));
        result.emplace("commands", json::Value{std::move(commands)});
    }
    return {std::move(result)};
}

json::Value origins_json(const Machine &machine) {
    json::Object origins;
    for (const auto &[name, one] : machine.origins)
        origins.emplace(name, json::Value{json::Object{{"origin", text(one.origin)}, {"source", text(one.source)}, {"link", text(one.link)}, {"date", text(one.date)}}});
    return {std::move(origins)};
}

json::Value history_json(const std::vector<MachineChange> &history) {
    json::Array list;
    for (const auto &one : history) {
        json::Array values;
        for (const auto &[what, was, is] : one.values)
            values.push_back({json::Object{{"what", text(what)}, {"old", text(was)}, {"new", text(is)}}});
        list.push_back({json::Object{{"version", {static_cast<double>(one.version)}}, {"who", text(one.who)}, {"date", text(one.date)}, {"changes", {std::move(values)}}}});
    }
    return {std::move(list)};
}

MachineChange change_of(const json::Value &value) {
    MachineChange result{.version = static_cast<int>(number_of(value, "version", 1)), .who = text_of(value, "who"), .date = text_of(value, "date")};
    if (const auto *values = value.member("changes"); values && values->as<json::Array>())
        for (const auto &one : *values->as<json::Array>())
            result.values.push_back({text_of(one, "what"), text_of(one, "old"), text_of(one, "new")});
    return result;
}

/** "travel X missing", or "G-code template: the block `end` is empty". */
std::string words(const Blocker &one) { return one.name + (one.reason == "missing" || one.name == "air cut" ? " " : ": ") + one.reason; }

json::Value blocking_json(const std::vector<Blocker> &blocking) {
    json::Array list;
    for (const auto &one : blocking)
        list.push_back({json::Object{{"name", text(one.name)}, {"reason", text(one.reason)}, {"text", text(words(one))}}});
    return {std::move(list)};
}

} // namespace

// trace: R-CAM-030.C8
std::string air_cut_key(const Machine &machine) {
    eval::Hasher hash;
    for (const auto &travel : machine.travel)
        hash.add(travel ? json::write({*travel}) : std::string("none"));
    hash.add(machine.units);
    for (const auto &axis : machine.axes)
        hash.add(json::write({axis.direction})).add(json::write({axis.scale}));
    const auto start = machine.dialect.blocks.find("start");
    hash.add(start == machine.dialect.blocks.end() ? std::string() : start->second);
    return eval::text_of(hash.key());
}

std::optional<std::string> untested(const Machine &machine) {
    const auto pending = machine.air_cut_test.empty() ? std::string() : "Air-cut test " + machine.air_cut_test + " was saved for this machine, and what it showed was never reported. If somebody ran it, report the result before you cut (Set up machine).";
    if (machine.air_cut == "confirmed" && machine.air_cut_of == air_cut_key(machine))
        return pending.empty() ? std::nullopt : std::optional(pending);
    return "Nobody has checked the directions, units and lengths of this machine on the machine itself: no air-cut test confirms them. Run that test before you cut (Set up machine)." + (pending.empty() ? std::string() : " " + pending);
}

json::Value file_json(const Machine &machine) {
    return {json_fields::others(to_json(machine), {"owner", "file", "ready", "blocking", "short", "spaceFailure", "spaceFailureVersion"})};
}

std::string content_of(const Machine &machine) {
    auto one = machine;
    one.shared_as.clear();
    return eval::text_of(eval::Hasher().add(json::write(file_json(one))).key());
}

// trace: R-CAM-030.C13
/** What the test showed that a change of a shared machine tells of, if it tells of one. */
std::optional<std::string> failure_in(const MachineChange &change) {
    const auto found = std::ranges::find(change.values, AIR_CUT_TEST, [](const auto &value) { return value[0]; });
    return found == change.values.end() ? std::nullopt : std::optional((*found)[2] + " (" + change.who + ", " + change.date + ")");
}

/** What a test of somebody else showed, when that is the last thing that happened to a shared machine. */
std::optional<std::string> shared_failure(const Machine &machine) { return machine.history.empty() ? std::nullopt : failure_in(machine.history.back()); }

// trace: R-CAM-030.C13
/**
 * The version that a member has of a shared machine hides what the space says of it. A bad test there counts for it too, unless the version
 * is newer: it is the same machine. That the space has a better version since puts nothing right in this one.
 */
void take_failure(Machine &own, const Machine &shared) {
    for (const auto &change : shared.history)
        if (auto failure = failure_in(change); failure && change.version > std::max(own.version, own.space_failure_version)) {
            own.space_failure = *std::move(failure);
            own.space_failure_version = change.version;
        }
}

std::vector<Blocker> blockers(const Machine &machine) {
    std::vector<Blocker> result;
    const auto add = [&](std::string name, std::optional<std::string> reason) {
        if (reason)
            result.push_back({std::move(name), *std::move(reason)});
    };
    for (std::size_t i = 0; i < machine.travel.size(); ++i)
        add(std::string("travel ") + AXIS_NAMES[i], fault(machine.travel[i]));
    if (machine.units.empty())
        add("units", "missing");
    add("highest feed X and Y", fault(machine.feed_xy));
    add("highest feed Z", fault(machine.feed_z));
    add("spindle range", spindle_fault(machine));
    if (machine.control.empty())
        add("who starts the spindle", "missing");
    for (std::size_t i = 0; i < machine.axes.size(); ++i) {
        const auto &axis = machine.axes[i];
        if (std::abs(axis.direction) != 1 || !std::isfinite(axis.scale) || axis.scale <= 0)
            result.push_back({std::string("direction and scale of ") + AXIS_NAMES[i], "a direction is 1 or -1, and a scale is over 0"});
    }
    add("G-code template", template_problem(machine));
    if (machine.file_mode.empty())
        add("how bits are changed", "missing");
    if (machine.file_mode == "setup")
        for (auto &one : change_blockers(machine))
            result.push_back(std::move(one));
    if (!machine.space_failure.empty())
        add("air cut", machine.space_failure);
    else if (machine.air_cut == "outstanding")
        add("air cut", shared_failure(machine).value_or("not confirmed yet"));
    else if (machine.air_cut == "confirmed" && machine.air_cut_of != air_cut_key(machine)) // changed in its file
        add("air cut", "not confirmed for the values that it has now");
    return result;
}

std::string short_text(const std::vector<Blocker> &blocking) {
    if (blocking.empty())
        return {};
    const auto lacks = [&](const char *name) {
        return std::ranges::any_of(blocking, [&](const Blocker &one) { return one.name == name && one.reason == "missing"; });
    };
    const bool all = lacks("travel X") && lacks("travel Y") && lacks("travel Z");
    const std::size_t said = all ? 3 : 1;
    std::string result = all ? "travel missing" : words(blocking.front());
    if (blocking.size() > said)
        result += " and " + std::to_string(blocking.size() - said) + " more";
    return result;
}

Machines make_machines(const std::vector<ProfileFile> &space, const std::vector<ProfileFile> &member) {
    auto result = built_in();
    add_layer(result, space, MachineOwner::space);
    for (auto &one : result.machines)
        if (one.owner == MachineOwner::space)
            one.shared_as = content_of(one);
    const auto shared = result.machines;
    add_layer(result, member, MachineOwner::member);
    for (auto &one : result.machines)
        if (const auto *other = find(shared, one.id); other && one.owner == MachineOwner::member)
            take_failure(one, *other);
    return result;
}

std::optional<std::vector<ProfileFile>> read_machine_files(const std::string &folder) {
    return read_json_files(folder, "machines", "The file is too large for a machine profile.");
}

Machines load_machines(const std::string &space_folder, const std::string &member_folder, const ReadProfiles &read, std::chrono::milliseconds patience) {
    const auto files = [&](const std::string &folder) { return folder.empty() ? std::nullopt : read_in_time(read, folder, patience); };
    const auto space = files(space_folder), member = files(member_folder);
    auto result = make_machines(space.value_or(std::vector<ProfileFile>{}), member.value_or(std::vector<ProfileFile>{}));
    result.reached = space_folder.empty() || space.has_value();
    apply_held_back(member_folder, result.machines);
    return result;
}

const Machine *find(const std::vector<Machine> &machines, std::string_view id) {
    const auto found = std::ranges::find(machines, id, &Machine::id);
    return found == machines.end() ? nullptr : &*found;
}

std::vector<Machine> machines_in(const json::Value &args) {
    std::vector<Machine> result;
    if (const auto *given = args.member("machines"))
        for (const auto &one : *given->as<json::Array>())
            result.push_back(machine_of(one));
    return result;
}

Machine machine_of(const json::Value &value) {
    Machine result;
    result.id = text_of(value, "id");
    result.name = text_of(value, "name");
    for (std::size_t i = 0; i < AXES.size(); ++i)
        result.travel[i] = value_of(value.member("travel"), AXES[i]);
    result.feed_xy = value_of(value.member("maxFeed"), "xy");
    result.feed_z = value_of(value.member("maxFeed"), "z");
    result.acceleration = value_of(&value, "acceleration");
    const auto take = [](std::string &into, const json::Value &from, const char *name) {
        if (auto given = text_of(from, name); !given.empty())
            into = std::move(given);
    };
    if (const auto *spindle = value.member("spindle")) {
        result.lowest = value_of(spindle, "lowest");
        result.highest = value_of(spindle, "highest");
        take(result.control, *spindle, "control");
    }
    take(result.units, value, "units");
    take(result.file_mode, value, "fileMode");
    take(result.z_remeasure, value, "zRemeasure");
    take(result.bitsetter_start, value, "bitsetterStart");
    take(result.air_cut, value, "airCut");
    take(result.air_cut_of, value, "airCutOf");
    take(result.air_cut_test, value, "airCutTest");
    take(result.shared_as, value, "sharedAs");
    take(result.space_failure, value, "spaceFailure");
    result.space_failure_version = static_cast<int>(number_of(value, "spaceFailureVersion", 0));
    result.version = static_cast<int>(number_of(value, "version", 0));
    if (const auto *history = value.member("history"); history && history->as<json::Array>())
        for (const auto &one : *history->as<json::Array>())
            result.history.push_back(change_of(one));
    result.bitsetter = yes(value, "bitsetter", false);
    result.probe = yes(value, "probe", false);
    result.tapping = yes(value, "tapping", false);
    result.circuit_boards = yes(value, "circuitBoards", false);
    if (value.member("jumperHole"))
        result.jumper_hole = number_of(value, "jumperHole", 0);
    if (value.member("jumperPad"))
        result.jumper_pad = number_of(value, "jumperPad", 0);
    if (const auto *axes = value.member("axes"))
        for (std::size_t i = 0; i < AXES.size(); ++i)
            if (const auto *axis = axes->member(AXES[i]))
                result.axes[i] = {.direction = number_of(*axis, "direction", 1), .scale = number_of(*axis, "scale", 1)};
    if (const auto *given = value.member("template")) {
        result.dialect.name = text_of(*given, "name");
        result.dialect.extension = text_of(*given, "extension");
        take(result.dialect.controller, *given, "controller");
        if (const auto *commands = given->member("commands"); commands && commands->as<json::Array>())
            for (const auto &one : *commands->as<json::Array>())
                if (const auto *name = one.as<std::string>())
                    result.dialect.commands.push_back(*name);
        if (const auto *blocks = given->member("blocks"); blocks && blocks->as<json::Object>())
            for (const auto &[name, block] : *blocks->as<json::Object>())
                if (const auto *words = block.as<std::string>())
                    result.dialect.blocks.emplace(name, *words);
    }
    if (const auto *origins = value.member("origins"); origins && origins->as<json::Object>())
        for (const auto &[name, one] : *origins->as<json::Object>())
            result.origins.emplace(name, Origin{text_of(one, "origin"), text_of(one, "source"), text_of(one, "link"), text_of(one, "date")});
    return result;
}

json::Value to_json(const Machine &machine) {
    json::Object travel, feed, spindle;
    if (!machine.control.empty())
        spindle.emplace("control", text(machine.control));
    for (std::size_t i = 0; i < AXES.size(); ++i)
        put(travel, AXES[i], machine.travel[i]);
    put(feed, "xy", machine.feed_xy);
    put(feed, "z", machine.feed_z);
    put(spindle, "lowest", machine.lowest);
    put(spindle, "highest", machine.highest);
    const auto blocking = blockers(machine);
    json::Object result{{"id", text(machine.id)},
                        {"name", text(machine.name)},
                        {"travel", {std::move(travel)}},
                        {"maxFeed", {std::move(feed)}},
                        {"spindle", {std::move(spindle)}},
                        {"bitsetter", {machine.bitsetter}},
                        {"probe", {machine.probe}},
                        {"tapping", {machine.tapping}},
                        {"axes", axes_json(machine)},
                        {"template", template_json(machine.dialect)},
                        {"origins", origins_json(machine)},
                        {"owner", text(owner_name(machine.owner))},
                        {"file", text(machine.file)},
                        {"ready", {blocking.empty()}},
                        {"blocking", blocking_json(blocking)},
                        {"short", text(short_text(blocking))}};
    put(result, "acceleration", machine.acceleration);
    put(result, "jumperHole", machine.jumper_hole);
    put(result, "jumperPad", machine.jumper_pad);
    if (machine.circuit_boards)
        result.emplace("circuitBoards", json::Value{true});
    const auto say = [&](const char *name, const std::string &value) {
        if (!value.empty())
            result.emplace(name, text(value));
    };
    say("zRemeasure", machine.z_remeasure);
    say("bitsetterStart", machine.bitsetter_start);
    say("airCut", machine.air_cut);
    say("airCutOf", machine.air_cut_of);
    say("airCutTest", machine.air_cut_test);
    say("sharedAs", machine.shared_as);
    say("spaceFailure", machine.space_failure);
    if (machine.space_failure_version > 0)
        result.emplace("spaceFailureVersion", json::Value{static_cast<double>(machine.space_failure_version)});
    say("units", machine.units);
    say("fileMode", machine.file_mode);
    if (machine.version > 0)
        result.emplace("version", json::Value{static_cast<double>(machine.version)});
    if (!machine.history.empty())
        result.emplace("history", history_json(machine.history));
    return {std::move(result)};
}

json::Value to_json(const Machines &machines) {
    json::Array list, problems;
    for (const auto &machine : machines.machines)
        list.push_back(to_json(machine));
    for (const auto &faulty : machines.faulty)
        problems.push_back({json::Object{{"file", text(faulty.file)}, {"reason", text(faulty.reason)}}});
    return {json::Object{{"machines", {std::move(list)}}, {"problems", {std::move(problems)}}, {"reached", {machines.reached}}}};
}

} // namespace core::cam
