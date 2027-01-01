// The command `apply_routes` and the view `route_assist` (R-ELEC-012 C5, C8).
#include "core/electronics/board.h"
#include "core/electronics/boards.h"
#include "core/electronics/change_layout.h"
#include "core/electronics/route_assist.h"
#include "core/electronics/rules.h"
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
using json_fields::texts;
using kernel::Point2;

json::Array words(const std::vector<std::string> &all) { return {all.begin(), all.end()}; }

const json::Array &list(const json::Value &args, std::string_view name) {
    static const json::Array NONE;
    const auto *found = args.member(name);
    const auto *result = found ? found->as<json::Array>() : nullptr;
    return result ? *result : NONE;
}

json::Value change_json(const RouteChange &change) {
    json::Array traces, vias, moved;
    for (const auto &one : change.traces)
        traces.push_back({json::Object{{"net", {one.net}}, {"layer", {one.top ? "top" : "bottom"}}, {"width", {one.width}}, {"points", points_json(one.points)}}});
    for (const auto &one : change.vias)
        vias.push_back({json::Object{{"net", {one.net}}, {"x", {one.at.x}}, {"y", {one.at.y}}}});
    for (const auto &one : change.moved)
        moved.push_back({json::Object{{"trace", {one.trace}}, {"points", points_json(one.points)}}});
    return {json::Object{{"remove", {words(change.remove)}}, {"traces", {std::move(traces)}}, {"vias", {std::move(vias)}}, {"moved", {std::move(moved)}}}};
}

json::Value read_assist(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto id = text_of(args, "layout"), net = text_of(args, "net");
    const auto *layout = layout_named(model, id);
    if (!layout || is_proto_board(layout->type) || !model.netlist)
        return {json::Object{{"problem", {"The project has no milled board " + id + "."}}}};
    if (!net.empty() && std::none_of(model.netlist->nets.begin(), model.netlist->nets.end(), [&](const Net &one) { return one.id == net; }))
        return {json::Object{{"problem", {project_commands::unknown("net", net).reason}}}};
    const auto answer = net.empty() ? tidy_routes(model, *layout, stop) : route_net(model, *layout, net, stop);
    if (const auto *refused = std::get_if<Refusal>(&answer))
        return {json::Object{{"problem", {refused->reason}}}};
    const auto &found = std::get<RouteSuggestion>(answer);
    json::Array open;
    for (const auto &one : found.open)
        open.push_back({json::Object{{"from", {one.from}}, {"to", {one.to}}, {"reason", {one.reason}}, {"nets", {words(one.nets)}}, {"pins", {words(one.pins)}}}});
    return {json::Object{{"layout", {id}},
                         {"net", {net}},
                         {"problem", {found.stopped ? "Route assist was stopped." : ""}},
                         {"change", change_json(found.change)},
                         {"routed", {double(found.routed)}},
                         {"open", {std::move(open)}}}};
}

/** Takes a trace or via that is not locked off a board; false when there is none. */
template <typename Item> bool remove_loose(std::vector<Item> &all, const std::string &id) {
    return std::erase_if(all, [&](const Item &one) { return one.id == id && !one.locked; }) > 0;
}

std::optional<Refusal> apply_change(Model &model, Board &board, const json::Value &change) {
    for (const auto &id : texts(change.member("remove")))
        if (!remove_loose(board.traces, id) && !remove_loose(board.vias, id))
            return Refusal{id + " is locked, or is not on the board any longer."};
    for (const auto &one : list(change, "moved")) {
        const auto id = text_of(one, "trace");
        const auto trace = std::find_if(board.traces.begin(), board.traces.end(), [&](const Trace &old) { return old.id == id && !old.locked; });
        if (trace == board.traces.end())
            return Refusal{id + " is locked, or is not on the board any longer."};
        auto points = points_of(one.member("points"));
        const auto same = [](Point2 a, Point2 b) { return std::hypot(a.x - b.x, a.y - b.y) < 1e-6; };
        if (points.size() < 2 || points.size() > MOST_CORNERS || !same(points.front(), trace->points.front()) || !same(points.back(), trace->points.back()))
            return Refusal{"The ends of " + id + " stay where they are."};
        trace->points = std::move(points);
    }
    const auto known = [&](const std::string &net) {
        return std::any_of(model.netlist->nets.begin(), model.netlist->nets.end(), [&](const Net &one) { return one.id == net; });
    };
    const auto least = rules_of(board).least_width;
    for (const auto &one : list(change, "traces")) {
        Trace trace{.id = {}, .net = text_of(one, "net"), .top = text_of(one, "layer") == "top", .width = number_of(one, "width", 0), .points = points_of(one.member("points")), .locked = false};
        if (!known(trace.net))
            return project_commands::unknown("net", trace.net);
        if (trace.points.size() < 2 || trace.points.size() > MOST_CORNERS)
            return Refusal{"A trace has 2 to " + std::to_string(MOST_CORNERS) + " corners."};
        if (trace.width < least - 1e-9 || (trace.top && board.copper == 1))
            return Refusal{"The board cannot have such a trace any longer."};
        trace.id = "trace-" + project_commands::next_number(model, "trace");
        board.traces.push_back(std::move(trace));
    }
    for (const auto &one : list(change, "vias")) {
        Via via{.id = {}, .net = text_of(one, "net"), .at = {number_of(one, "x", 0), number_of(one, "y", 0)}, .drill = VIA_DRILL, .size = VIA_SIZE, .locked = false};
        if (!known(via.net))
            return project_commands::unknown("net", via.net);
        if (board.copper == 1)
            return Refusal{"A via joins two copper layers, and this board has 1."};
        via.id = "via-" + project_commands::next_number(model, "via");
        board.vias.push_back(std::move(via));
    }
    if (board.traces.size() + board.vias.size() + board.holes.size() + board.keep_outs.size() > MOST_ON_BOARD)
        return Refusal{"A board has " + std::to_string(MOST_ON_BOARD) + " traces, vias, holes and areas at most."};
    return std::nullopt;
}

std::variant<Applied, Refusal> apply_routes(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::milled, "Board", [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        const auto old = layout;
        const auto *change = args.member("change");
        if (!change || !result.model.netlist)
            return Refusal{"`args.change` is missing."};
        if (auto refused = apply_change(result.model, layout.board, *change))
            return refused;
        const auto net = text_of(args, "net");
        result.name = net.empty() ? "All traces" : shown_name(*result.model.netlist, net);
        if (const auto why = made_worse(result.model, old, layout))
            return Refusal{*why + " The board stays as it was."};
        return std::nullopt;
    });
}

} // namespace

std::vector<Command> route_commands() { return {{"apply_routes", &apply_routes}}; }

std::vector<NamedView> route_views() {
    return {{"route_assist", [](const Session &session, const json::Value &args) { return read_assist(*session.document().snapshot(), args, {}); }}};
}

std::vector<ApartView> route_apart_views() { return {{"route_assist", &read_assist}}; }

} // namespace core::electronics
