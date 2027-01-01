#include "core/electronics/board.h"

#include "core/electronics/linked.h"
#include "core/json_fields.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::joined;
using json_fields::number_of;
using json_fields::others;
using json_fields::text_of;
using json_fields::yes;

const json::Array &items(const json::Value *value, std::string_view name) {
    static const json::Array none;
    const auto *found = value ? value->member(name) : nullptr;
    const auto *list = found ? found->as<json::Array>() : nullptr;
    return list ? *list : none;
}


std::optional<double> number_in(const json::Value *value, std::string_view name) {
    const auto *found = value ? value->member(name) : nullptr;
    const auto *number = found ? found->as<double>() : nullptr;
    return number ? std::optional(*number) : std::nullopt;
}

kernel::Point2 place_of(const json::Value &value) { return {number_of(value, "x", 0), number_of(value, "y", 0)}; }

json::Value bit_json(const Bit &bit) {
    return {json::Object{{"kind", {bit.pointed ? "v" : "end"}},
                         {"angle", {bit.angle}},
                         {"tip", {bit.tip}},
                         {"diameter", {bit.diameter}},
                         {"depth", {bit.depth}}}};
}

} // namespace

json::Value point_json(kernel::Point2 point) { return {json::Array{{point.x}, {point.y}}}; }

json::Value points_json(const std::vector<kernel::Point2> &points) {
    json::Array list;
    for (const auto &point : points)
        list.push_back(point_json(point));
    return {std::move(list)};
}

std::vector<kernel::Point2> points_of(const json::Value *value) {
    std::vector<kernel::Point2> points;
    if (const auto *list = value ? value->as<json::Array>() : nullptr)
        for (const auto &one : *list)
            if (const auto *pair = one.as<json::Array>(); pair && pair->size() == 2 && (*pair)[0].as<double>() && (*pair)[1].as<double>())
                points.push_back({*(*pair)[0].as<double>(), *(*pair)[1].as<double>()});
    return points;
}

std::size_t count_on(const Board &board) {
    return board.traces.size() + board.vias.size() + board.jumpers.size() + board.holes.size() + board.keep_outs.size();
}

json::Value to_json(const Board &board) {
    json::Array traces, vias, holes, keep_outs;
    for (const auto &trace : board.traces)
        traces.push_back(joined(trace.unknown, {{"id", {trace.id}},
                                                {"net", {trace.net}},
                                                {"layer", {trace.top ? "top" : "bottom"}},
                                                {"width", {trace.width}},
                                                {"points", points_json(trace.points)},
                                                {"locked", {trace.locked}}}));
    for (const auto &via : board.vias)
        vias.push_back(joined(via.unknown, {{"id", {via.id}},
                                            {"net", {via.net}},
                                            {"x", {via.at.x}},
                                            {"y", {via.at.y}},
                                            {"drill", {via.drill}},
                                            {"size", {via.size}},
                                            {"locked", {via.locked}}}));
    for (const auto &hole : board.holes)
        holes.push_back(joined(hole.unknown,
                               {{"id", {hole.id}}, {"x", {hole.at.x}}, {"y", {hole.at.y}}, {"diameter", {hole.diameter}}}));
    for (const auto &area : board.keep_outs)
        keep_outs.push_back(joined(area.unknown, {{"id", {area.id}}, {"points", points_json(area.points)}}));
    json::Array jumpers;
    for (const auto &jumper : board.jumpers) {
        json::Object own{{"id", {jumper.id}},       {"net", {jumper.net}},   {"points", points_json({jumper.from, jumper.to})},
                         {"drill", {jumper.drill}}, {"size", {jumper.size}}};
        if (jumper.resistor)
            own.emplace("resistor", json::Value{true});
        jumpers.push_back(joined(jumper.unknown, std::move(own)));
    }
    json::Object fields{{"corner", {board.corner}},       {"copper", {double(board.copper)}}, {"thickness", {board.thickness}},
                        {"traces", {std::move(traces)}},  {"vias", {std::move(vias)}},        {"holes", {std::move(holes)}},
                        {"keep_outs", {std::move(keep_outs)}}};
    if (!jumpers.empty())
        fields.emplace("jumpers", json::Value{std::move(jumpers)});
    if (!board.outline.empty())
        fields.emplace("outline", json::Value{board.outline});
    if (board.bit)
        fields.emplace("bit", bit_json(*board.bit));
    if (board.width)
        fields.emplace("width", json::Value{*board.width});
    if (board.clearance)
        fields.emplace("clearance", json::Value{*board.clearance});
    if (board.stays_here)
        fields.emplace("stays_here", json::Value{true});
    if (board.link)
        fields.emplace("link", to_json(*board.link));
    return joined(board.unknown, std::move(fields));
}

std::variant<Board, Refusal> board_of(const json::Value *value) {
    Board board;
    if (!value)
        return board;
    if (items(value, "traces").size() + items(value, "vias").size() + items(value, "holes").size() + items(value, "keep_outs").size() +
            items(value, "jumpers").size() >
        MOST_ON_BOARD)
        return Refusal{"A board has more than " + std::to_string(MOST_ON_BOARD) + " traces, vias, jumpers, holes and areas."};
    board.corner = number_of(*value, "corner", 0);
    board.outline = text_of(*value, "outline");
    board.copper = number_of(*value, "copper", 2) < 1.5 ? 1 : 2;
    board.thickness = number_of(*value, "thickness", BOARD_THICKNESS);
    board.width = number_in(value, "width");
    board.clearance = number_in(value, "clearance");
    board.stays_here = yes(*value, "stays_here", false);
    board.unknown = others(*value, {"corner", "outline", "copper", "thickness", "traces", "vias", "holes", "keep_outs", "bit", "width",
                                    "clearance", "stays_here", "link", "jumpers"});
    if (const auto *link = value->member("link")) {
        auto read = linked_of(*link);
        if (auto *refused = std::get_if<Refusal>(&read))
            return std::move(*refused);
        board.link = std::make_shared<const Linked>(std::get<Linked>(std::move(read)));
    }
    if (const auto *bit = value->member("bit"); bit && bit->as<json::Object>())
        board.bit = Bit{.pointed = text_of(*bit, "kind") != "end",
                        .angle = number_of(*bit, "angle", 30),
                        .tip = number_of(*bit, "tip", 0.1),
                        .diameter = number_of(*bit, "diameter", 0),
                        .depth = number_of(*bit, "depth", 0.1)};
    for (const auto &one : items(value, "traces"))
        board.traces.push_back({.id = text_of(one, "id"),
                                .net = text_of(one, "net"),
                                .top = text_of(one, "layer") == "top",
                                .width = number_of(one, "width", 0),
                                .points = points_of(one.member("points")),
                                .locked = yes(one, "locked", true),
                                .unknown = others(one, {"id", "net", "layer", "width", "points", "locked"})});
    for (const auto &one : items(value, "vias"))
        board.vias.push_back({.id = text_of(one, "id"),
                              .net = text_of(one, "net"),
                              .at = place_of(one),
                              .drill = number_of(one, "drill", 0),
                              .size = number_of(one, "size", 0),
                              .locked = yes(one, "locked", true),
                              .unknown = others(one, {"id", "net", "x", "y", "drill", "size", "locked"})});
    for (const auto &one : items(value, "jumpers")) {
        const auto ends = points_of(one.member("points"));
        if (ends.size() != 2)
            return Refusal{"The jumper " + text_of(one, "id") + " does not have exactly 2 holes."};
        board.jumpers.push_back({.id = text_of(one, "id"),
                                 .net = text_of(one, "net"),
                                 .from = ends[0],
                                 .to = ends[1],
                                 .drill = number_of(one, "drill", 0),
                                 .size = number_of(one, "size", 0),
                                 .resistor = yes(one, "resistor", false),
                                 .unknown = others(one, {"id", "net", "points", "drill", "size", "resistor"})});
    }
    for (const auto &one : items(value, "holes"))
        board.holes.push_back({.id = text_of(one, "id"),
                               .at = place_of(one),
                               .diameter = number_of(one, "diameter", 0),
                               .unknown = others(one, {"id", "x", "y", "diameter"})});
    for (const auto &one : items(value, "keep_outs"))
        board.keep_outs.push_back(
            {.id = text_of(one, "id"), .points = points_of(one.member("points")), .unknown = others(one, {"id", "points"})});
    for (const auto &trace : board.traces)
        if (trace.points.size() < 2 || trace.points.size() > MOST_CORNERS)
            return Refusal{"The trace " + trace.id + " has fewer than 2 points or more than " + std::to_string(MOST_CORNERS) + "."};
    for (const auto &area : board.keep_outs)
        if (area.points.size() < 3 || area.points.size() > MOST_CORNERS)
            return Refusal{"The keep-out area " + area.id + " has fewer than 3 corners or more than " + std::to_string(MOST_CORNERS) + "."};
    return board;
}

} // namespace core::electronics
