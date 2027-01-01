#include "core/cam/machine_setup.h"

#include "core/cam/gcode_template.h"
#include "core/stock/library.h"
#include "core/units.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

constexpr const char *HERE = "Machine setup";

/** A number of a machine that somebody types. */
struct Number {
    std::string_view field;
    const char *name;
    std::string_view group; ///< Under which `origins` has where it is from, when that has no line of its own.
    enum class Kind { travel, feed, speed, pad } kind;
    Value &(*of)(Machine &);
    const char *measure; ///< What to do to find it out.
};

constexpr const char *JOG = "Move to one end, set the position to zero, move to the other end and type what you read.";
constexpr const char *FEED = "Look for the highest feed in the manual of the machine or in the settings of its controller.";
constexpr const char *SPEED = "It is on the plate of the spindle or in its manual.";

constexpr const char *HOLE = "Drill a hole in a piece of waste and try the wire.";
constexpr const char *PAD = "Mill a pad of this size and look at the copper left around its hole.";

constexpr std::array<Number, 9> NUMBERS{{
    {"travel.x", "travel X", "travel", Number::Kind::travel, [](Machine &m) -> Value & { return m.travel[0]; }, JOG},
    {"travel.y", "travel Y", "travel", Number::Kind::travel, [](Machine &m) -> Value & { return m.travel[1]; }, JOG},
    {"travel.z", "travel Z", "travel", Number::Kind::travel, [](Machine &m) -> Value & { return m.travel[2]; }, JOG},
    {"feed.xy", "highest feed X and Y", "maxFeed", Number::Kind::feed, [](Machine &m) -> Value & { return m.feed_xy; }, FEED},
    {"feed.z", "highest feed Z", "maxFeed", Number::Kind::feed, [](Machine &m) -> Value & { return m.feed_z; }, FEED},
    {"spindle.lowest", "lowest spindle speed", "spindle", Number::Kind::speed, [](Machine &m) -> Value & { return m.lowest; }, SPEED},
    {"spindle.highest", "highest spindle speed", "spindle", Number::Kind::speed, [](Machine &m) -> Value & { return m.highest; }, SPEED},
    {"jumperHole", "hole of a jumper", "jumperHole", Number::Kind::pad, [](Machine &m) -> Value & { return m.jumper_hole; }, HOLE},
    {"jumperPad", "pad of a jumper", "jumperPad", Number::Kind::pad, [](Machine &m) -> Value & { return m.jumper_pad; }, PAD},
}};

const Value &value_in(const Machine &machine, const Number &number) { return number.of(const_cast<Machine &>(machine)); } // it only looks

struct Choice {
    std::string_view id;
    const char *text;
};

/** Something that somebody chooses. */
struct Question {
    std::string_view field;
    const char *name;
    std::string Machine::*of;
    std::vector<Choice> choices;
};

const std::vector<Question> &questions() {
    static const std::vector<Question> all{
        {"units", "units", &Machine::units, {{"mm", "Millimetres"}, {"in", "Inches"}}},
        {"spindle.control", "who starts the spindle", &Machine::control, {{"gcode", "The G-code"}, {"hand", "I switch it by hand"}}},
        {"fileMode", "how bits are changed", &Machine::file_mode, {{"setup", "During the job"}, {"bit", "One file per bit"}}},
        {"zRemeasure", "how Z is measured after a bit change", &Machine::z_remeasure, {{"bitsetter", "Bitsetter"}, {"probe", "Probe"}, {"hand", "I touch off by hand"}}},
        {"bitsetterStart", "who starts the bitsetter", &Machine::bitsetter_start, {{"gcode", "The bit-change commands"}, {"controller", "The controller, by itself"}}},
    };
    return all;
}

Units units_of(const Machine &machine) { return machine.units == "in" ? Units::inch_decimals : Units::mm; }

std::string with_unit(const Machine &machine, double length) { return show_length(length, {units_of(machine), true}).text + (machine.units == "in" ? " in" : " mm"); }

std::string shown(const Machine &machine, const Number &number, const Value &value) {
    if (!value)
        return {};
    if (!std::isfinite(*value))
        return "not a number";
    if (number.kind == Number::Kind::speed)
        return stock::decimals(*value) + " rpm";
    return with_unit(machine, *value) + (number.kind == Number::Kind::feed ? "/min" : "");
}

// trace: R-CAM-029.C6
std::string in_other_units(const Machine &machine, const Number &number, const Value &value) {
    if (!value || !std::isfinite(*value) || number.kind == Number::Kind::speed)
        return {};
    const bool inch = machine.units == "in";
    const auto other = inch ? stock::decimals(*value) + " mm" : show_length(*value, {Units::inch_decimals, true}).text + " in";
    return other + (number.kind == Number::Kind::feed ? "/min" : "");
}

std::string trimmed(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    return first == std::string_view::npos ? std::string() : std::string(text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1));
}

// trace: R-CAM-029.C5
std::string range_of(Number::Kind kind) {
    if (kind == Number::Kind::travel)
        return "Travel is from 10 to 5000 mm (0.394 to 196.85 in).";
    if (kind == Number::Kind::feed)
        return "A highest feed is from 1 to 50000 mm/min (0.039 to 1968.504 in/min).";
    if (kind == Number::Kind::pad)
        return "The holes and pads of a jumper are from 0.3 to 6 mm (0.012 to 0.236 in).";
    return "The speed of a spindle is from 100 to 100000 rpm.";
}

/** A speed, also as `12,000 rpm`. */
Value speed_in(std::string text) {
    if (text.ends_with("rpm"))
        text = trimmed(std::string_view(text).substr(0, text.size() - 3));
    for (auto at = text.find(','); at != std::string::npos; at = text.find(',', at)) {
        const auto next = text.find(',', at + 1);
        if ((next == std::string::npos ? text.size() : next) - at != 4)
            return {}; // a comma that does not part thousands
        text.erase(at, 1);
    }
    double value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return error == std::errc() && end == text.data() + text.size() ? Value(value) : Value();
}

std::variant<double, std::string> read_number(const Machine &machine, const Number &number, std::string text) {
    using Kind = Number::Kind;
    double value = 0;
    if (number.kind == Kind::speed) {
        const auto speed = speed_in(text);
        if (!speed)
            return "Type a speed such as 12000. " + range_of(number.kind);
        value = *speed;
    } else {
        if (number.kind == Kind::feed && text.ends_with("/min"))
            text = trimmed(std::string_view(text).substr(0, text.size() - 4));
        const auto read = read_length(text, units_of(machine));
        if (const auto *no = std::get_if<NotALength>(&read))
            return no->reason + " " + range_of(number.kind);
        value = std::get<double>(read);
    }
    const double least = number.kind == Kind::travel ? LEAST_TRAVEL : number.kind == Kind::feed ? LEAST_FEED : number.kind == Kind::pad ? 0.3 : 100;
    const double most = number.kind == Kind::travel ? MOST_TRAVEL : number.kind == Kind::feed ? MOST_FEED : number.kind == Kind::pad ? 6 : 100000;
    if (!(value >= least && value <= most))
        return range_of(number.kind);
    return value;
}

/** Where a value is from; its own line counts more than that of its group. */
const Origin *origin_of(const Machine &machine, const Number &number) {
    auto found = machine.origins.find(number.field);
    if (found == machine.origins.end())
        found = machine.origins.find(number.group);
    return found == machine.origins.end() ? nullptr : &found->second;
}

/** That in a sentence. A value that a maker published was never measured on the machine of this space, and it says so. */
std::string note_of(const Machine &machine, const Number &number) {
    if (!value_in(machine, number))
        return {};
    const auto *origin = origin_of(machine, number);
    if (!origin)
        return "Nobody noted where this value is from.";
    if (origin->origin == "published")
        return "Published value, not measured on this machine: " + origin->source + (origin->date.empty() ? "" : " (looked up " + origin->date + ")") + ".";
    return (origin->origin == "measured" ? "Typed in as measured" : origin->source.empty() ? "Typed in" : origin->source) + (origin->date.empty() ? "" : ", " + origin->date) + ".";
}

void outdate_test(Machine &machine, const std::string &before) {
    if (air_cut_key(machine) == before)
        return;
    machine.air_cut = "outstanding";
    machine.air_cut_of.clear();
    machine.air_cut_test.clear();
}

std::string text_for(const Question &question, std::string_view id) {
    const auto found = std::ranges::find(question.choices, id, &Choice::id);
    return found == question.choices.end() ? std::string(id) : std::string(found->text);
}

/** Which field a value that blocks a machine is asked in. */
OpenValue open_value(const Machine &machine, const Blocker &one) {
    const auto text = short_text({one});
    for (const auto &number : NUMBERS)
        if (one.name == number.name)
            return {.step = 2, .field = std::string(number.field), .text = text};
    if (one.name == "spindle range")
        return {.step = 3, .field = machine.lowest && one.reason.find("highest speed") == 0 ? "spindle.highest" : "spindle.lowest", .text = text};
    for (const auto &question : questions())
        if (one.name == question.name)
            return {.step = question.field == "units" ? 2 : question.field == "spindle.control" ? 3 : 4, .field = std::string(question.field), .text = text};
    if (one.name == "bit-change block" || one.name == "G-code template")
        return {.step = 4, .field = "commands", .text = text, .stops = false};
    return {.step = 5, .field = one.name == "air cut" ? "airCut" : "", .text = text, .stops = false};
}

json::Value text(std::string value) { return {std::move(value)}; }

/** The lines of a block as they are in the template. */
std::string block_of(const Machine &machine, const std::string &name) {
    const auto found = machine.dialect.blocks.find(name);
    return found == machine.dialect.blocks.end() ? std::string() : found->second;
}

} // namespace

// trace: R-CAM-029.C2, R-CAM-029.C3
Machine generic_machine() {
    Machine machine;
    machine.dialect = {.name = "generic", .extension = "nc", .blocks = {{"start", "G90 G94 G17\nG54"}, {"end", "M5\nG0 Z{safe_height}\nM2"}, {"spindle_start", "M3 S{spindle_speed}\nG4 P{wait_time}"}, {"spindle_stop", "M5"}, {"bit_change", ""}}};
    machine.air_cut = "outstanding";
    machine.owner = MachineOwner::member;
    return machine;
}

// trace: R-CAM-029.C4
Machine copy_of(const Machine &machine) {
    auto result = machine;
    result.id.clear();
    result.file.clear();
    result.owner = MachineOwner::member;
    result.travel = {};
    result.circuit_boards = false; // two marked ones would have to be asked about
    result.axes = {}; // which way a motor turns and how far is only true of that one
    std::erase_if(result.origins, [](const auto &one) { return one.first.starts_with("travel"); });
    for (auto &[name, origin] : result.origins)
        if (origin.origin != "published")
            origin = {.origin = "not_set", .source = "Copied from " + machine.name, .link = {}, .date = origin.date};
    result.air_cut = "outstanding";
    result.air_cut_of.clear();
    result.air_cut_test.clear();
    result.shared_as.clear();
    result.space_failure.clear();
    result.space_failure_version = 0;
    result.version = 0;
    result.history.clear();
    return result;
}

std::optional<std::string> set_value(Machine &machine, std::string_view field, const std::string &typed, const std::string &date) {
    const auto before = air_cut_key(machine);
    const auto value = trimmed(typed);
    if (field == "name") {
        machine.name = value;
        return std::nullopt;
    }
    if (field == "probe") {
        machine.probe = value == "yes";
        return std::nullopt;
    }
    if (field == "circuitBoards") { // trace: R-CAM-038.C2
        machine.circuit_boards = value == "yes";
        return std::nullopt;
    }
    for (const auto &number : NUMBERS) {
        if (number.field != field)
            continue;
        auto &place = number.of(machine);
        if (value == shown(machine, number, place))
            return std::nullopt; // only looked at: where it is from stays true
        if (value.empty()) {
            place.reset();
            machine.origins.erase(std::string(field));
        } else {
            const auto read = read_number(machine, number, value);
            if (const auto *problem = std::get_if<std::string>(&read))
                return *problem;
            place = std::get<double>(read);
            const bool travel = number.kind == Number::Kind::travel;
            machine.origins.insert_or_assign(std::string(field), Origin{.origin = travel ? "measured" : "not_set", .source = std::string(travel ? "" : "Typed in: ") + HERE, .link = {}, .date = date});
        }
        outdate_test(machine, before);
        return std::nullopt;
    }
    for (const auto &question : questions()) {
        if (question.field != field)
            continue;
        if (!value.empty() && std::ranges::find(question.choices, value, &Choice::id) == question.choices.end())
            return "There is no choice \"" + value + "\" for " + question.name + ".";
        machine.*question.of = value;
        if (field == "zRemeasure" && value == "bitsetter")
            machine.bitsetter = true;
        if (field == "zRemeasure" && value == "probe")
            machine.probe = true;
        outdate_test(machine, before);
        return std::nullopt;
    }
    return "A machine has no value " + std::string(field) + ".";
}

// trace: R-CAM-029.C7
std::vector<OpenValue> open_values(const Machine &machine) {
    std::vector<OpenValue> result;
    if (trimmed(machine.name).empty())
        result.push_back({.step = 1, .field = "name", .text = "name missing"});
    for (const auto &one : blockers(machine))
        result.push_back(open_value(machine, one));
    std::ranges::stable_sort(result, {}, [](const OpenValue &one) { return one.step * 2 + (one.stops ? 0 : 1); }); // what can wait comes last in its step
    return result;
}

// trace: R-CAM-029.C12
std::vector<std::array<std::string, 3>> differences(const Machine &old, const Machine &now) {
    std::vector<std::array<std::string, 3>> result;
    const auto say = [&](std::string what, std::string was, std::string is) {
        if (was != is)
            result.push_back({std::move(what), std::move(was), std::move(is)});
    };
    say("name", old.name, now.name);
    for (const auto &number : NUMBERS)
        if (value_in(old, number) != value_in(now, number))
            say(number.name, shown(now, number, value_in(old, number)), shown(now, number, value_in(now, number)));
    for (const auto &question : questions())
        say(question.name, text_for(question, old.*question.of), text_for(question, now.*question.of));
    const auto yes = [](bool is) { return std::string(is ? "Yes" : "No"); };
    say("probe", yes(old.probe), yes(now.probe));
    say("for circuit boards", yes(old.circuit_boards), yes(now.circuit_boards));
    say("bitsetter", yes(old.bitsetter), yes(now.bitsetter));
    say("tapping", yes(old.tapping), yes(now.tapping));
    for (std::size_t i = 0; i < now.axes.size(); ++i) {
        const auto axis = std::string(1, "XYZ"[i]);
        say("direction of " + axis, old.axes[i].direction < 0 ? "reversed" : "usual", now.axes[i].direction < 0 ? "reversed" : "usual");
        const auto scale = [](double value) { return std::to_string(value); };
        say("scale of " + axis, scale(old.axes[i].scale), scale(now.axes[i].scale));
    }
    say("acceleration", old.acceleration ? stock::decimals(*old.acceleration) + " mm/s\xC2\xB2" : "", now.acceleration ? stock::decimals(*now.acceleration) + " mm/s\xC2\xB2" : "");
    say("file extension", old.dialect.extension, now.dialect.extension);
    say("controller", old.dialect.controller, now.dialect.controller);
    auto names = old.dialect.blocks;
    names.insert(now.dialect.blocks.begin(), now.dialect.blocks.end());
    for (const auto &[name, unused] : names)
        say("commands `" + name + "`", block_of(old, name), block_of(now, name));
    return result;
}

json::Value setup_json(const Machine &machine) {
    const auto choice_of = [](const std::string &id, const std::string &words) { return json::Value{json::Object{{"id", text(id)}, {"text", text(words)}}}; };
    json::Object fields;
    fields.emplace("name", json::Value{json::Object{{"text", text(machine.name)}}});
    for (const auto &number : NUMBERS) {
        const auto &value = value_in(machine, number);
        fields.emplace(std::string(number.field), json::Value{json::Object{{"text", text(shown(machine, number, value))}, {"other", text(in_other_units(machine, number, value))}, {"note", text(note_of(machine, number))}, {"measure", text(number.measure)}}});
    }
    for (const auto &question : questions()) {
        json::Array choices;
        for (const auto &choice : question.choices)
            choices.push_back(choice_of(std::string(choice.id), choice.text));
        fields.emplace(std::string(question.field), json::Value{json::Object{{"text", text(machine.*question.of)}, {"choices", {std::move(choices)}}}});
    }
    for (const auto &[field, is] : {std::pair{"probe", machine.probe}, std::pair{"circuitBoards", machine.circuit_boards}})
        fields.emplace(field, json::Value{json::Object{{"text", text(is ? "yes" : "no")}, {"choices", {json::Array{choice_of("yes", "Yes"), choice_of("no", "No")}}}}});
    json::Array open;
    for (const auto &one : open_values(machine))
        open.push_back({json::Object{{"step", {static_cast<double>(one.step)}}, {"field", text(one.field)}, {"text", text(one.text)}, {"stops", {one.stops}}}});
    return {json::Object{{"machine", to_json(machine)}, {"fields", {std::move(fields)}}, {"open", {std::move(open)}}, {"commands", text(has_block(machine.dialect, "bit_change") ? block_of(machine, "bit_change") : std::string())}}};
}

} // namespace core::cam
