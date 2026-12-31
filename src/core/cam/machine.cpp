#include "core/cam/machine.h"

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

/** The blocks of a template, and the places in them that the post fills in (R-CAM-025 C1, C3). */
constexpr std::array<std::string_view, 6> BLOCKS{"start", "end", "spindle_start", "spindle_stop", "bit_change", "probe"};
constexpr std::array<std::string_view, 7> PLACES{"tool_number", "tool_name", "spindle_speed", "safe_height", "program_name", "units", "wait_time"};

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

/** Why the text of a block cannot be used: a named place that nobody fills in, or a brace that is not closed. */
std::optional<std::string> block_problem(const std::string &name, std::string_view text) {
    std::size_t line = 1;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto where = [&] { return "the block `" + name + "`, line " + std::to_string(line); };
        if (text[i] == '\n')
            ++line;
        if (text[i] == '}')
            return where() + ", has a } without a {";
        if (text[i] != '{')
            continue;
        const auto end = text.find_first_of("{}\n", i + 1);
        if (end == std::string_view::npos || text[end] != '}')
            return where() + ", has a { without a }";
        const auto place = text.substr(i + 1, end - i - 1);
        if (std::ranges::find(PLACES, place) == PLACES.end())
            return where() + ", has an unknown place {" + std::string(place) + "}";
        i = end;
    }
    return {};
}

std::string block_of(const Template &dialect, std::string_view name) {
    const auto found = dialect.blocks.find(name);
    return found == dialect.blocks.end() ? std::string() : found->second;
}

bool blank(std::string_view text) { return text.find_first_not_of(" \t\r\n") == std::string_view::npos; }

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
    return {json::Object{{"name", text(dialect.name)}, {"extension", text(dialect.extension)}, {"blocks", {std::move(blocks)}}}};
}

json::Value origins_json(const Machine &machine) {
    json::Object origins;
    for (const auto &[name, one] : machine.origins)
        origins.emplace(name, json::Value{json::Object{{"origin", text(one.origin)}, {"source", text(one.source)}, {"link", text(one.link)}, {"date", text(one.date)}}});
    return {std::move(origins)};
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

std::optional<std::string> template_problem(const Template &dialect) {
    if (blank(dialect.extension))
        return "the file extension is missing";
    for (const auto &[name, block] : dialect.blocks) {
        if (std::ranges::find(BLOCKS, name) == BLOCKS.end())
            return "the block `" + name + "` is unknown";
        if (auto problem = block_problem(name, block))
            return problem;
    }
    for (const auto *name : {"start", "end"})
        if (blank(block_of(dialect, name)))
            return "the block `" + std::string(name) + "` is empty";
    return {};
}

std::vector<Blocker> blockers(const Machine &machine) {
    std::vector<Blocker> result;
    const auto add = [&](std::string name, std::optional<std::string> reason) {
        if (reason)
            result.push_back({std::move(name), *std::move(reason)});
    };
    for (std::size_t i = 0; i < machine.travel.size(); ++i)
        add(std::string("travel ") + AXIS_NAMES[i], fault(machine.travel[i]));
    add("highest feed X and Y", fault(machine.feed_xy));
    add("highest feed Z", fault(machine.feed_z));
    add("spindle range", spindle_fault(machine));
    add("G-code template", template_problem(machine.dialect));
    if (machine.file_mode == "setup" && blank(block_of(machine.dialect, "bit_change"))) // R-CAM-004 C3
        add("bit-change block", "missing");
    if (machine.air_cut == "outstanding")
        add("air cut", "not confirmed yet");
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
    add_layer(result, member, MachineOwner::member);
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
    take(result.air_cut, value, "airCut");
    result.bitsetter = yes(value, "bitsetter", false);
    result.probe = yes(value, "probe", false);
    result.tapping = yes(value, "tapping", false);
    if (const auto *axes = value.member("axes"))
        for (std::size_t i = 0; i < AXES.size(); ++i)
            if (const auto *axis = axes->member(AXES[i]))
                result.axes[i] = {.direction = number_of(*axis, "direction", 1), .scale = number_of(*axis, "scale", 1)};
    if (const auto *given = value.member("template")) {
        result.dialect.name = text_of(*given, "name");
        result.dialect.extension = text_of(*given, "extension");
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
    json::Object travel, feed, spindle{{"control", text(machine.control)}};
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
                        {"units", text(machine.units)},
                        {"fileMode", text(machine.file_mode)},
                        {"zRemeasure", text(machine.z_remeasure)},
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
    if (!machine.air_cut.empty())
        result.emplace("airCut", text(machine.air_cut));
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
