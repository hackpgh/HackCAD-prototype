#include "core/electronics/layout.h"

#include "core/electronics/netlist.h"
#include "core/json_fields.h"

#include <array>
#include <cstddef>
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
using json_fields::texts;

struct Kind {
    std::string_view type, name;
    int columns, rows; ///< 0 when the size is not fixed.
};

constexpr std::array KINDS{Kind{"breadboard-full", "Full breadboard", 63, 10}, Kind{"breadboard-half", "Half breadboard", 30, 10},
                           Kind{"breadboard-mini", "Mini breadboard", 17, 10}, Kind{"perfboard", "Perfboard", 0, 0},
                           Kind{"stripboard", "Stripboard", 0, 0},           Kind{"buspattern", "Bus-pattern board", 0, 0},
                           Kind{"milled", "Milled board", 0, 0}};

const Kind *kind_of(std::string_view type) {
    for (const auto &kind : KINDS)
        if (kind.type == type)
            return &kind;
    return nullptr;
}

const json::Array &items(const json::Value &value, std::string_view name) {
    static const json::Array none;
    const auto *found = value.member(name);
    const auto *list = found ? found->as<json::Array>() : nullptr;
    return list ? *list : none;
}

} // namespace

std::optional<std::pair<int, int>> fixed_size(std::string_view type) {
    const auto *kind = kind_of(type);
    if (!kind || kind->columns == 0)
        return std::nullopt;
    return std::pair{kind->columns, kind->rows};
}

std::string type_name(std::string_view type) {
    const auto *kind = kind_of(type);
    return kind ? std::string(kind->name) : std::string(type);
}

std::string layout_name(const Layout &layout) {
    return layout.boards > 1 ? std::to_string(layout.boards) + " full breadboards" : type_name(layout.type);
}

bool is_proto_board(std::string_view type) { return type != "milled"; }

json::Value to_json(const Layout &layout) {
    json::Array placements, wires, bridges;
    for (const auto &placement : layout.placements) {
        json::Array holes;
        for (const auto &[pin, hole] : placement.holes)
            holes.push_back({json::Object{{"pin", {pin}}, {"hole", {hole}}}});
        json::Object fields{{"part", {placement.part}}, {"holes", {std::move(holes)}}, {"rotation", {placement.rotation}}};
        if (placement.spot) {
            fields.emplace("x", json::Value{placement.spot->at.x});
            fields.emplace("y", json::Value{placement.spot->at.y});
            fields.emplace("side", json::Value{placement.spot->top ? "top" : "bottom"});
            if (placement.spot->height)
                fields.emplace("height", json::Value{*placement.spot->height});
            json::Array links;
            for (const auto &link : placement.case_links)
                links.push_back(to_json(link));
            if (!links.empty())
                fields.emplace("case_links", json::Value{std::move(links)});
        }
        placements.push_back(joined(placement.unknown, std::move(fields)));
    }
    for (const auto &wire : layout.wires)
        wires.push_back(joined(wire.unknown, {{"from", {wire.from}},
                                              {"to", {wire.to}},
                                              {"bends", text_list(wire.bends)},
                                              {"style", {wire.style}},
                                              {"colour", {wire.colour}},
                                              {"net", {wire.net}},
                                              {"side", {wire.below ? "bottom" : "top"}}}));
    for (const auto &bridge : layout.bridges)
        bridges.push_back(joined(bridge.unknown, {{"from", {bridge.from}}, {"to", {bridge.to}}}));
    json::Object fields{{"id", {layout.id}},
                        {"type", {layout.type}},
                        {"netlist", {layout.netlist}},
                        {"columns", {double(layout.columns)}},
                        {"rows", {double(layout.rows)}},
                        {"width", {layout.width}},
                        {"height", {layout.height}},
                        {"placements", {std::move(placements)}},
                        {"wires", {std::move(wires)}},
                        {"bridges", {std::move(bridges)}},
                        {"cuts", text_list(layout.cuts)}};
    if (layout.boards > 1)
        fields.emplace("boards", json::Value{double(layout.boards)});
    if (!layout.rails.empty()) {
        json::Object rails;
        for (const auto &[rail, net] : layout.rails)
            rails.emplace(rail, json::Value{net});
        fields.emplace("rails", json::Value{std::move(rails)});
    }
    if (!is_proto_board(layout.type))
        fields.emplace("board", to_json(layout.board));
    return joined(layout.unknown, std::move(fields));
}

std::variant<Layout, Refusal> layout_of(const json::Value &value) {
    const auto on_it = items(value, "placements").size() + items(value, "wires").size() + items(value, "bridges").size() +
                       items(value, "cuts").size();
    if (on_it > MOST_ON_LAYOUT)
        return Refusal{"The layout " + text_of(value, "id") + " has more than " + std::to_string(MOST_ON_LAYOUT) + " things on it."};
    Layout layout{.id = text_of(value, "id"),
                  .type = text_of(value, "type"),
                  .netlist = text_of(value, "netlist"),
                  .columns = int(number_of(value, "columns", 0)),
                  .rows = int(number_of(value, "rows", 0)),
                  .width = number_of(value, "width", 0),
                  .height = number_of(value, "height", 0),
                  .placements = {},
                  .wires = {},
                  .bridges = {},
                  .cuts = texts(value.member("cuts")),
                  .unknown = others(value, {"id", "type", "netlist", "columns", "rows", "width", "height", "placements", "wires",
                                            "bridges", "cuts", "rails", "boards"})};
    if (const auto *rails = value.member("rails"); rails && rails->as<json::Object>())
        for (const auto &[rail, net] : *rails->as<json::Object>())
            if (const auto *id = net.as<std::string>(); id && !id->empty())
                layout.rails.emplace(rail, *id);
    if (!is_proto_board(layout.type)) {
        auto board = board_of(value.member("board"));
        if (auto *refusal = std::get_if<Refusal>(&board))
            return *refusal;
        layout.board = std::move(std::get<Board>(board));
        layout.unknown.erase("board");
    }
    if (!kind_of(layout.type))
        return Refusal{"The layout " + layout.id + " is of a type HackCAD does not know: " + layout.type};
    if (const auto boards = number_of(value, "boards", 1); boards >= 1 && boards <= MOST_BOARDS && (boards == 1 || layout.type == "breadboard-full"))
        layout.boards = int(boards);
    else
        return Refusal{"The layout " + layout.id + " is made of more boards than HackCAD knows: 1 to " + std::to_string(MOST_BOARDS) + " full breadboards."};
    if (number_of(value, "columns", 0) > double(MOST_HOLES) || number_of(value, "rows", 0) > double(MOST_HOLES))
        return Refusal{"The layout " + layout.id + " has more than " + std::to_string(MOST_HOLES) + " columns or rows."};
    for (const auto &one : items(value, "placements")) {
        Placement placement{.part = text_of(one, "part"), .holes = {}, .rotation = number_of(one, "rotation", 0),
                            .unknown = others(one, {"part", "holes", "rotation"})};
        for (const auto &hole : items(one, "holes"))
            placement.holes.emplace_back(text_of(hole, "pin"), text_of(hole, "hole"));
        if (!is_proto_board(layout.type)) {
            placement.spot = Spot{.at = {number_of(one, "x", 0), number_of(one, "y", 0)}, .top = text_of(one, "side") != "bottom", .height = {}};
            if (const auto *height = one.member("height"); height && height->as<double>())
                placement.spot->height = *height->as<double>();
            placement.case_links = case_links_from(one.member("case_links"));
            for (const auto *name : {"x", "y", "side", "height", "case_links"})
                placement.unknown.erase(name);
        }
        layout.placements.push_back(std::move(placement));
    }
    for (const auto &one : items(value, "wires"))
        layout.wires.push_back({.from = text_of(one, "from"),
                                .to = text_of(one, "to"),
                                .bends = texts(one.member("bends")),
                                .style = text_of(one, "style"),
                                .colour = text_of(one, "colour"),
                                .net = text_of(one, "net"),
                                .below = text_of(one, "side") == "bottom",
                                .unknown = others(one, {"from", "to", "bends", "style", "colour", "net", "side"})});
    for (const auto &one : items(value, "bridges"))
        layout.bridges.push_back({.from = text_of(one, "from"), .to = text_of(one, "to"), .unknown = others(one, {"from", "to"})});
    return layout;
}

} // namespace core::electronics
