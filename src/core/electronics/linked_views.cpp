#include "core/electronics/linked_views.h"

#include "core/electronics/board_features.h"
#include "core/electronics/board_json.h"
#include "core/electronics/boards.h"
#include "core/electronics/linked.h"
#include "core/electronics/linked_change.h"
#include "core/electronics/netlist.h"
#include "core/electronics/placed.h"
#include "core/session.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

/** A hole as the view has it; a slot is shown by a hole at each of its ends. */
json::Value hole_json(const std::string &id, kernel::Point2 at, double diameter) {
    return {json::Object{{"id", {id}}, {"x", {at.x}}, {"y", {at.y}}, {"diameter", {diameter}}}};
}

json::Value changes_json(const Linked &link) {
    json::Array all;
    for (const auto &one : link.changes) {
        json::Object change{{"what", {one.what}}, {"how", {one.how}}, {"id", {one.id}}, {"name", {one.name}}};
        if (one.at)
            change.emplace("at", point_json(*one.at));
        all.push_back({std::move(change)});
    }
    return {std::move(all)};
}

/** What the panel says of the file and its parts. */
json::Value link_json(const Linked &link) {
    json::Array parts, left_out;
    for (const auto &one : link.parts)
        parts.push_back({json::Object{{"id", {one.id}}, {"part", {one.name}}, {"height", {one.height}}, {"estimated", {one.estimated}}}});
    for (const auto &one : link.left_out)
        left_out.push_back({sentence(one, link)});
    return {json::Object{{"file", {link.file}},
                         {"path", {link.path}},
                         {"format", {link.format}},
                         {"saved", {link.saved}},
                         {"major", {double(link.major)}},
                         {"layers", {double(link.copper)}},
                         {"parts", {std::move(parts)}},
                         {"changes", changes_json(link)},
                         {"left_out", {std::move(left_out)}},
                         {"no_copy", {copy_refused(link)}}}};
}

/** The linked boards with the part that each is, for the tree, and for whoever watches their files. */
json::Value read_links(const Model &model) {
    json::Array all;
    for (const auto &layout : model.layouts) {
        const auto &link = layout->board.link;
        if (!link)
            continue;
        const auto *part = part_of_board(model, layout->id);
        all.push_back({json::Object{{"layout", {layout->id}},
                                    {"part", {part ? part->id : std::string()}},
                                    {"name", {part ? part->name : std::string()}},
                                    {"file", {link->file}},
                                    {"path", {link->path}},
                                    {"hash", {link->hash}},
                                    {"saved", {link->saved}},
                                    {"changes", changes_json(*link)}}});
    }
    return {json::Object{{"boards", {std::move(all)}}}};
}

} // namespace

json::Value linked_board_json(const Model &model, const Layout &layout) {
    const auto &link = *layout.board.link;
    const auto shape = shape_of(link);
    json::Array cut_outs, parts, holes, traces, vias, nets;
    for (const auto &one : shape.cut_outs)
        cut_outs.push_back(points_json(one.corners));
    const auto placed = placed_parts(link);
    std::set<std::string> names;
    for (std::size_t i = 0; i < placed.size(); ++i) {
        parts.push_back(part_json(placed[i], link.parts[i].value));
        for (const auto &pad : placed[i].pads)
            if (!pad.net.empty())
                names.insert(pad.net);
    }
    for (const auto &one : link.holes) {
        holes.push_back(hole_json(one.id, one.at, one.diameter));
        if (one.at.x != one.to.x || one.at.y != one.to.y)
            holes.push_back(hole_json(one.id, one.to, one.diameter));
    }
    std::size_t number = 0;
    for (const auto &one : link.tracks)
        traces.push_back({json::Object{{"id", {"trace-" + std::to_string(++number)}},
                                       {"net", {one.net}},
                                       {"shown", {one.net}},
                                       {"layer", {one.top ? "top" : "bottom"}},
                                       {"width", {one.width}},
                                       {"points", points_json(one.points)},
                                       {"locked", {true}}}});
    number = 0;
    for (const auto &one : link.vias)
        vias.push_back({json::Object{{"id", {"via-" + std::to_string(++number)}},
                                     {"net", {one.net}},
                                     {"shown", {one.net}},
                                     {"x", {one.at.x}},
                                     {"y", {one.at.y}},
                                     {"drill", {one.drill}},
                                     {"size", {one.size}},
                                     {"locked", {true}}}});
    for (const auto &name : names)
        nets.push_back({json::Object{{"id", {name}}, {"shown", {name}}}});
    return {json::Object{{"layout", {layout.id}},
                         {"problem", {""}},
                         {"width", {layout.width}},
                         {"height", {layout.height}},
                         {"corner", {0.0}},
                         {"sketch", {""}},
                         {"outline", points_json(shape.outer.corners)},
                         {"cut_outs", {std::move(cut_outs)}},
                         {"copper", {double(layout.board.copper)}},
                         {"thickness", {link.thickness}},
                         {"parts", {std::move(parts)}},
                         {"unplaced", {json::Array{}}},
                         {"traces", {std::move(traces)}},
                         {"vias", {std::move(vias)}},
                         {"holes", {std::move(holes)}},
                         {"keep_outs", {json::Array{}}},
                         {"nets", {std::move(nets)}},
                         {"airwires", {json::Array{}}},
                         {"extras", {json::Array{}}},
                         {"rules", rules_json(layout.board)},
                         {"connections", {double(model.netlist ? connections(*model.netlist) : 0)}},
                         {"open", {0.0}},
                         {"too_many", {0.0}},
                         {"link", link_json(link)}}};
}

std::vector<NamedView> linked_views() {
    return {{"linked_boards", [](const Session &session, const json::Value &) { return read_links(*session.document().snapshot()); }}};
}

std::vector<ApartView> linked_apart_views() {
    return {{"linked_boards", [](const Model &model, const json::Value &, const std::function<bool()> &) { return read_links(model); }}};
}

} // namespace core::electronics
