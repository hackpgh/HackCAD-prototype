/**
 * @file
 * The view `netlist` of the module `electronics`: the parts, the nets with the names people see and their connections
 * (R-ELEC-001 C5), and the layouts, for the Wires panel (SCR-ELEC-01 E8) and the export (R-ELEC-002).
 */
#include "core/electronics/module.h"

#include "core/session.h"
#include "core/electronics/board_features.h"
#include "core/electronics/boards.h"
#include "core/electronics/case_commands.h"
#include "core/electronics/cutout_commands.h"
#include "core/electronics/enclosure_commands.h"
#include "core/electronics/layout.h"
#include "core/electronics/module_commands.h"
#include "core/electronics/netlist.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

json::Value read_now(const Session &session, const json::Value &) { return read_netlist(*session.document().snapshot()); }

} // namespace

bool is_electronics(const Model &model) {
    return model.based_on == "electronics" || model.type == "electronics" || model.netlist ||
           std::find(model.tool_sets.begin(), model.tool_sets.end(), "electronics") != model.tool_sets.end();
}

json::Value read_netlist(const Model &model) {
    json::Array parts, nets, layouts;
    if (model.netlist) {
        for (const auto &part : model.netlist->parts) {
            json::Array pins;
            for (const auto &pin : part.pins)
                pins.push_back({json::Object{{"number", {pin.number}}, {"name", {pin.name}}, {"role", {pin.role}}}});
            parts.push_back({json::Object{{"designator", {part.designator}},
                                          {"library", {part.library}},
                                          {"value", {part.value}},
                                          {"body", {part.body}},
                                          {"pins", {std::move(pins)}},
                                          {"ratings", {ratings_json(part.ratings)}}}});
        }
        for (const auto &net : model.netlist->nets)
            nets.push_back({json::Object{{"id", {net.id}},
                                         {"name", {net.name}},
                                         {"shown", {shown_name(net)}},
                                         {"role", {net.role}},
                                         {"pins", text_list(net.pins)},
                                         {"connections", {double(connections(net))}}}});
    }
    for (const auto &layout : model.layouts) {
        const auto *part = part_of_board(model, layout->id);
        json::Array jumpers;
        for (const auto &jumper : layout->board.jumpers)
            jumpers.push_back({jumper.id});
        layouts.push_back({json::Object{{"id", {layout->id}},
                                        {"type", {layout->type}},
                                        {"name", {layout_name(*layout)}},
                                        {"part", {part ? part->name : std::string()}},
                                        {"columns", {double(layout->columns)}},
                                        {"rows", {double(layout->rows)}},
                                        {"width", {layout->width}},
                                        {"height", {layout->height}},
                                        {"wires", {double(layout->wires.size())}},
                                        {"jumpers", {std::move(jumpers)}}}});
    }
    json::Array cables;
    if (model.netlist)
        for (const auto &cable : model.netlist->cables)
            cables.push_back({json::Object{{"id", {cable.id}}, {"name", {cable.name}}, {"way", {cable.way}}}});
    return {json::Object{{"netlist", model.netlist ? json::Value{model.netlist->id} : json::Value{}},
                         {"electronics", {is_electronics(model)}},
                         {"parts", {std::move(parts)}},
                         {"nets", {std::move(nets)}},
                         {"connections", {double(model.netlist ? connections(*model.netlist) : 0)}},
                         {"layouts", {std::move(layouts)}},
                         {"cables", {std::move(cables)}}}};
}

std::vector<NamedView> views() {
    auto all = board_views();
    all.insert(all.begin(), {"netlist", &read_now});
    for (const auto &more : {linked_views(), route_views(), jumper_views(), promote_views(), breadboard_views(), proto_views(), wiring_views(), schematic_views(), module_views(), enclosure_views(), cutout_views(), case_views()})
        all.insert(all.end(), more.begin(), more.end());
    return all;
}

std::vector<ApartView> apart_views() {
    auto all = board_apart_views();
    for (const auto &more : {linked_apart_views(), route_apart_views(), jumper_apart_views(), promote_apart_views(), breadboard_apart_views(), proto_apart_views(), wiring_apart_views(), schematic_apart_views(), module_apart_views(), enclosure_apart_views(), cutout_apart_views(), case_apart_views()})
        all.insert(all.end(), more.begin(), more.end());
    return all;
}

} // namespace core::electronics
