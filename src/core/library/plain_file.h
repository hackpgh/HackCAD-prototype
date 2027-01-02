/**
 * @file
 * The pieces that the part files of measured things are written from (R-LIB-016, R-ELEC-038): numbers, sketches of flat shapes and the
 * blocks made of them.
 */
#pragma once

#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/library/publish.h"

#include <cmath>
#include <optional>
#include <string>
#include <utility>

namespace library::plain {

/** The same number on every computer: without what sine and cosine leave in the last digits. */
inline double rounded(double value) { return std::round(value * 1e6) / 1e6 + 0.0; }

inline json::Value text(std::string value) { return {std::move(value)}; }
inline json::Value at(double x, double y) { return {json::Array{{rounded(x)}, {rounded(y)}}}; }
inline std::string in_mm(double value) { return json::write(json::Value{rounded(value)}) + " mm"; }

inline json::Value circle(int number, kernel::Point2 centre, double diameter) {
    return {json::Object{{"id", text("circle-" + std::to_string(number))},
                         {"kind", text("circle")},
                         {"center", at(centre.x, centre.y)},
                         {"radius", {rounded(diameter / 2)}}}};
}

inline json::Value sketch(int number, json::Array entities) {
    return {json::Object{{"id", text("sketch-" + std::to_string(number))},
                         {"name", text("Sketch " + std::to_string(number))},
                         {"type", text("sketch")},
                         {"params", {json::Object{{"attachment", {json::Object{{"plane", text("top")}, {"offset", {0.0}}}}},
                                                  {"constraints", {json::Array{}}},
                                                  {"entities", {std::move(entities)}}}}}}};
}

inline json::Value extrude(int number, json::Array regions, double distance, bool down, const char *cuts_body) {
    json::Object params{{"sketch", text("sketch-" + std::to_string(number))},
                        {"regions", {std::move(regions)}},
                        {"distance", {rounded(distance)}},
                        {"reverse", {down}}};
    if (cuts_body) {
        params["operation"] = text("cut");
        params["body"] = text(cuts_body);
    }
    return {json::Object{{"id", text("extrude-" + std::to_string(number))},
                         {"name", text("Extrude " + std::to_string(number))},
                         {"type", text("extrude")},
                         {"params", {std::move(params)}}}};
}

inline std::optional<double> number_in(const json::Value &described, const char *name) {
    const auto *member = described.member(name);
    const auto *number = member ? member->as<double>() : nullptr;
    return number ? std::optional(*number) : std::nullopt;
}

inline std::string text_in(const json::Value &described, const char *name) {
    const auto *member = described.member(name);
    const auto *found = member ? member->as<std::string>() : nullptr;
    return found ? *found : std::string();
}

/** The connectors of a part that lies on a face about its middle: its axis and its seat. */
inline json::Value axis_and_seat() {
    const auto connector = [](const char *kind, double up) {
        return json::Value{json::Object{{"name", text(kind)}, {"kind", text(kind)}, {"at", {json::Array{{0.0}, {0.0}, {0.0}}}}, {"direction", {json::Array{{0.0}, {0.0}, {up}}}}}};
    };
    return {json::Array{connector("axis", -1), connector("seat", 1)}};
}

/** The steps of a part file, as its member `part`. */
inline json::Value part_of(const char *name, json::Array steps) {
    return {json::Object{{"id", text("part-1")}, {"name", text(name)}, {"features", {std::move(steps)}}}};
}

/** The ID that a typed name gives; empty for a name of nothing but spaces. */
inline std::string id_in(const json::Value &described) {
    const auto name = text_in(described, "name");
    return name.find_first_not_of(' ') == std::string::npos ? std::string() : id_of_name(name);
}

} // namespace library::plain
