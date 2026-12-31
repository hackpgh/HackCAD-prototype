#include "core/assembly/placing.h"

#include "core/assembly/lists.h"
#include "core/assembly/mate_picks.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace assembly {
namespace {

struct Named {
    std::string_view name;
    const char *said;
};
constexpr std::array<Named, 8> KINDS{{{"centre", "Centre on"}, {"concentric", "Concentric"}, {"distance", "Distance"}, {"align", "Align"},
                                      {"spacing", "Equal spacing"}, {"symmetric", "Symmetric"}, {"angle", "Angle"}, {"lock", "Lock position"}}};

json::Value to_json(const Spot &spot) {
    auto its = *assembly::to_json(spot.end).as<json::Object>();
    if (spot.opening)
        its.emplace("opening", json::Value{true});
    if (!spot.words.empty())
        its.emplace("words", json::Value{spot.words});
    if (!spot.called.empty())
        its.emplace("called", json::Value{spot.called});
    its.emplace("seat", numbers(spot.seat));
    return {std::move(its)};
}

double number_or(const json::Value &value, const char *name, double otherwise) {
    const auto *given = value.member(name);
    return given ? *given->as<double>() : otherwise;
}

} // namespace

bool Placing::active() const {
    return !off && std::ranges::none_of(ends, [](const auto &spot) { return spot.end.state == "gone"; });
}

std::string_view name_of(Holds kind) { return KINDS[static_cast<std::size_t>(kind)].name; }
std::string said(Holds kind) { return KINDS[static_cast<std::size_t>(kind)].said; }

std::optional<Holds> holds_named(std::string_view name) {
    const auto found = std::ranges::find(KINDS, name, &Named::name);
    return found == KINDS.end() ? std::nullopt : std::optional(static_cast<Holds>(std::distance(KINDS.begin(), found)));
}

std::size_t fewest_ends(Holds kind) { return kind == Holds::symmetric ? 3 : 2; }

bool has_value(const Placing &placing) {
    return placing.kind == Holds::distance || placing.kind == Holds::angle || (placing.kind == Holds::spacing && placing.value);
}

json::Value to_json(const Placing &placing) {
    auto known = placing.unknown;
    known.insert_or_assign("id", json::Value{placing.id});
    known.insert_or_assign("kind", json::Value{std::string(name_of(placing.kind))});
    if (!placing.parent.empty())
        known.insert_or_assign("parent", json::Value{placing.parent});
    json::Array ends;
    for (const auto &spot : placing.ends)
        ends.push_back(to_json(spot));
    known.insert_or_assign("ends", json::Value{std::move(ends)});
    known.insert_or_assign("plane", numbers(placing.plane));
    if (!placing.along.empty())
        known.insert_or_assign("along", json::Value{placing.along});
    if (placing.value)
        known.insert_or_assign("value", to_json(*placing.value));
    if (placing.side < 0)
        known.insert_or_assign("side", json::Value{placing.side});
    for (const auto &[name, number] : {std::pair("turn", placing.turn), std::pair("u", placing.u), std::pair("v", placing.v)})
        if (number != 0)
            known.insert_or_assign(name, json::Value{number});
    if (placing.off)
        known.insert_or_assign("off", json::Value{true});
    return {std::move(known)};
}

Placing placing_of(const json::Value &value) {
    Placing placing{.id = text_in(value, "id"),
                    .parent = text_in(value, "parent"),
                    .kind = holds_named(text_in(value, "kind")).value_or(Holds::centre),
                    .plane = numbers_in(value.member("plane")),
                    .along = text_in(value, "along"),
                    .value = limit_of(value, "value"),
                    .side = number_or(value, "side", 1) < 0 ? -1.0 : 1.0,
                    .turn = number_or(value, "turn", 0),
                    .u = number_or(value, "u", 0),
                    .v = number_or(value, "v", 0),
                    .off = flag(value, "off")};
    for (const auto &end : *value.member("ends")->as<json::Array>())
        placing.ends.push_back({.end = end_of(end),
                                .opening = flag(end, "opening"),
                                .words = text_in(end, "words"),
                                .called = text_in(end, "called"),
                                .seat = numbers_in(end.member("seat"))});
    constexpr std::array<std::string_view, 12> KNOWN{"id", "kind", "parent", "ends", "plane", "along", "value", "side", "turn", "u", "v", "off"};
    for (const auto &[name, member] : *value.as<json::Object>())
        if (std::ranges::find(KNOWN, name) == KNOWN.end())
            placing.unknown.emplace(name, member);
    return placing;
}

} // namespace assembly
