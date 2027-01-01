// The views `jumper_plan` and `jumper_trace`, and the jumpers in the view `board` (R-ELEC-018).
#include "core/electronics/board.h"
#include "core/electronics/boards.h"
#include "core/electronics/change_layout.h"
#include "core/electronics/jumper.h"
#include "core/electronics/route_assist.h"
#include "core/electronics/route_change.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::number_of;
using json_fields::text_of;

json::Value problem(std::string reason) { return {json::Object{{"problem", {std::move(reason)}}}}; }

/** The board that jumpers are asked for, or why it has none. */
std::variant<const Layout *, Refusal> board_for(const Model &model, const json::Value &args) {
    const auto id = text_of(args, "layout");
    const auto *layout = layout_named(model, id);
    if (!layout || is_proto_board(layout->type) || !model.netlist)
        return Refusal{"The project has no milled board " + id + "."};
    if (layout->board.link)
        return linked_read_only();
    return layout;
}

json::Value read_plan(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto asked = board_for(model, args);
    if (const auto *refused = std::get_if<Refusal>(&asked))
        return problem(refused->reason);
    auto layout = *std::get<const Layout *>(asked);
    auto from = text_of(args, "from"), to = text_of(args, "to");
    if (const auto id = text_of(args, "trace"); !id.empty()) {
        const auto before = layout;
        const auto trace = std::ranges::find(before.board.traces, id, &Trace::id);
        if (trace == before.board.traces.end())
            return problem("The board has no such trace.");
        std::erase_if(layout.board.traces, [&](const Trace &one) { return one.id == id; });
        const auto open = opened(model, before, layout, trace->net);
        if (open.empty())
            return problem("This trace makes no connection of its own, so a jumper in its place would make none. Delete the trace instead.");
        from = open.front().from;
        to = open.front().to;
    }
    const JumperPads pads{number_of(args, "drill", JUMPER_DRILL), number_of(args, "size", JUMPER_SIZE)};
    const auto answer = find_jumper(model, layout, from, to, pads, stop);
    if (const auto *refused = std::get_if<Refusal>(&answer))
        return problem(refused->reason);
    const auto &found = std::get<JumperSuggestion>(answer);
    if (found.stopped)
        return problem("The search for a jumper was stopped.");
    if (!found.jumper)
        return problem(found.problem);
    const auto &jumper = *found.jumper;
    return {json::Object{{"layout", {layout.id}},
                         {"problem", {""}},
                         {"jumper", {json::Object{{"net", {jumper.net}}, {"points", points_json({jumper.from, jumper.to})}, {"drill", {jumper.drill}}, {"size", {jumper.size}}}}},
                         {"steps", {double(steps_of(jumper))}},
                         {"change", change_json(found.change)}}};
}

json::Value read_trace(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto asked = board_for(model, args);
    if (const auto *refused = std::get_if<Refusal>(&asked))
        return problem(refused->reason);
    const auto &before = *std::get<const Layout *>(asked);
    const auto *jumper = jumper_named(before.board, text_of(args, "jumper"));
    if (!jumper)
        return problem("The board has no such jumper.");
    auto without = before;
    std::erase_if(without.board.jumpers, [&](const Jumper &one) { return one.id == jumper->id; });
    const auto answer = route_again(model, before, without, jumper->net, stop);
    if (const auto *refused = std::get_if<Refusal>(&answer))
        return problem(refused->reason);
    const auto &found = std::get<RouteSuggestion>(answer);
    if (found.stopped)
        return problem("The search for a way was stopped.");
    json::Array nets, pins;
    for (const auto &one : found.open) {
        nets.insert(nets.end(), one.nets.begin(), one.nets.end());
        pins.insert(pins.end(), one.pins.begin(), one.pins.end());
    }
    return {json::Object{{"layout", {before.id}},
                         {"problem", {""}},
                         {"made", {found.open.empty()}},
                         {"change", change_json(found.change)},
                         {"nets", {std::move(nets)}},
                         {"pins", {std::move(pins)}}}};
}

/** A view for the session that the window asks apart as well. */
template <json::Value (*read)(const Model &, const json::Value &, const std::function<bool()> &)> json::Value at_once(const Session &session, const json::Value &args) {
    return read(*session.document().snapshot(), args, {});
}

} // namespace

json::Value jumpers_json(const Model &model, const Layout &layout, const std::vector<Copper> &copper) {
    json::Array result;
    for (const auto &one : layout.board.jumpers) {
        const auto pad = std::ranges::find(copper, one.id + ".1", &Copper::item);
        const auto net = one.net.empty() && pad != copper.end() ? pad->net : one.net;
        result.push_back({json::Object{{"id", {one.id}},
                                       {"net", {net}},
                                       {"shown", {net.empty() || !model.netlist ? std::string() : shown_name(*model.netlist, net)}},
                                       {"points", points_json({one.from, one.to})},
                                       {"drill", {one.drill}},
                                       {"size", {one.size}},
                                       {"steps", {double(steps_of(one))}},
                                       {"top", {wires_on_top(layout)}},
                                       {"resistor", {one.resistor}},
                                       {"fits", {spans_resistor(length_of(one))}}}});
    }
    return {std::move(result)};
}

std::vector<NamedView> jumper_views() { return {{"jumper_plan", &at_once<&read_plan>}, {"jumper_trace", &at_once<&read_trace>}}; }

std::vector<ApartView> jumper_apart_views() { return {{"jumper_plan", &read_plan}, {"jumper_trace", &read_trace}}; }

} // namespace core::electronics
