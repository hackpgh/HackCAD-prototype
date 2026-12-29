/**
 * @file
 * The views of a milled board: `board`, all there is to draw on it (SCR-ELEC-02 E2, E3); `board_check`, the design check
 * (R-ELEC-010 C4 to C7); and `trace_preview` and `spot_preview`, which say what a trace or a part under the pointer would do before
 * the member lets go (UXR-ELEC-003). They give kinds and values; the window words them.
 */
#include "core/electronics/board_check.h"
#include "core/electronics/board_shape.h"
#include "core/electronics/boards.h"
#include "core/electronics/copper.h"
#include "core/electronics/placed.h"
#include "core/electronics/rules.h"
#include "core/json_fields.h"
#include "core/session.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::number_of;
using json_fields::text_of;
using json_fields::yes;
using kernel::Point2;
using Stop = std::function<bool()>;

constexpr double GUIDE_REACH = 0.5; ///< A part snaps to the middle of another one within this (R-ELEC-008 C10).

json::Value optional_json(const std::optional<double> &value) { return value ? json::Value{*value} : json::Value{}; }

json::Value flat_json(const Flat &flat) { return {json::Object{{"points", points_json(flat.core)}, {"radius", {flat.radius}}}}; }

/** What the member reads for a net; empty for none. */
std::string shown(const Model &model, const std::string &net) {
    if (model.netlist)
        for (const auto &one : model.netlist->nets)
            if (one.id == net)
                return shown_name(one);
    return {};
}

json::Value airwire_json(const Model &model, const Airwire &wire) {
    return {json::Object{{"net", {wire.net}},
                         {"shown", {shown(model, wire.net)}},
                         {"from", {wire.from}},
                         {"to", {wire.to}},
                         {"start", wire.start ? point_json(*wire.start) : json::Value{}},
                         {"end", wire.end ? point_json(*wire.end) : json::Value{}}}};
}

json::Value finding_json(const Model &model, const Finding &finding) {
    std::vector<std::string> names;
    for (const auto &net : finding.nets)
        names.push_back(shown(model, net));
    return {json::Object{{"kind", {finding.kind}},
                         {"x", {finding.at.x}},
                         {"y", {finding.at.y}},
                         {"items", text_list(finding.items)},
                         {"nets", text_list(names)},
                         {"measured", optional_json(finding.measured)},
                         {"required", optional_json(finding.required)}}};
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

json::Value part_json(const Model &model, const PlacedPart &part) {
    json::Array pads, holes, marks;
    for (const auto &pad : part.pads)
        pads.push_back({json::Object{{"pin", {pad.pin}},
                                     {"net", {pad.net}},
                                     {"shown", {shown(model, pad.net)}},
                                     {"copper", flat_json(pad.copper)},
                                     {"hole", pad.hole ? flat_json(*pad.hole) : json::Value{}},
                                     {"top", {pad.hole || pad.top}},
                                     {"bottom", {pad.hole || !pad.top}}}});
    for (const auto &hole : part.holes)
        holes.push_back(flat_json(hole));
    for (const auto &mark : part.marks)
        marks.push_back(points_json(mark));
    const auto *listed = model.netlist ? part_named(*model.netlist, part.part) : nullptr;
    return {json::Object{{"part", {part.part}},
                         {"name", {part.library->name}},
                         {"library", {part.library->id}},
                         {"value", {listed ? listed->value : std::string()}},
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

/** The parts of the circuit that are not on the board, with their names from the library. */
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

json::Value copper_json(const Model &model, const Board &board, const char *what) {
    json::Array result;
    if (what == std::string_view("traces"))
        for (const auto &trace : board.traces)
            result.push_back({json::Object{{"id", {trace.id}},
                                           {"net", {trace.net}},
                                           {"shown", {shown(model, trace.net)}},
                                           {"layer", {trace.top ? "top" : "bottom"}},
                                           {"width", {trace.width}},
                                           {"points", points_json(trace.points)},
                                           {"locked", {trace.locked}}}});
    else
        for (const auto &via : board.vias)
            result.push_back({json::Object{{"id", {via.id}},
                                           {"net", {via.net}},
                                           {"shown", {shown(model, via.net)}},
                                           {"x", {via.at.x}},
                                           {"y", {via.at.y}},
                                           {"drill", {via.drill}},
                                           {"size", {via.size}},
                                           {"locked", {via.locked}}}});
    return {std::move(result)};
}

json::Value unknown_layout(const json::Value &args) { return {json::Object{{"layout", {text_of(args, "layout")}}, {"problem", {"The project has no such board."}}}}; }

const Layout *milled(const Model &model, const json::Value &args) {
    const auto *layout = layout_named(model, text_of(args, "layout"));
    return layout && !is_proto_board(layout->type) ? layout : nullptr;
}

json::Value read_board(const Model &model, const json::Value &args) {
    const auto *layout = milled(model, args);
    if (!layout)
        return unknown_layout(args);
    const auto &board = layout->board;
    const auto shape = shape_of(model, *layout);
    const auto *form = std::get_if<BoardShape>(&shape);
    json::Array cut_outs, parts, holes, areas, nets, wires;
    if (form)
        for (const auto &one : form->cut_outs)
            cut_outs.push_back(points_json(one.corners));
    const auto placed = placed_parts(model, *layout);
    for (const auto &one : placed)
        parts.push_back(part_json(model, one));
    for (const auto &one : board.holes)
        holes.push_back({json::Object{{"id", {one.id}}, {"x", {one.at.x}}, {"y", {one.at.y}}, {"diameter", {one.diameter}}}});
    for (const auto &one : board.keep_outs)
        areas.push_back({json::Object{{"id", {one.id}}, {"points", points_json(one.points)}}});
    for (const auto &one : model.netlist ? model.netlist->nets : std::vector<Net>())
        nets.push_back({json::Object{{"id", {one.id}}, {"shown", {shown_name(one)}}}});
    const auto open = airwires(model, placed, copper_of(*layout, placed));
    for (const auto &one : open)
        wires.push_back(airwire_json(model, one));
    return {json::Object{{"layout", {layout->id}},
                         {"problem", {form ? std::string() : std::get<Refusal>(shape).reason}},
                         {"width", {layout->width}},
                         {"height", {layout->height}},
                         {"corner", {board.corner}},
                         {"sketch", {board.outline}},
                         {"outline", points_json(form ? form->outer.corners : std::vector<Point2>())},
                         {"cut_outs", {std::move(cut_outs)}},
                         {"copper", {double(board.copper)}},
                         {"thickness", {board.thickness}},
                         {"parts", {std::move(parts)}},
                         {"unplaced", unplaced_json(model, *layout)},
                         {"traces", copper_json(model, board, "traces")},
                         {"vias", copper_json(model, board, "vias")},
                         {"holes", {std::move(holes)}},
                         {"keep_outs", {std::move(areas)}},
                         {"nets", {std::move(nets)}},
                         {"airwires", {std::move(wires)}},
                         {"rules", rules_json(board)},
                         {"connections", {double(model.netlist ? connections(*model.netlist) : 0)}},
                         {"open", {double(open.size())}}}};
}

json::Value read_check(const Model &model, const json::Value &args, const Stop &stop) {
    const auto *layout = milled(model, args);
    if (!layout)
        return unknown_layout(args);
    const auto checked = check_board(model, *layout, stop);
    json::Array errors, unrouted;
    if (const auto *found = std::get_if<Checked>(&checked)) {
        for (const auto &one : found->errors)
            errors.push_back(finding_json(model, one));
        for (const auto &one : found->unrouted)
            unrouted.push_back(airwire_json(model, one));
    }
    const auto *refused = std::get_if<Refusal>(&checked);
    return {json::Object{{"layout", {layout->id}}, {"problem", {refused ? refused->reason : std::string()}}, {"errors", {std::move(errors)}}, {"unrouted", {std::move(unrouted)}}}};
}

/** The faults that name something that `wanted` takes. */
template <typename Wanted> json::Value faults_of(const Model &model, const Layout &layout, const Stop &stop, Wanted wanted) {
    json::Array result;
    const auto checked = check_board(model, layout, stop);
    if (const auto *found = std::get_if<Checked>(&checked))
        for (const auto &one : found->errors)
            if (std::any_of(one.items.begin(), one.items.end(), wanted))
                result.push_back(finding_json(model, one));
    return {std::move(result)};
}

json::Value trace_answer(const Model &model, const Layout &layout, const Trace &trace, const std::string &finish, const Under &start, const Under &end, const std::string &problem,
                         const Stop &stop) {
    const auto side = [&](const Under &one) {
        return json::Value{json::Object{{"net", {one.net}}, {"shown", {shown(model, one.net)}}, {"pin", {one.pin}}}};
    };
    return {json::Object{{"problem", {problem}},
                         {"points", points_json(trace.points)},
                         {"width", {trace.width}},
                         {"layer", {trace.top ? "top" : "bottom"}},
                         {"finish", {finish}},
                         {"start", side(start)},
                         {"end", side(end)},
                         {"faults", faults_of(model, layout, stop, [&](const std::string &item) { return item == trace.id; })}}};
}

/** A trace while it is drawn, or while a piece of one is dragged: what it would end on, and what it comes too close to. */
json::Value read_trace(const Model &model, const json::Value &args, const Stop &stop) {
    const auto *layout = milled(model, args);
    if (!layout)
        return unknown_layout(args);
    if (const auto id = text_of(args, "trace"); !id.empty()) {
        const auto changed = change_trace(model, args);
        const auto *done = std::get_if<Applied>(&changed);
        const auto &now = done ? *layout_named(done->model, layout->id) : *layout;
        const auto found = std::find_if(now.board.traces.begin(), now.board.traces.end(), [&](const Trace &one) { return one.id == id; });
        if (found == now.board.traces.end())
            return {json::Object{{"problem", {"The board has no such trace."}}}};
        const Under own{.any = true, .net = found->net};
        return trace_answer(model, now, *found, done ? "ok" : "refused", own, own, done ? std::string() : std::get<Refusal>(changed).reason, stop);
    }
    Layout tried = *layout;
    Trace trace{.id = "preview", .net = {}, .top = text_of(args, "layer") == "top", .width = number_of(args, "width", rules_of(layout->board).width), .points = points_of(args.member("points"))};
    if (trace.points.empty())
        return {json::Object{{"problem", {"The trace has no points."}}}};
    const auto copper = copper_of(*layout, placed_parts(model, *layout));
    const auto start = under(copper, trace.points.front(), trace.top, {});
    const auto end = trace.points.size() > 1 ? under(copper, trace.points.back(), trace.top, start.net) : Under{};
    trace.net = start.net;
    std::string finish = "free";
    if (!start.any)
        finish = "no_start";
    else if (end.any && ((!start.net.empty() && start.net == end.net) || (start.pin == end.pin && !start.pin.empty())))
        finish = start.pin == end.pin && !start.pin.empty() ? "free" : "ok";
    else if (end.any)
        finish = start.net.empty() || end.net.empty() ? "unconnected" : "other_net";
    if (trace.net.empty()) // two pins that are joined by finishing here are of one net already in the preview
        trace.net = end.net;
    if (trace.points.size() > 1 && !trace.net.empty())
        tried.board.traces.push_back(trace);
    return trace_answer(model, tried, trace, finish, start, end, {}, stop);
}

/** A part under the pointer: where it would go, with guides to parts it lines up with (R-ELEC-008 C6, C10), and what would be wrong. */
json::Value read_spot(const Model &model, const json::Value &args, const Stop &stop) {
    const auto *layout = milled(model, args);
    if (!layout)
        return unknown_layout(args);
    auto wanted = *args.as<json::Object>();
    const auto designator = text_of(args, "part");
    Point2 at{number_of(args, "x", 0), number_of(args, "y", 0)};
    json::Array guides;
    double near_x = GUIDE_REACH, near_y = GUIDE_REACH;
    std::optional<std::pair<double, std::string>> along_x, along_y;
    for (const auto &one : layout->placements) {
        if (!one.spot || one.part == designator)
            continue;
        if (const double off = std::abs(one.spot->at.x - at.x); off <= near_x) {
            near_x = off;
            along_x = {one.spot->at.x, one.part};
        }
        if (const double off = std::abs(one.spot->at.y - at.y); off <= near_y) {
            near_y = off;
            along_y = {one.spot->at.y, one.part};
        }
    }
    const auto snapped = [&](double x, double y) {
        wanted["x"] = {x};
        wanted["y"] = {y};
        wanted["drop"] = {true};
        return place_on_board(model, {wanted});
    };
    const auto placed = snapped(along_x ? along_x->first : at.x, along_y ? along_y->first : at.y);
    const auto *done = std::get_if<Applied>(&placed);
    if (!done)
        return {json::Object{{"problem", {std::get<Refusal>(placed).reason}}}};
    const auto &now = *layout_named(done->model, layout->id);
    const auto &name = done->name;
    const auto found = std::find_if(now.placements.begin(), now.placements.end(), [&](const Placement &one) { return one.part == name; });
    const auto spot = *found->spot;
    if (along_x && std::abs(spot.at.x - along_x->first) < 1e-6)
        guides.push_back({json::Object{{"axis", {"x"}}, {"at", {along_x->first}}, {"part", {along_x->second}}}});
    if (along_y && std::abs(spot.at.y - along_y->first) < 1e-6)
        guides.push_back({json::Object{{"axis", {"y"}}, {"at", {along_y->first}}, {"part", {along_y->second}}}});
    const auto part = placed_part(done->model, *found);
    return {json::Object{{"problem", {""}},
                         {"x", {spot.at.x}},
                         {"y", {spot.at.y}},
                         {"rotation", {found->rotation}},
                         {"guides", {std::move(guides)}},
                         {"footprint", part ? part_json(done->model, *part) : json::Value{}},
                         {"faults", faults_of(done->model, now, stop, [&](const std::string &item) { return item == name || item.starts_with(name + "."); })}}};
}

const Model &model_of(const Session &session) { return *session.document().snapshot(); }

} // namespace

std::vector<NamedView> board_views() {
    return {{"board", [](const Session &session, const json::Value &args) { return read_board(model_of(session), args); }},
            {"board_check", [](const Session &session, const json::Value &args) { return read_check(model_of(session), args, {}); }},
            {"trace_preview", [](const Session &session, const json::Value &args) { return read_trace(model_of(session), args, {}); }},
            {"spot_preview", [](const Session &session, const json::Value &args) { return read_spot(model_of(session), args, {}); }}};
}

std::vector<ApartView> board_apart_views() {
    return {{"board", [](const Model &model, const json::Value &args, const Stop &) { return read_board(model, args); }},
            {"board_check", &read_check},
            {"trace_preview", &read_trace},
            {"spot_preview", &read_spot}};
}

} // namespace core::electronics
