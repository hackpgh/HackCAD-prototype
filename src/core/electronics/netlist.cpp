#include "core/electronics/netlist.h"

#include "core/electronics/cables.h"

#include "core/json_fields.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::joined;
using json_fields::others;
using json_fields::text_of;

/** A rating as its key and where the ratings keep it, in the order of R-ELEC-001 C2. */
struct NumberRating {
    const char *key;
    std::optional<double> Ratings::*field;
};
struct FlagRating {
    const char *key;
    std::optional<bool> Ratings::*field;
};

constexpr std::array NUMBER_RATINGS{NumberRating{"logic_voltage", &Ratings::logic_voltage},
                                    NumberRating{"max_pin_current", &Ratings::max_pin_current},
                                    NumberRating{"forward_voltage", &Ratings::forward_voltage},
                                    NumberRating{"forward_current", &Ratings::forward_current},
                                    NumberRating{"voltage_rating", &Ratings::voltage_rating}};
constexpr std::array FLAG_RATINGS{FlagRating{"inductive", &Ratings::inductive}, FlagRating{"polarity", &Ratings::polarity}};

bool is_letter(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
bool is_digit(char c) { return c >= '0' && c <= '9'; }

/** The number after a prefix in a designator, such as 12 in `R12`; nothing when the designator is not the prefix and a number. */
std::optional<std::size_t> number_after(std::string_view designator, std::string_view prefix) {
    if (!designator.starts_with(prefix) || designator.size() == prefix.size() || designator.size() > prefix.size() + 6)
        return std::nullopt;
    const auto digits = designator.substr(prefix.size());
    if (digits.front() == '0' || !std::all_of(digits.begin(), digits.end(), is_digit))
        return std::nullopt;
    return std::stoul(std::string(digits));
}

json::Value pin_json(const Pin &pin) {
    return {json::Object{{"number", {pin.number}}, {"name", {pin.name}}, {"role", {pin.role}}}};
}

} // namespace

std::string shown_name(const Net &net) {
    if (!net.name.empty())
        return net.name;
    const auto dash = net.id.rfind('-');
    return "N" + (dash == std::string::npos ? net.id : net.id.substr(dash + 1));
}

std::string shown_name(const Netlist &netlist, const std::string &net) {
    const auto found = std::find_if(netlist.nets.begin(), netlist.nets.end(), [&](const Net &one) { return one.id == net; });
    return found == netlist.nets.end() ? net : shown_name(*found);
}

std::size_t connections(const Net &net) { return net.pins.empty() ? 0 : net.pins.size() - 1; }

std::size_t connections(const Netlist &netlist) {
    std::size_t total = 0;
    for (const auto &net : netlist.nets)
        total += connections(net);
    return total;
}

const Part *part_named(const Netlist &netlist, std::string_view designator) {
    const auto found = std::find_if(netlist.parts.begin(), netlist.parts.end(), [&](const auto &part) { return part.designator == designator; });
    return found == netlist.parts.end() ? nullptr : &*found;
}

std::string_view designator_of(std::string_view pin) { return pin.substr(0, pin.find('.')); }

std::string_view number_of_pin(std::string_view pin) {
    const auto dot = pin.find('.');
    return dot == std::string_view::npos ? std::string_view() : pin.substr(dot + 1);
}

void erase_part(Netlist &netlist, const std::string &designator) {
    const auto of_it = [&](const std::string &pin) { return designator_of(pin) == designator; };
    std::erase_if(netlist.parts, [&](const Part &part) { return part.designator == designator; });
    for (auto &net : netlist.nets)
        std::erase_if(net.pins, of_it);
    std::erase_if(netlist.nets, [](const Net &net) { return net.name.empty() && net.pins.empty(); });
    std::erase_if(netlist.wires, [&](const LooseWire &wire) { return of_it(wire.from) || of_it(wire.to); });
    std::erase_if(netlist.cables, [&](const Cable &cable) { return of_it(cable.from) || of_it(cable.to); });
    std::erase_if(netlist.names, [&](const CodeName &one) { return of_it(one.pin); });
}

std::optional<std::string> code_name_problem(std::string_view name) {
    const auto fits = [](char c) { return (c >= 'A' && c <= 'Z') || is_digit(c) || c == '_'; };
    if (name.empty() || name.size() > LONGEST_NAME || !is_letter(name.front()) || !std::all_of(name.begin(), name.end(), fits))
        return "a name in a program has capitals, digits and _, and begins with a letter: " + std::string(name);
    return std::nullopt;
}

const Net *largest_net(const Netlist &netlist, std::string_view role) {
    const Net *best = nullptr;
    for (const auto &net : netlist.nets)
        if (net.role == role && (!best || net.pins.size() > best->pins.size()))
            best = &net;
    return best;
}

const Net *net_of(const Netlist &netlist, std::string_view pin) {
    for (const auto &net : netlist.nets)
        if (std::find(net.pins.begin(), net.pins.end(), pin) != net.pins.end())
            return &net;
    return nullptr;
}

bool has_pin(const Netlist &netlist, std::string_view pin) {
    const auto dot = pin.find('.');
    const auto *part = dot == std::string_view::npos ? nullptr : part_named(netlist, pin.substr(0, dot));
    return part && std::any_of(part->pins.begin(), part->pins.end(), [&](const auto &one) { return one.number == pin.substr(dot + 1); });
}

std::string free_designator(const Netlist &netlist, std::string_view prefix) {
    std::set<std::size_t> taken;
    for (const auto &part : netlist.parts)
        if (const auto number = number_after(part.designator, prefix))
            taken.insert(*number);
    std::size_t number = 1;
    while (taken.contains(number))
        ++number;
    return std::string(prefix) + std::to_string(number);
}

std::optional<std::string> prefix_problem(std::string_view prefix) {
    if (prefix.empty() || prefix.size() > 8 || !std::all_of(prefix.begin(), prefix.end(), is_letter))
        return "a prefix is 1 to 8 letters, such as R or LDR: " + std::string(prefix);
    return std::nullopt;
}

std::optional<std::string> pin_problem(std::string_view number) {
    const auto fits = [](char c) { return is_letter(c) || is_digit(c) || c == '+' || c == '-' || c == '_'; };
    if (number.empty() || number.size() > 16 || !std::all_of(number.begin(), number.end(), fits))
        return "a pin number is 1 to 16 letters, digits, +, - or _, such as 1 or D9: " + std::string(number);
    return std::nullopt;
}

json::Value text_list(const std::vector<std::string> &texts) {
    json::Array list;
    for (const auto &text : texts)
        list.push_back({text});
    return {std::move(list)};
}

json::Object ratings_json(const Ratings &ratings) {
    json::Object result;
    for (const auto &[key, field] : NUMBER_RATINGS)
        result.emplace(key, (ratings.*field) ? json::Value{*(ratings.*field)} : json::Value{});
    for (const auto &[key, field] : FLAG_RATINGS)
        result.emplace(key, (ratings.*field) ? json::Value{*(ratings.*field)} : json::Value{});
    return result;
}

Ratings ratings_of(const json::Value *value) {
    Ratings ratings;
    for (const auto &[key, field] : NUMBER_RATINGS)
        if (const auto *found = value ? value->member(key) : nullptr; found && found->as<double>())
            ratings.*field = *found->as<double>();
    for (const auto &[key, field] : FLAG_RATINGS)
        if (const auto *found = value ? value->member(key) : nullptr; found && found->as<bool>())
            ratings.*field = *found->as<bool>();
    return ratings;
}

std::vector<Pin> pins_of(const json::Value *value) {
    std::vector<Pin> pins;
    if (const auto *list = value ? value->as<json::Array>() : nullptr)
        for (const auto &one : *list)
            pins.push_back({.number = text_of(one, "number"), .name = text_of(one, "name"), .role = text_of(one, "role")});
    return pins;
}

json::Value to_json(const Netlist &netlist) {
    json::Array parts, nets;
    for (const auto &part : netlist.parts) {
        json::Array pins;
        for (const auto &pin : part.pins)
            pins.push_back(pin_json(pin));
        json::Object fields{{"designator", {part.designator}}, {"prefix", {part.prefix}},    {"library", {part.library}},
                            {"value", {part.value}},           {"pins", {std::move(pins)}}, {"ratings", {ratings_json(part.ratings)}}};
        if (!part.body.empty())
            fields.emplace("body", part.body);
        parts.push_back(joined(part.unknown, std::move(fields)));
    }
    for (const auto &net : netlist.nets)
        nets.push_back(joined(net.unknown, {{"id", {net.id}}, {"name", {net.name}}, {"role", {net.role}}, {"pins", text_list(net.pins)}}));
    json::Object fields{{"id", {netlist.id}}, {"parts", {std::move(parts)}}, {"nets", {std::move(nets)}}};
    json::Array wires, names;
    for (const auto &wire : netlist.wires) {
        json::Object one{{"from", {wire.from}}, {"to", {wire.to}}};
        if (wire.length)
            one.emplace("length", *wire.length);
        wires.push_back({std::move(one)});
    }
    for (const auto &one : netlist.names)
        names.push_back({json::Object{{"pin", {one.pin}}, {"name", {one.name}}}});
    if (!wires.empty())
        fields.emplace("wires", std::move(wires));
    if (!names.empty())
        fields.emplace("names", std::move(names));
    if (!netlist.cables.empty())
        fields.emplace("cables", cables_json(netlist.cables));
    return joined(netlist.unknown, std::move(fields));
}

std::variant<Netlist, Refusal> netlist_of(const json::Value &value) {
    Netlist netlist{.id = text_of(value, "id"), .parts = {}, .nets = {}, .unknown = others(value, {"id", "parts", "nets", "wires", "names", "cables"})};
    const auto *parts = value.member("parts")->as<json::Array>();
    const auto *nets = value.member("nets")->as<json::Array>();
    if (parts->size() > MOST_PARTS || nets->size() > MOST_NETS)
        return Refusal{"The netlist has more than " + std::to_string(MOST_PARTS) + " parts or " + std::to_string(MOST_NETS) + " nets."};
    for (const auto &one : *parts) {
        const auto *pins = one.member("pins");
        if (pins->as<json::Array>()->size() > MOST_PINS)
            return Refusal{"A part of the netlist has more than " + std::to_string(MOST_PINS) + " pins: " + text_of(one, "designator")};
        netlist.parts.push_back({.designator = text_of(one, "designator"),
                                 .prefix = text_of(one, "prefix"),
                                 .library = text_of(one, "library"),
                                 .value = text_of(one, "value"),
                                 .pins = pins_of(pins),
                                 .ratings = ratings_of(one.member("ratings")),
                                 .body = text_of(one, "body"),
                                 .unknown = others(one, {"designator", "prefix", "library", "value", "pins", "ratings", "body"})});
    }
    for (const auto &one : *nets) {
        Net net{.id = text_of(one, "id"), .name = text_of(one, "name"), .role = text_of(one, "role"), .pins = {},
                .unknown = others(one, {"id", "name", "role", "pins"})};
        for (const auto &pin : *one.member("pins")->as<json::Array>())
            net.pins.push_back(*pin.as<std::string>());
        netlist.nets.push_back(std::move(net));
    }
    if (const auto *wires = value.member("wires"))
        for (const auto &one : *wires->as<json::Array>())
            netlist.wires.push_back({.from = text_of(one, "from"), .to = text_of(one, "to"), .length = one.member("length") ? std::optional(json_fields::number_of(one, "length", 0)) : std::nullopt});
    if (const auto *names = value.member("names"))
        for (const auto &one : *names->as<json::Array>())
            netlist.names.push_back({.pin = text_of(one, "pin"), .name = text_of(one, "name")});
    netlist.cables = cables_of(value.member("cables"));
    if (auto refused = check(netlist))
        return *refused;
    return netlist;
}

/** What check() says of the wires and the names in a program, whose pins are among `pins`. */
static std::optional<Refusal> check_wires(const Netlist &netlist, const std::set<std::string, std::less<>> &pins) {
    if (netlist.wires.size() > MOST_NETS || netlist.names.size() > MOST_NETS)
        return Refusal{"The netlist has more than " + std::to_string(MOST_NETS) + " wires or names."};
    std::set<std::pair<std::string, std::string>> between;
    for (const auto &wire : netlist.wires) {
        if (!pins.contains(wire.from) || !pins.contains(wire.to) || wire.from == wire.to || !between.insert(std::minmax(wire.from, wire.to)).second)
            return Refusal{"The netlist has a wire twice, or one that does not join two pins: " + wire.from + " to " + wire.to};
        if (wire.length && !(*wire.length > 0 && *wire.length <= LONGEST_WIRE))
            return Refusal{"A wire is longer than 0 and at most 100 m: " + wire.from + " to " + wire.to};
    }
    std::set<std::string, std::less<>> named;
    for (const auto &one : netlist.names) {
        if (!pins.contains(one.pin) || !named.insert(one.pin).second)
            return Refusal{"The netlist names a pin twice, or one that no part has: " + one.pin};
        if (auto problem = code_name_problem(one.name))
            return Refusal{"The name of " + one.pin + " cannot be used: " + *problem};
    }
    return std::nullopt;
}

std::optional<Refusal> check(const Netlist &netlist) {
    std::set<std::string, std::less<>> designators, pins, names, ids, bodies;
    for (const auto &part : netlist.parts) {
        if (auto problem = prefix_problem(part.prefix))
            return Refusal{"The netlist has a part with a prefix that cannot be used: " + *problem};
        if (!number_after(part.designator, part.prefix) || !designators.insert(part.designator).second)
            return Refusal{"The netlist has a designator twice, or one that is not its prefix and a number: " + part.designator};
        if (part.value.size() > LONGEST_NAME || part.library.size() > LONGEST_NAME)
            return Refusal{"The value or library ID of the part " + part.designator + " is longer than " + std::to_string(LONGEST_NAME) + " bytes."};
        if (!part.body.empty() && !bodies.insert(part.body).second)
            return Refusal{"Two parts of the netlist are the same part in the model: " + part.body};
        for (const auto &pin : part.pins) {
            if (auto problem = pin_problem(pin.number))
                return Refusal{"The part " + part.designator + " has a pin that cannot be used: " + *problem};
            if (pin.name.size() > LONGEST_NAME || pin.role.size() > LONGEST_NAME || !pins.insert(part.designator + "." + pin.number).second)
                return Refusal{"The part " + part.designator + " has the pin " + pin.number + " twice, or a name too long."};
        }
    }
    std::set<std::string, std::less<>> wired;
    for (const auto &net : netlist.nets) {
        if (!ids.insert(net.id).second || (!net.name.empty() && !names.insert(net.name).second) || net.name.size() > LONGEST_NAME)
            return Refusal{"The netlist has a net ID or name twice, or a name too long: " + net.id};
        if (net.name.empty() && net.pins.empty())
            return Refusal{"The net " + net.id + " has neither a name nor a pin."};
        for (const auto &pin : net.pins) {
            if (!pins.contains(pin))
                return Refusal{"The net " + shown_name(net) + " names a pin that no part has: " + pin};
            if (!wired.insert(pin).second)
                return Refusal{"The pin " + pin + " is on two nets; a pin is on one net at most (M-ELEC-1 I1)."};
        }
    }
    for (const auto &cable : netlist.cables)
        if (!pins.contains(cable.from) || !pins.contains(cable.to))
            return Refusal{"The netlist has a cable that does not join two pins: " + cable.name};
    if (auto problem = cables_problem(netlist.cables))
        return Refusal{*problem};
    return check_wires(netlist, pins);
}

} // namespace core::electronics
