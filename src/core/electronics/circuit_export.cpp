#include "core/electronics/circuit_export.h"

#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/json.h"

#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

json::Value part_json(const Part &part) {
    json::Array pins;
    for (const auto &pin : part.pins)
        pins.push_back({json::Object{{"number", {pin.number}}, {"name", {pin.name}}, {"role", {pin.role}}}});
    return {json::Object{{"designator", {part.designator}},
                         {"library", {part.library}},
                         {"value", {part.value}},
                         {"pins", {std::move(pins)}},
                         {"ratings", {ratings_json(part.ratings)}}}};
}

json::Value layout_json(const Layout &layout) {
    json::Array placements, wires, bridges;
    for (const auto &placement : layout.placements) {
        json::Array holes;
        for (const auto &[pin, hole] : placement.holes)
            holes.push_back({json::Object{{"pin", {pin}}, {"hole", {hole}}}});
        placements.push_back({json::Object{{"part", {placement.part}}, {"holes", {std::move(holes)}}, {"rotation", {placement.rotation}}}});
    }
    for (const auto &wire : layout.wires)
        wires.push_back({json::Object{{"from", {wire.from}},
                                      {"to", {wire.to}},
                                      {"bends", text_list(wire.bends)},
                                      {"style", {wire.style}},
                                      {"colour", {wire.colour}},
                                      {"net", {wire.net}}}});
    for (const auto &bridge : layout.bridges)
        bridges.push_back({json::Object{{"from", {bridge.from}}, {"to", {bridge.to}}}});
    return {json::Object{{"id", {layout.id}},
                         {"type", {layout.type}},
                         {"columns", {double(layout.columns)}},
                         {"rows", {double(layout.rows)}},
                         {"placements", {std::move(placements)}},
                         {"wires", {std::move(wires)}},
                         {"bridges", {std::move(bridges)}},
                         {"cuts", text_list(layout.cuts)}}};
}

} // namespace

std::variant<std::string, Refusal> circuit_file(const Model &model) {
    if (!model.netlist || model.netlist->parts.empty())
        return Refusal{"nothing_to_export: the circuit has no parts yet."};
    json::Array parts, nets, layouts;
    for (const auto &part : model.netlist->parts)
        parts.push_back(part_json(part));
    for (const auto &net : model.netlist->nets)
        nets.push_back({json::Object{{"id", {net.id}}, {"name", {net.name}}, {"role", {net.role}}, {"pins", text_list(net.pins)}}});
    for (const auto &layout : model.layouts)
        if (is_proto_board(layout->type))
            layouts.push_back(layout_json(*layout));
    return json::write_lines({json::Object{{"format", {std::string("hackcad-circuit")}},
                                           {"version", {double(CIRCUIT_VERSION)}},
                                           {"parts", {std::move(parts)}},
                                           {"nets", {std::move(nets)}},
                                           {"layouts", {std::move(layouts)}}}});
}

} // namespace core::electronics
