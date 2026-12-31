// What the recipes of the electronic parts share: pins with what their makers state of them, pads, ports and lines.
#pragma once

#include "drawing.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace recipes {

inline const std::string CHECKED = "; checked 2026-12-28";
inline const std::string CHECKED_PINS = "; checked 2026-12-30"; ///< Parts and pin facts that came later.
inline const std::string CHECKED_SAFETY = "; checked 2026-12-31"; ///< What belongs to emergency stops and batteries.
inline const std::string OUR_COPPER = "; the copper around the holes is HackCAD's own size";

inline std::string mm(double value) { return with_unit(value, false); }

inline Value pair(double x, double y) { return Value{Array{Value{x}, Value{y}}}; }

/** What the maker of a controller states of one of its pins: `abilities`, the words of library::ABILITIES parted by spaces; `code`, what a
    program calls it; `note`, what to know before using it. */
inline Object can(const std::string &abilities, const std::string &code, const std::string &note = {}) {
    Array list;
    for (std::size_t from = 0; from < abilities.size();) {
        const auto to = std::min(abilities.find(' ', from), abilities.size());
        list.push_back(text(abilities.substr(from, to - from)));
        from = to + 1;
    }
    Object facts{{"can", Value{std::move(list)}}, {"called", text(code)}};
    if (!note.empty())
        facts["note"] = text(note);
    return facts;
}

/** What a pin wants of a controller, and its word in a program. */
inline Object needs(const std::string &ability, const std::string &signal = {}, const std::string &note = {}) {
    Object facts{{"needs", text(ability)}};
    if (!signal.empty())
        facts["signal"] = text(signal);
    if (!note.empty())
        facts["note"] = text(note);
    return facts;
}

/** What a pin does with the current of a motor, one of library::POWERS. */
inline Object power(const std::string &what) { return {{"power", text(what)}}; }

/** A pin that must stay free. */
inline Object reserved(const std::string &reason) { return {{"reserved", text(reason)}}; }

inline Value pin(const std::string &number, const std::string &name = {}, const std::string &role = {}, Object one = {}) {
    one["number"] = text(number);
    if (!name.empty())
        one["name"] = text(name);
    if (!role.empty())
        one["role"] = text(role);
    return Value{std::move(one)};
}

/** A round hole with a round ring of copper. */
inline Value ring(const std::string &pin, Place at, double hole, double copper) {
    return Value{Object{{"pin", text(pin)}, {"at", pair(at[0], at[1])}, {"size", pair(copper, copper)}, {"shape", text("round")}, {"hole", pair(hole, hole)}}};
}

/** A slot with an oval ring. */
inline Value slot(const std::string &pin, Place at, Place hole, Place copper) {
    return Value{Object{{"pin", text(pin)}, {"at", pair(at[0], at[1])}, {"size", pair(copper[0], copper[1])}, {"shape", text("oval")}, {"hole", pair(hole[0], hole[1])}}};
}

inline Value surface(const std::string &pin, Place at, Place size) {
    return Value{Object{{"pin", text(pin)}, {"at", pair(at[0], at[1])}, {"size", pair(size[0], size[1])}, {"shape", text("rect")}}};
}

inline Value bore(Place at, double size) { return Value{Object{{"at", pair(at[0], at[1])}, {"size", Value{size}}}}; }

/** Where the wire of a pin begins on a part that is not mounted on a board. */
inline Value wire_end(const std::string &pin, Place3 at) {
    return Value{Object{{"pin", text(pin)}, {"at", Value{Array{Value{at[0]}, Value{at[1]}, Value{at[2]}}}}}};
}

inline Value port(const std::string &name, Place at, Place way, double width, double height) {
    return Value{Object{{"name", text(name)}, {"at", pair(at[0], at[1])}, {"direction", pair(way[0], way[1])}, {"width", Value{width}}, {"height", Value{height}}}};
}

inline Value line(const std::vector<Place> &points) {
    Array list;
    for (const auto &[x, y] : points)
        list.push_back(pair(x, y));
    return Value{std::move(list)};
}

/** A rectangle between two corners. */
inline Value rectangle(double left, double bottom, double right, double top) {
    return line({{left, bottom}, {right, bottom}, {right, top}, {left, top}});
}
inline Value rectangle(double width, double height) { return rectangle(-width / 2, -height / 2, width / 2, height / 2); }

/** A circle about the middle, as 24 corners to a thousandth. */
inline Value circle(double diameter) {
    std::vector<Place> points;
    for (int i = 0; i < 24; ++i) {
        const double angle = i * std::numbers::pi / 12;
        points.push_back({std::round(500 * diameter * std::cos(angle)) / 1000, std::round(500 * diameter * std::sin(angle)) / 1000});
    }
    return line(points);
}

/** The facts of a part on one of the electronic shelves, without sizes to choose. */
inline Facts facts(const std::string &id, const std::string &name, const std::string &shelf, const std::string &source, std::vector<std::string> tags,
                   Object electronic, const std::string &checked = CHECKED) {
    Facts result{.id = id, .name = name, .shelf = shelf, .source = source + checked, .standard = {}, .bom = name, .tags = std::move(tags),
                 .exposed = {}, .rows = {}, .footprint = {}};
    result.electronic = std::move(electronic);
    return result;
}

inline Way join(double from = 0) { return {.operation = "join", .offset = from > 0 ? mm(from) : ""}; }

} // namespace recipes
