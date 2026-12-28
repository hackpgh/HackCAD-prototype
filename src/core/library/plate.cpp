/**
 * @file
 * Router plates (R-LIB-016): built from their measures as a part of two sketches, and checked while a member measures one.
 */
#include "core/library/plate.h"

#include "core/library/part.h"
#include "core/library/publish.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace library {
namespace {

using json::Array;
using json::Object;
using json::Value;
using kernel::Point2;

/** How far two measures may be apart and still count as the same, in mm: more than rounding, less than anybody measures. */
constexpr double SAME = 1e-6;

/** The same number on every computer: without what sine and cosine leave in the last digits. */
double rounded(double value) { return std::round(value * 1e6) / 1e6 + 0.0; }

Value text(std::string value) { return {std::move(value)}; }
Value at(double x, double y) { return {Array{{rounded(x)}, {rounded(y)}}}; }
std::string in_mm(double value) { return json::write(Value{rounded(value)}) + " mm"; }

Value circle(int number, Point2 centre, double diameter) {
    return {Object{{"id", text("circle-" + std::to_string(number))},
                   {"kind", text("circle")},
                   {"center", at(centre.x, centre.y)},
                   {"radius", {rounded(diameter / 2)}}}};
}

/** The outline of a plate and the ID of the region in it. */
std::pair<Array, std::string> outline_of(const Plate &plate) {
    if (plate.round)
        return {Array{circle(1, {0, 0}, plate.diameter)}, "circle-1"};
    const double x = plate.width / 2, y = plate.height / 2, r = plate.corner;
    Array entities;
    const auto line = [&](int number, Value from, Value to) {
        const auto id = "line-" + std::to_string(number);
        entities.push_back({Object{{"id", text(id)}, {"kind", text("line")}, {"start", std::move(from)}, {"end", std::move(to)}}});
    };
    // A quarter of a circle, from `quarter` quarters on, counterclockwise.
    const auto arc = [&](int number, double u, double v, int quarter) {
        if (r <= 0)
            return;
        const auto id = "arc-" + std::to_string(number);
        entities.push_back({Object{{"id", text(id)},
                                   {"kind", text("arc")},
                                   {"center", at(u, v)},
                                   {"radius", {rounded(r)}},
                                   {"startAngle", {quarter * std::numbers::pi / 2}},
                                   {"endAngle", {(quarter + 1) * std::numbers::pi / 2}}}});
    };
    line(1, at(-x + r, -y), at(x - r, -y));
    arc(1, x - r, -y + r, 3);
    line(2, at(x, -y + r), at(x, y - r));
    arc(2, x - r, y - r, 0);
    line(3, at(x - r, y), at(-x + r, y));
    arc(3, -x + r, y - r, 1);
    line(4, at(-x, y - r), at(-x, -y + r));
    arc(4, -x + r, -y + r, 2);
    // A region is named by what it runs along, from the first name in the alphabet on.
    return {std::move(entities), r > 0 ? "arc-1+line-2+arc-2+line-3+arc-3+line-4+arc-4+line-1" : "line-1+line-2+line-3+line-4"};
}

Value sketch(int number, Array entities) {
    return {Object{{"id", text("sketch-" + std::to_string(number))},
                   {"name", text("Sketch " + std::to_string(number))},
                   {"type", text("sketch")},
                   {"params", {Object{{"attachment", {Object{{"plane", text("top")}, {"offset", {0.0}}}}},
                                      {"constraints", {Array{}}},
                                      {"entities", {std::move(entities)}}}}}}};
}

Value extrude(int number, Array regions, double distance, bool down, const char *cuts_body) {
    Object params{{"sketch", text("sketch-" + std::to_string(number))},
                  {"regions", {std::move(regions)}},
                  {"distance", {rounded(distance)}},
                  {"reverse", {down}}};
    if (cuts_body) {
        params["operation"] = text("cut");
        params["body"] = text(cuts_body);
    }
    return {Object{{"id", text("extrude-" + std::to_string(number))},
                   {"name", text("Extrude " + std::to_string(number))},
                   {"type", text("extrude")},
                   {"params", {std::move(params)}}}};
}

/** The steps of a plate: its outline, and its holes and opening in one sketch. It lies on the face of the host, or `down` in it. */
Value steps_of(const Plate &plate, bool down) {
    auto [outline, region] = outline_of(plate);
    Array steps{sketch(1, std::move(outline)), extrude(1, {text(region)}, plate.thickness, down, nullptr)};
    Array circles, regions;
    const auto hole = [&](Point2 centre, double diameter) {
        circles.push_back(circle(static_cast<int>(circles.size()) + 1, centre, diameter));
        regions.push_back(text("circle-" + std::to_string(circles.size())));
    };
    for (const auto &centre : plate.holes)
        hole(centre, plate.hole);
    if (plate.opening > 0)
        hole({0, 0}, plate.opening);
    if (!circles.empty()) {
        steps.push_back(sketch(2, std::move(circles)));
        steps.push_back(extrude(2, std::move(regions), plate.thickness, down, "extrude-1"));
    }
    return {Object{{"id", text("part-1")}, {"name", text("plate")}, {"features", {std::move(steps)}}}};
}

Array footprint_of(const Plate &plate, bool recess) {
    if (recess)
        return {{Object{{"shape", text("slot")},
                        {"diameter", text(in_mm(plate.width))},
                        {"length", text(in_mm(plate.height))},
                        {"corner", text(in_mm(plate.corner))},
                        {"depth", text(in_mm(plate.thickness))}}}};
    Array cuts;
    for (const auto &centre : plate.holes)
        cuts.push_back({Object{{"shape", text("cylinder")},
                               {"diameter", text(in_mm(plate.hole))},
                               {"depth", text("depth")},
                               {"x", text(in_mm(centre.x))},
                               {"y", text(in_mm(centre.y))}}});
    if (plate.opening > 0)
        cuts.push_back({Object{{"shape", text("cylinder")}, {"diameter", text(in_mm(plate.opening))}, {"depth", text("depth")}}});
    return cuts;
}

// --- A plate that somebody measures.

std::optional<double> number_in(const Value &described, const char *name) {
    const auto *member = described.member(name);
    const auto *number = member ? member->as<double>() : nullptr;
    return number ? std::optional(*number) : std::nullopt;
}

std::string text_in(const Value &described, const char *name) {
    const auto *member = described.member(name);
    const auto *found = member ? member->as<std::string>() : nullptr;
    return found ? *found : std::string();
}

bool is_on(const Value &described, const char *name) {
    const auto *member = described.member(name);
    return member && member->as<bool>() && *member->as<bool>();
}

/** How far a point is inside the edge of the plate; below 0 when it is outside. */
double inside(const Plate &plate, Point2 point) {
    if (plate.round)
        return plate.diameter / 2 - std::hypot(point.x, point.y);
    const double from_x = plate.width / 2 - std::abs(point.x), from_y = plate.height / 2 - std::abs(point.y);
    if (from_x < plate.corner && from_y < plate.corner)
        return plate.corner - std::hypot(plate.corner - from_x, plate.corner - from_y);
    return std::min(from_x, from_y);
}

/** What a member has measured so far. */
struct Measured {
    Plate plate;
    std::string missing;      ///< The first measure that is not there yet, as the schema names it.
    int missing_hole = 0;     ///< The hole whose place is missing, from 1.
    double circle = 0;        ///< The bolt circle, once it is known.
    std::string problem;      ///< The first thing that cannot be.
};

/** The places of the holes, as far as they are known. */
void read_holes(const Value &described, int count, Measured &so_far) {
    const auto miss = [&](const char *what) {
        if (so_far.missing.empty())
            so_far.missing = what;
    };
    if (!is_on(described, "byPlace")) {
        const auto measured = number_in(described, "circle");
        const bool edge_to_edge = is_on(described, "edgeToEdge");
        if (!measured)
            return miss("circle");
        if (edge_to_edge && so_far.plate.hole <= 0)
            return;
        // the outer edges of two opposite holes are one hole further apart than their middles (C4)
        so_far.circle = edge_to_edge ? *measured - so_far.plate.hole : *measured;
        if (edge_to_edge && count % 2 != 0)
            so_far.problem = "Only an even number of holes has two opposite ones: measure the bolt circle itself, or X and Y.";
        else if (so_far.circle <= 0)
            so_far.problem = "The distance from edge to edge is no longer than the hole is wide.";
        else
            so_far.plate.holes = on_circle(count, so_far.circle);
        return;
    }
    const auto *member = described.member("places");
    const auto *places = member ? member->as<Array>() : nullptr;
    for (int i = 0; i < count; ++i) {
        const auto *place = places && static_cast<std::size_t>(i) < places->size() ? &(*places)[static_cast<std::size_t>(i)] : nullptr;
        const auto x = place ? number_in(*place, "x") : std::nullopt, y = place ? number_in(*place, "y") : std::nullopt;
        if (!x || !y) {
            if (so_far.missing.empty())
                so_far.missing_hole = i + 1;
            return miss(x ? "y" : "x");
        }
        so_far.plate.holes.push_back({*x, *y});
    }
}

Measured read_measures(const Value &described) {
    Measured so_far;
    auto &plate = so_far.plate;
    // What is there must be longer than nothing; what is not there is missing, the first one first.
    const auto take = [&](const char *name, double &into, bool may_be_nothing = false) {
        const auto value = number_in(described, name);
        if (value && (*value > 0 || (may_be_nothing && *value == 0)))
            into = *value;
        else if (value && so_far.problem.empty())
            so_far.problem = "A measure must be more than 0.";
        else if (!value && so_far.missing.empty())
            so_far.missing = name;
    };
    plate.round = text_in(described, "shape") != "rectangular";
    if (plate.round) {
        take("diameter", plate.diameter);
    } else {
        take("width", plate.width);
        take("height", plate.height);
        take("corner", plate.corner, true);
    }
    take("thickness", plate.thickness);
    take("hole", plate.hole);
    read_holes(described, static_cast<int>(number_in(described, "count").value_or(4)), so_far);
    if (described.member("opening"))
        take("opening", plate.opening);
    return so_far;
}

/** What cannot be about measures that are all there; empty when the plate can be made. */
std::string wrong_with(const Plate &plate) {
    if (!plate.round && plate.corner * 2 > std::min(plate.width, plate.height) - SAME)
        return "The corner radius is larger than half the plate.";
    if (plate.opening > 0 && plate.opening / 2 > inside(plate, {0, 0}) - SAME)
        return "The centre opening is larger than the plate.";
    for (std::size_t i = 0; i < plate.holes.size(); ++i) {
        const auto &hole = plate.holes[i];
        const double from_middle = std::hypot(hole.x, hole.y);
        if (from_middle < plate.hole / 2 + plate.opening / 2 + SAME)
            return plate.opening > 0 ? "A screw hole runs into the centre opening." : "A screw hole lies in the middle of the plate, where the bit goes.";
        for (std::size_t j = 0; j < i; ++j)
            if (std::hypot(hole.x - plate.holes[j].x, hole.y - plate.holes[j].y) < plate.hole + SAME)
                return "Two screw holes run into each other.";
    }
    return {};
}

} // namespace

std::vector<Point2> on_circle(int count, double diameter) {
    std::vector<Point2> centres;
    for (int i = 0; i < count; ++i) {
        const double degrees = 90 + (count % 2 == 0 ? 180.0 / count : 0) + 360.0 / count * i;
        const double angle = degrees * std::numbers::pi / 180;
        centres.push_back({rounded(diameter / 2 * std::cos(angle)), rounded(diameter / 2 * std::sin(angle))});
    }
    return centres;
}

Value plate_file(const PlateFacts &facts, const Plate &plate) {
    Array tags;
    for (const auto &tag : facts.tags)
        tags.push_back(text(tag));
    Object metadata{{"source", text(facts.source)}, {"tags", {std::move(tags)}}, {"bought", {facts.bought}}};
    if (!facts.bom.empty())
        metadata["bom"] = text(facts.bom);
    if (!facts.screw.empty())
        metadata["screw"] = text(facts.screw);
    Object file{{"format", {static_cast<double>(FORMAT)}},
                {"id", text(facts.id)},
                {"version", text("1.0.0")},
                {"name", text(facts.name)},
                {"shelf", text(ROUTER_SHELF)},
                {"connectors", {Array{{Object{{"name", text("axis")}, {"kind", text("axis")}, {"at", {Array{{0.0}, {0.0}, {0.0}}}}, {"direction", {Array{{0.0}, {0.0}, {-1.0}}}}}},
                                      {Object{{"name", text("seat")}, {"kind", text("seat")}, {"at", {Array{{0.0}, {0.0}, {0.0}}}}, {"direction", {Array{{0.0}, {0.0}, {1.0}}}}}}}}},
                {"footprint", {footprint_of(plate, facts.recess)}},
                {"metadata", {std::move(metadata)}},
                {"part", steps_of(plate, facts.recess)}};
    if (!facts.recess) {
        file["exposed"] = {Array{text("depth")}};
        file["settings"] = {Object{{"depth", {Object{{"label", text("Depth of the holes in the host")}}}}}};
        file["parameters"] = {Array{{Object{{"id", text("parameter-1")},
                                            {"name", text("depth")},
                                            {"kind", text("length")},
                                            {"formula", text("0.75 in")},
                                            {"typed", text("in")},
                                            {"scope", text("part-1")},
                                            {"exposed", {true}}}}}};
    }
    return {std::move(file)};
}

Value measured_plate(const Value &described) {
    auto measured = read_measures(described);
    const auto &plate = measured.plate;
    const bool has_size = plate.round ? plate.diameter > 0 : plate.width > 0 && plate.height > 0;
    bool all_inside = true;
    Array holes;
    for (const auto &hole : plate.holes) {
        const bool outside = has_size && inside(plate, hole) < plate.hole / 2 + SAME;
        all_inside = all_inside && !outside;
        holes.push_back({Object{{"x", {hole.x}}, {"y", {hole.y}}, {"outside", {outside}}}});
    }
    if (measured.missing.empty() && measured.problem.empty() && all_inside)
        measured.problem = wrong_with(plate);
    const auto name = text_in(described, "name");
    const auto id = name.find_first_not_of(' ') == std::string::npos ? std::string() : id_of_name(name);
    if (measured.missing.empty() && measured.problem.empty() && all_inside && id.empty())
        measured.missing = "name";
    Object answer{{"missing", text(measured.missing)},
                  {"missingHole", {static_cast<double>(measured.missing_hole)}},
                  {"problem", text(measured.problem)},
                  {"circle", {rounded(measured.circle)}},
                  {"holes", {std::move(holes)}},
                  {"id", text(id)},
                  {"file", text({})}};
    if (measured.missing.empty() && measured.problem.empty() && all_inside)
        answer["file"] = text(json::write_lines(plate_file({.id = id,
                                                            .name = name,
                                                            .source = "Measured by me, " + text_in(described, "date"),
                                                            .tags = {"router base", "router", "router table", "measured"}},
                                                           plate)));
    return {std::move(answer)};
}

} // namespace library
