#include "core/electronics/board_json.h"

#include "core/electronics/flat.h"
#include "core/electronics/netlist.h"
#include "core/electronics/rules.h"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

json::Value flat_json(const Flat &flat) { return {json::Object{{"points", points_json(flat.core)}, {"radius", {flat.radius}}}}; }

/** A part; `name_of` gives what people read for a net. */
template <typename NameOf> json::Value part_with(const PlacedPart &part, const std::string &value, NameOf name_of) {
    json::Array pads, holes, marks;
    for (const auto &pad : part.pads)
        pads.push_back({json::Object{{"pin", {pad.pin}},
                                     {"net", {pad.net}},
                                     {"shown", {name_of(pad.net)}},
                                     {"copper", flat_json(pad.copper)},
                                     {"hole", pad.hole ? flat_json(*pad.hole) : json::Value{}},
                                     {"top", {pad.hole || pad.top}},
                                     {"bottom", {pad.hole || !pad.top}}}});
    for (const auto &hole : part.holes)
        holes.push_back(flat_json(hole));
    for (const auto &mark : part.marks)
        marks.push_back(points_json(mark));
    return {json::Object{{"part", {part.part}},
                         {"name", {part.library->name}},
                         {"library", {part.library->id}},
                         {"value", {value}},
                         {"x", {part.spot.at.x}},
                         {"y", {part.spot.at.y}},
                         {"rotation", {part.rotation}},
                         {"side", {part.spot.top ? "top" : "bottom"}},
                         {"height", optional_json(part.height())},
                         {"height_typed", {part.spot.height.has_value()}},
                         {"pads", {std::move(pads)}},
                         {"holes", {std::move(holes)}},
                         {"outline", points_json(part.outline)},
                         {"marks", {std::move(marks)}}}};
}

} // namespace

json::Value optional_json(const std::optional<double> &value) { return value ? json::Value{*value} : json::Value{}; }

std::string shown(const Model &model, const std::string &net) {
    if (model.netlist)
        for (const auto &one : model.netlist->nets)
            if (one.id == net)
                return shown_name(one);
    return {};
}

json::Value part_json(const Model &model, const PlacedPart &part) {
    const auto *listed = model.netlist ? part_named(*model.netlist, part.part) : nullptr;
    return part_with(part, listed ? listed->value : std::string(), [&](const std::string &net) { return shown(model, net); });
}

json::Value part_json(const PlacedPart &part, const std::string &value) {
    return part_with(part, value, [](const std::string &net) { return net; });
}

json::Value rules_json(const Board &board) {
    const auto rules = rules_of(board);
    json::Value bit;
    if (board.bit)
        bit = {json::Object{{"kind", {board.bit->pointed ? "v" : "end"}},
                            {"angle", {board.bit->angle}},
                            {"tip", {board.bit->tip}},
                            {"diameter", {board.bit->diameter}},
                            {"depth", {board.bit->depth}}}};
    return {json::Object{{"width", {rules.width}},
                         {"clearance", {rules.clearance}},
                         {"least_width", {rules.least_width}},
                         {"least_clearance", {rules.least_clearance}},
                         {"cut", {rules.cut}},
                         {"checked", {rules.checked}},
                         {"bit", std::move(bit)}}};
}

json::Value unplaced_json(const Model &model, const Layout &layout) {
    json::Array result;
    for (const auto &one : model.netlist ? model.netlist->parts : std::vector<Part>()) {
        if (std::any_of(layout.placements.begin(), layout.placements.end(), [&](const Placement &placed) { return placed.part == one.designator; }))
            continue;
        const auto library = electronic_part(model, one.library);
        result.push_back({json::Object{{"part", {one.designator}}, {"name", {library ? library->name : one.library}}, {"value", {one.value}}, {"footprint", {library != nullptr}}}});
    }
    return {std::move(result)};
}

json::Value nets_json(const Model &model) {
    json::Array nets;
    for (const auto &one : model.netlist ? model.netlist->nets : std::vector<Net>())
        nets.push_back({json::Object{{"id", {one.id}}, {"shown", {shown_name(one)}}}});
    return {std::move(nets)};
}

} // namespace core::electronics
