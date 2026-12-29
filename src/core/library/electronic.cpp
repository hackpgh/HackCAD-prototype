#include "core/library/electronic.h"

#include "core/json_fields.h"
#include "core/library/fields.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace library {
namespace {

using core::Refusal;
using fields::list_of;
using fields::text;
using fields::unknown_entry;
using kernel::Point2;
using Known = std::set<std::string, std::less<>>;

const Known ELECTRONIC = {"prefix", "pins", "ratings", "pads", "holes", "outline", "marks", "height", "ports", "edge", "warm", "leads"};
const Known LEADS = {"shortest", "longest"};
const Known PIN = {"number", "name", "role"};
const Known PAD = {"pin", "at", "size", "shape", "hole"};
const Known BORE = {"at", "size"};
const Known PORT = {"name", "at", "direction", "width", "height"};

/** No part is larger, in mm; a file that says so is broken. */
constexpr double LARGEST = 1000;

std::optional<Point2> point(const json::Value *value) {
    const auto two = fields::numbers<2>(value);
    if (!two || !(std::abs((*two)[0]) <= LARGEST) || !(std::abs((*two)[1]) <= LARGEST))
        return std::nullopt;
    return Point2{(*two)[0], (*two)[1]};
}

/** A length above 0. */
std::optional<double> length(const json::Value &object, std::string_view name) {
    const double found = json_fields::number_of(object, name, 0);
    return found > 0 && found <= LARGEST ? std::optional(found) : std::nullopt;
}

std::optional<std::vector<Point2>> points(const json::Value &list, std::size_t fewest) {
    const auto *items = list.as<json::Array>();
    if (!items || items->size() < fewest || items->size() > MOST_PADS)
        return std::nullopt;
    std::vector<Point2> result;
    for (const auto &item : *items) {
        const auto one = point(&item);
        if (!one)
            return std::nullopt;
        result.push_back(*one);
    }
    return result;
}

/** Does `take` for every object of a list, which knows only some entries; the first refusal ends it. */
std::optional<Refusal> each(const json::Value &of, std::string_view name, const Known &known,
                            const std::function<std::optional<Refusal>(const json::Value &)> &take) {
    const auto list = list_of(of, name, false);
    if (const auto *refusal = std::get_if<Refusal>(&list))
        return *refusal;
    const auto *items = std::get<const json::Array *>(list);
    if (!items)
        return std::nullopt;
    if (items->size() > MOST_PADS)
        return Refusal{"\"" + std::string(name) + "\" has more than " + std::to_string(MOST_PADS) + " entries."};
    for (const auto &item : *items) {
        if (!item.as<json::Object>())
            return Refusal{"An entry of \"" + std::string(name) + "\" is not an object."};
        if (auto refusal = unknown_entry(item, known, "\"" + std::string(name) + "\""))
            return refusal;
        if (auto refusal = take(item))
            return refusal;
    }
    return std::nullopt;
}

std::optional<Refusal> take_pad(const json::Value &item, Electronic &part) {
    const auto at = point(item.member("at")), size = point(item.member("size"));
    const auto hole = item.member("hole") ? point(item.member("hole")) : Point2{};
    if (!at || !size || !hole || size->x <= 0 || size->y <= 0)
        return Refusal{"A pad needs \"at\" and \"size\", two numbers each, the size larger than 0."};
    Pad pad{text(item, "pin"), *at, size->x, size->y, text(item, "shape"), hole->x, hole->y};
    if (pad.shape != "round" && pad.shape != "oval" && pad.shape != "rect")
        return Refusal{"The \"shape\" of a pad is round, oval or rect."};
    if (pad.shape == "round" && pad.width != pad.height)
        return Refusal{"A round pad is as wide as high."};
    if (item.member("hole") && !(hole->x > 0 && hole->y > 0 && hole->x < size->x && hole->y < size->y))
        return Refusal{"The \"hole\" of a pad is two numbers larger than 0 and smaller than its size."};
    if (std::ranges::none_of(part.pins, [&](const auto &pin) { return pin.number == pad.pin; }))
        return Refusal{"A pad names the pin \"" + pad.pin + "\", which the part does not have."};
    part.pads.push_back(std::move(pad));
    return std::nullopt;
}

std::optional<Refusal> take_port(const json::Value &item, Electronic &part) {
    const auto at = point(item.member("at")), way = point(item.member("direction"));
    const auto width = length(item, "width"), height = length(item, "height");
    const double reach = way ? std::hypot(way->x, way->y) : 0;
    if (text(item, "name").empty() || !at || !width || !height || reach <= 0)
        return Refusal{"A port needs \"name\", \"at\" and \"direction\", two numbers each, \"width\" and \"height\"."};
    part.ports.push_back({text(item, "name"), *at, {way->x / reach, way->y / reach}, *width, *height});
    return std::nullopt;
}

/** The pins, each with a number of its own (R-ELEC-008 C4). */
std::optional<Refusal> read_pins(const json::Value &value, Electronic &part) {
    if (auto refusal = each(value, "pins", PIN, [](const json::Value &) { return std::optional<Refusal>(); }))
        return refusal;
    part.pins = core::electronics::pins_of(value.member("pins"));
    std::set<std::string> numbers;
    for (const auto &pin : part.pins) {
        if (auto problem = core::electronics::pin_problem(pin.number))
            return Refusal{"A pin cannot be used: " + *problem};
        if (!numbers.insert(pin.number).second)
            return Refusal{"Two pins have the number \"" + pin.number + "\"."};
    }
    if (part.pins.empty())
        return Refusal{"An electronic part needs \"pins\"."};
    return std::nullopt;
}

std::optional<Refusal> read_shape(const json::Value &value, Electronic &part) {
    const auto *outline = value.member("outline");
    const auto corners = outline ? points(*outline, 3) : std::nullopt;
    if (!corners)
        return Refusal{"An electronic part needs an \"outline\" of at least three points, two numbers each."};
    part.outline = *corners;
    const auto marks = list_of(value, "marks", false);
    if (const auto *refusal = std::get_if<Refusal>(&marks))
        return *refusal;
    if (const auto *list = std::get<const json::Array *>(marks))
        for (const auto &line : *list) {
            const auto along = points(line, 2);
            if (!along || part.marks.size() >= MOST_PADS)
                return Refusal{"Each of the \"marks\" is a line of at least two points, two numbers each."};
            part.marks.push_back(*along);
        }
    if (value.member("height")) {
        part.height = length(value, "height");
        if (!part.height)
            return Refusal{"The \"height\" of an electronic part is a number in mm larger than 0, or it is left out."};
    }
    return std::nullopt;
}

} // namespace

std::variant<Electronic, Refusal> read_electronic(const json::Value &value) {
    if (!value.as<json::Object>())
        return Refusal{"\"electronic\" is not an object."};
    if (auto unknown = unknown_entry(value, ELECTRONIC, "\"electronic\""))
        return *unknown;
    Electronic part;
    part.prefix = text(value, "prefix");
    if (auto problem = core::electronics::prefix_problem(part.prefix))
        return Refusal{"The \"prefix\" of an electronic part cannot be used: " + *problem};
    part.ratings = core::electronics::ratings_of(value.member("ratings"));
    part.at_edge = json_fields::yes(value, "edge", false);
    part.warm = json_fields::yes(value, "warm", false);
    if (auto refusal = read_pins(value, part))
        return *refusal;
    if (auto refusal = each(value, "pads", PAD, [&](const json::Value &item) { return take_pad(item, part); }))
        return *refusal;
    for (const auto &pin : part.pins)
        if (std::ranges::none_of(part.pads, [&](const Pad &pad) { return pad.pin == pin.number; }))
            return Refusal{"The pin \"" + pin.number + "\" has no pad."};
    const auto take_bore = [&](const json::Value &item) -> std::optional<Refusal> {
        const auto at = point(item.member("at"));
        const auto size = length(item, "size");
        if (!at || !size)
            return Refusal{"A hole of an electronic part needs \"at\", two numbers, and a \"size\" larger than 0."};
        part.holes.push_back({*at, *size});
        return std::nullopt;
    };
    if (auto refusal = each(value, "holes", BORE, take_bore))
        return *refusal;
    if (auto refusal = each(value, "ports", PORT, [&](const json::Value &item) { return take_port(item, part); }))
        return *refusal;
    if (auto refusal = read_shape(value, part))
        return *refusal;
    if (part.at_edge && part.ports.empty())
        return Refusal{"A connector that belongs on an edge needs a port."};
    if (const auto *leads = value.member("leads")) {
        const auto shortest = length(*leads, "shortest"), longest = length(*leads, "longest");
        if (unknown_entry(*leads, LEADS, "\"leads\"") || !shortest || !longest || *shortest > *longest || part.pads.size() != 2)
            return Refusal{"The \"leads\" of an electronic part with two pads are the \"shortest\" and \"longest\" way between its holes, in mm."};
        part.leads = Leads{*shortest, *longest};
    }
    return part;
}

} // namespace library
