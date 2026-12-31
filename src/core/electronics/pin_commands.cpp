/**
 * @file
 * The commands of the pin map (R-ELEC-032, R-ELEC-033): a pin of a part to a pin of a controller, a name for the program, a preset, and
 * the lines of a pasted list. Each is one undo step, whatever it connects.
 */
#include "core/electronics/boards.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/model_parts.h"
#include "core/electronics/pin_assign.h"
#include "core/electronics/pin_list.h"
#include "core/electronics/pin_names.h"
#include "core/electronics/pins.h"
#include "core/electronics/presets.h"
#include "core/json_fields.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using json_fields::text_of;

/** Says at the end of a change how much is still to do on the boards (R-ELEC-032 C7). */
Applied with_count(Applied result) {
    if (auto notice = to_route_notice(result.model); !notice.empty())
        result.notices.push_back(std::move(notice));
    return result;
}

Outcome assign_pin(const Model &before, const json::Value &args) {
    const auto pin = text_of(args, "pin"), to = text_of(args, "to");
    Applied result{before, {}};
    adopt_parts(result.model);
    if (to.empty()) {
        if (auto refused = unassign(result, pin))
            return *refused;
        result.name = PinBook(result.model).said(pin);
        return result;
    }
    const auto made = assign(result, pin, to);
    if (const auto *refused = std::get_if<Refusal>(&made))
        return *refused;
    const PinBook book(result.model);
    const auto &on = std::get<std::string>(made);
    result.name = std::string(designator_of(pin)) + " " + book.label(pin) + " to " +
                  (book.programmed(on) ? std::string() : std::string(designator_of(on)) + " ") + book.label(on);
    return result.notices.empty() ? std::move(result) : with_count(std::move(result));
}

Outcome name_pin(const Model &before, const json::Value &args) {
    const auto pin = text_of(args, "pin"), typed = text_of(args, "name");
    Applied result{before, {}};
    adopt_parts(result.model);
    auto netlist = netlist_to_change(result.model);
    if (!has_pin(netlist, pin))
        return Refusal{"The circuit has no pin " + pin + "."};
    {
        const PinBook book(result.model);
        if (!book.programmed(pin))
            return Refusal{book.said(pin) + " is no pin that a program can use, so it has no name in one."};
        result.name = book.label(pin);
    }
    std::erase_if(netlist.names, [&](const CodeName &name) { return name.pin == pin; });
    if (!typed.empty()) {
        const auto name = code_name(typed);
        if (name.empty())
            return Refusal{"A name in a program needs a letter from A to Z or a digit."};
        netlist.names.push_back({.pin = pin, .name = name});
        result.name += " as " + name;
    }
    return keep_netlist(std::move(result), std::move(netlist));
}

Outcome use_preset(const Model &before, const json::Value &args) {
    const auto *preset = preset_named(text_of(args, "preset"));
    if (!preset)
        return Refusal{"There is no preset `" + text_of(args, "preset") + "`."};
    Applied result{before, preset->name};
    adopt_parts(result.model);
    if (auto refused = apply_preset(result, *preset, text_of(args, "controller")))
        return *refused;
    return with_count(std::move(result));
}

Outcome add_pin_list(const Model &before, const json::Value &args) {
    std::vector<std::size_t> chosen;
    if (const auto *lines = args.member("lines"))
        for (const auto &one : *lines->as<json::Array>())
            chosen.push_back(static_cast<std::size_t>(*one.as<double>()));
    Applied result{before, {}};
    adopt_parts(result.model);
    auto list = read_pin_list(result.model, text_of(args, "text"), chosen);
    if (!list.problem.empty())
        return Refusal{list.problem};
    const auto bad = std::ranges::find_if(list.lines, [](const PinLine &line) { return !line.reason.empty(); });
    const auto good = std::size_t(std::ranges::count_if(list.lines, [](const PinLine &line) { return line.reason.empty(); }));
    if (bad != list.lines.end() && (good == 0 || !chosen.empty()))
        return Refusal{"Line " + std::to_string(bad->number) + ": " + bad->reason};
    result.model = std::move(list.model);
    result.name = good == 1 ? "1 connection" : std::to_string(good) + " connections";
    return with_count(std::move(result));
}

} // namespace

std::vector<Command> pin_commands() {
    return {{"assign_pin", &assign_pin}, {"name_pin", &name_pin}, {"apply_preset", &use_preset}, {"add_pin_list", &add_pin_list}};
}

} // namespace core::electronics
