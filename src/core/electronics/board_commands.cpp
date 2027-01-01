/**
 * @file
 * The commands of a milled board (R-ELEC-008 to R-ELEC-011): its outline and layers, the parts on it, traces, vias, holes, keep-out
 * areas and rules. Each is one step of undo. A refusal names the part or the net and gives the reason in a sentence (UXR-ELEC-003).
 */
#include "core/electronics/board.h"
#include "core/electronics/board_shape.h"
#include "core/electronics/boards.h"
#include "core/electronics/change_layout.h"
#include "core/electronics/copper.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/model_parts.h"
#include "core/electronics/placed.h"
#include "core/electronics/rules.h"
#include "core/json_fields.h"
#include "core/library/build.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cmath>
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

using Outcome = std::variant<Applied, Refusal>;
using json_fields::number_of;
using json_fields::text_of;
using json_fields::texts;
using json_fields::yes;
using kernel::Point2;

std::string mm(double length) { return json::write({std::round(length * 1000) / 1000}) + " mm"; }

std::optional<double> given(const json::Value &args, std::string_view name) {
    const auto *found = args.member(name);
    return found && found->as<double>() ? std::optional(*found->as<double>()) : std::nullopt;
}

/** Whether an argument is given as null, which takes a typed value away again. */
bool taken_away(const json::Value &args, std::string_view name) {
    const auto *found = args.member(name);
    return found && !found->as<double>() && !found->as<std::string>() && !found->as<json::Object>();
}

/** Changes the milled board that `args.layout` names; `change(result, layout)` returns why not. */
template <typename Change> Outcome with_board(const Model &before, const json::Value &args, Change change) {
    return change_layout(before, args, Boards::milled, "Board", change);
}

/** Whether a feature is of a type and belongs to a layout, and to a part on it when one is named. */
bool belongs(const Feature &feature, std::string_view type, std::string_view layout, std::string_view part = {}) {
    const auto is = [&](const char *name, std::string_view wanted) {
        const auto found = feature.params.find(name);
        const auto *text = found == feature.params.end() ? nullptr : found->second.as<std::string>();
        return text && *text == wanted;
    };
    return feature.type == type && is("layout", layout) && (part.empty() || is("part", part));
}

template <typename Wanted> bool has_feature(const Model &model, Wanted wanted) {
    return std::any_of(model.parts.begin(), model.parts.end(), [&](const auto &part) {
        return std::any_of(part->features.begin(), part->features.end(), [&](const auto &feature) { return wanted(*feature); });
    });
}

/** Deletes the features that `wanted` takes; the rollback bar stays after the same step (R-HIST-008 C3). */
template <typename Wanted> void erase_features(Model &model, Wanted wanted) {
    for (auto &part : model.parts) {
        if (std::none_of(part->features.begin(), part->features.end(), [&](const auto &feature) { return wanted(*feature); }))
            continue;
        project_commands::replace(part, [&](core::Part &changed) {
            for (std::size_t i = changed.features.size(); i-- > 0;)
                if (wanted(*changed.features[i])) {
                    changed.features.erase(changed.features.begin() + static_cast<std::ptrdiff_t>(i));
                    if (changed.marker && i < *changed.marker)
                        --*changed.marker;
                }
            if (changed.marker && *changed.marker >= changed.features.size())
                changed.marker.reset();
        });
    }
}

/** Takes the form and the layers of a board from the arguments (R-ELEC-008 C1, C2). */
std::optional<Refusal> take_form(const Model &model, Layout &layout, const json::Value &args) {
    auto &board = layout.board;
    const auto width = given(args, "width"), height = given(args, "height"), corner = given(args, "corner");
    if (const auto sketch = text_of(args, "sketch"); !sketch.empty())
        board.outline = sketch;
    else if (taken_away(args, "sketch") || width || height || corner)
        board.outline.clear();
    layout.width = width.value_or(layout.width);
    layout.height = height.value_or(layout.height);
    board.corner = corner.value_or(board.corner);
    board.thickness = given(args, "thickness").value_or(board.thickness);
    if (const auto copper = given(args, "copper")) {
        if (*copper != 1 && *copper != 2)
            return Refusal{"A board that you mill has 1 or 2 copper layers, not " + json::write({*copper}) + "."};
        board.copper = int(*copper);
    }
    if (board.copper == 1) {
        if (!board.vias.empty())
            return Refusal{"The board has " + std::to_string(board.vias.size()) + " vias, which join two copper layers. Delete them first."};
        if (std::any_of(board.traces.begin(), board.traces.end(), [](const Trace &trace) { return trace.top; }))
            return Refusal{"The board has traces on the top copper. Delete them or move them to the bottom first."};
    }
    const auto shape = shape_of(model, layout);
    if (const auto *refused = std::get_if<Refusal>(&shape))
        return *refused;
    layout.width = std::get<BoardShape>(shape).width;
    layout.height = std::get<BoardShape>(shape).height;
    return std::nullopt;
}

Outcome set_board(const Model &before, const json::Value &args) {
    return with_board(before, args, [&](Applied &result, Layout &layout) { return take_form(result.model, layout, args); });
}

/** Gives a part on a board its body, in the part of the project that has the board. */
void add_body(Applied &result, const Layout &layout, const std::string &designator) {
    auto &model = result.model;
    if (has_feature(model, [&](const Feature &one) { return belongs(one, "board_component", layout.id, designator); }))
        return;
    for (std::size_t i = 0; i < model.parts.size(); ++i)
        if (std::any_of(model.parts[i]->features.begin(), model.parts[i]->features.end(), [&](const auto &one) { return belongs(*one, "board", layout.id); })) {
            const auto library = electronic_part(model, part_named(*model.netlist, designator)->library);
            Feature feature{"board_component-" + project_commands::next_number(model, "board_component"), "board_component",
                            project_commands::free_name(model, designator + " " + library->name),
                            json::Object{{"layout", {layout.id}}, {"part", {designator}}}};
            project_commands::append(result, i, std::move(feature));
            return;
        }
}

/** Why a part has no place on a board: it is wired to one, as a motor is. */
std::optional<Refusal> stays_off(const library::Part &part) {
    if (part.electronic->pads.empty())
        return Refusal{part.name + " is not mounted on a board. Insert it into the model and connect it by wires."};
    return std::nullopt;
}

} // namespace

std::variant<std::string, Refusal> part_to_place(Applied &result, const json::Value &args) {
    auto &model = result.model;
    const auto designator = text_of(args, "part"), library = text_of(args, "library");
    if (designator.empty() == library.empty())
        return Refusal{"Name either `args.part`, which is in the circuit, or `args.library`, a part to add to it."};
    if (!designator.empty()) {
        const auto *listed = model.netlist ? part_named(*model.netlist, designator) : nullptr;
        if (!listed)
            return project_commands::unknown("part", designator);
        const auto part = electronic_part(model, listed->library);
        if (!part)
            return Refusal{designator + " has no footprint: HackCAD does not know the library part " + listed->library + "."};
        if (!listed->body.empty())
            return Refusal{designator + " stands in the model as a part of its own, so it cannot be on a board too. The wiring list has its wires."};
        if (auto refused = stays_off(*part))
            return *refused;
        if (!model.library.contains(part->id))
            library::keep(model, *part);
        return designator;
    }
    const auto part = electronic_part(model, library);
    if (!part)
        return Refusal{"The library has no part " + library + " with a footprint."};
    if (auto refused = stays_off(*part))
        return *refused;
    if (model.netlist->parts.size() >= MOST_PARTS)
        return Refusal{"A netlist has " + std::to_string(MOST_PARTS) + " parts at most."};
    if (!model.library.contains(part->id))
        library::keep(model, *part);
    auto netlist = *model.netlist;
    Part added{.designator = free_designator(netlist, part->electronic->prefix),
               .prefix = part->electronic->prefix,
               .library = part->id,
               .value = text_of(args, "value"),
               .pins = part->electronic->pins,
               .ratings = part->electronic->ratings,
               .unknown = {}};
    const auto name = added.designator;
    netlist.parts.push_back(std::move(added));
    model.netlist = std::make_shared<const Netlist>(std::move(netlist));
    return name;
}

std::variant<Applied, Refusal> place_on_board(const Model &before, const json::Value &args) {
    return with_board(before, args, [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        const auto taken = part_to_place(result, args);
        if (const auto *refused = std::get_if<Refusal>(&taken))
            return *refused;
        const auto &designator = std::get<std::string>(taken);
        result.name = designator;
        auto found = std::find_if(layout.placements.begin(), layout.placements.end(), [&](const Placement &one) { return one.part == designator; });
        const bool is_new = found == layout.placements.end();
        const auto x = given(args, "x"), y = given(args, "y");
        if (is_new && (!x || !y))
            return Refusal{designator + " is not on the board yet: give its place as `args.x` and `args.y`."};
        if (is_new)
            found = layout.placements.insert(layout.placements.end(), Placement{.part = designator, .holes = {}, .spot = Spot{}});
        auto &spot = *found->spot;
        spot.at = {x.value_or(spot.at.x), y.value_or(spot.at.y)};
        found->rotation = std::fmod(std::fmod(given(args, "rotation").value_or(found->rotation), 360) + 360, 360);
        if (const auto side = text_of(args, "side"); !side.empty())
            spot.top = side == "top";
        if (const auto height = given(args, "height"))
            spot.height = height;
        else if (taken_away(args, "height"))
            spot.height.reset();
        if (yes(args, "drop", false)) {
            const auto shape = shape_of(result.model, layout);
            const auto library = electronic_part(result.model, part_named(*result.model.netlist, designator)->library);
            if (const auto *form = std::get_if<BoardShape>(&shape))
                snap_to_edge(*library->electronic, form->outer.corners, spot, found->rotation);
        }
        if (is_new)
            add_body(result, layout, designator);
        return std::nullopt;
    });
}

namespace {

Outcome take_off_board(const Model &before, const json::Value &args) {
    const auto designator = text_of(args, "part");
    return change_layout(before, args, Boards::any, "Board", [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        if (std::erase_if(layout.placements, [&](const Placement &one) { return one.part == designator; }) == 0)
            return Refusal{designator + " is not on this board."};
        erase_features(result.model, [&](const Feature &one) { return belongs(one, "board_component", layout.id, designator); });
        result.name = designator;
        return std::nullopt;
    });
}

std::string side_name(bool top) { return top ? "top" : "bottom"; }

/** Puts a pin that is on no net onto one. */
void join(Model &model, const std::string &net, const std::string &pin) {
    auto netlist = *model.netlist;
    std::find_if(netlist.nets.begin(), netlist.nets.end(), [&](const Net &one) { return one.id == net; })->pins.push_back(pin);
    model.netlist = std::make_shared<const Netlist>(std::move(netlist));
}

/** The net of a new trace by what its ends lie on; `connect` lets it join pins that are on no net (R-ELEC-010 C1). */
std::variant<std::string, Refusal> net_between(Model &model, const Under &start, const Under &end, bool connect, bool via) {
    if (!start.any)
        return Refusal{"The trace starts in free space. Start it on a pad, a via or a trace."};
    if (!end.any && !via)
        return Refusal{"The trace ends in free space. Finish it on a pad, a via or a trace of the same net."};
    const auto named = [&](const Under &one) { return shown_name(*model.netlist, one.net); };
    if (!end.any)
        return start.net.empty() ? std::variant<std::string, Refusal>(Refusal{"The pin " + start.pin + " is on no net yet. Connect it to another pin first."})
                                 : start.net;
    if (!start.net.empty() && start.net == end.net)
        return start.net;
    if (!start.net.empty() && !end.net.empty())
        return Refusal{"The trace starts on " + named(start) + " and ends on " + named(end) + ". A trace stays on one net."};
    if (start.pin == end.pin)
        return Refusal{"The trace starts and ends on the same pin, " + start.pin + "."};
    if (!connect) {
        const auto &loose = start.net.empty() ? start : end, &other = start.net.empty() ? end : start;
        return Refusal{"The pin " + loose.pin + " is on no net. Connect it to " + (other.net.empty() ? other.pin : named(other)) + " to finish the trace here."};
    }
    if (start.net.empty() && end.net.empty()) {
        auto netlist = *model.netlist;
        if (netlist.nets.size() >= MOST_NETS)
            return Refusal{"A netlist has " + std::to_string(MOST_NETS) + " nets at most."};
        netlist.nets.push_back({.id = "net-" + project_commands::next_number(model, "net"), .name = "", .role = "signal", .pins = {start.pin, end.pin}, .unknown = {}});
        const auto id = netlist.nets.back().id;
        model.netlist = std::make_shared<const Netlist>(std::move(netlist));
        return id;
    }
    const auto net = start.net.empty() ? end.net : start.net;
    join(model, net, start.net.empty() ? start.pin : end.pin);
    return net;
}

std::optional<Refusal> layer_refused(const Board &board, bool top) {
    if (top && board.copper == 1)
        return Refusal{"This board has copper on the bottom only. Draw the trace on the bottom, or give the board 2 copper layers."};
    return std::nullopt;
}

std::optional<Refusal> width_refused(const Board &board, std::string_view what, double width, double least) {
    if (width >= least - 1e-9)
        return std::nullopt;
    return Refusal{"below_bit_minimum: " + std::string(what) + " of " + mm(width) + " is less than " +
                   (board.bit ? "this bit can mill at this depth" : "a board is milled with") + ". The smallest is " + mm(least) + "."};
}

std::optional<Refusal> too_much(const Board &board) {
    if (board.traces.size() + board.vias.size() + board.holes.size() + board.keep_outs.size() < MOST_ON_BOARD)
        return std::nullopt;
    return Refusal{"A board has " + std::to_string(MOST_ON_BOARD) + " traces, vias, holes and areas at most."};
}

/** Points without those that repeat the one before. */
std::vector<Point2> clean(const std::vector<Point2> &points) {
    std::vector<Point2> result;
    for (const auto &point : points)
        if (result.empty() || std::hypot(point.x - result.back().x, point.y - result.back().y) > 1e-6)
            result.push_back(point);
    return result;
}

std::optional<Refusal> via_refused(const Board &board, const Via &via) {
    if (board.copper == 1)
        return Refusal{"A via joins two copper layers, and this board has 1. Give the board 2 copper layers first."};
    if (via.size <= via.drill)
        return Refusal{"The copper ring of a via is wider than its hole: " + mm(via.size) + " is not more than " + mm(via.drill) + "."};
    return too_much(board);
}

Outcome add_trace(const Model &before, const json::Value &args) {
    return with_board(before, args, [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        auto &board = layout.board;
        Trace trace{.id = {}, .net = {}, .top = text_of(args, "layer") == "top", .points = clean(points_of(args.member("points")))};
        if (auto refused = layer_refused(board, trace.top))
            return refused;
        if (auto refused = too_much(board))
            return refused;
        if (trace.points.size() < 2)
            return Refusal{"A trace goes from one place to another."};
        if (trace.points.size() > MOST_CORNERS)
            return Refusal{"A trace has " + std::to_string(MOST_CORNERS) + " corners at most."};
        const auto rules = rules_of(board);
        trace.width = given(args, "width").value_or(rules.width);
        if (auto refused = width_refused(board, "A trace", trace.width, rules.least_width))
            return refused;
        const auto copper = copper_of(layout, placed_parts(result.model, layout));
        auto start = under(copper, trace.points.front(), trace.top, {});
        const auto end = under(copper, trace.points.back(), trace.top, start.net);
        if (end.any && start.net != end.net) // where several nets meet, one that both ends have
            start = under(copper, trace.points.front(), trace.top, end.net);
        const bool via = yes(args, "via", false) && !end.any;
        const auto net = net_between(result.model, start, end, yes(args, "connect", false), via);
        if (const auto *refused = std::get_if<Refusal>(&net))
            return *refused;
        trace.net = std::get<std::string>(net);
        if (via) {
            Via made{.id = "via-" + project_commands::next_number(result.model, "via"), .net = trace.net, .at = trace.points.back(), .drill = VIA_DRILL, .size = VIA_SIZE};
            if (auto refused = via_refused(board, made))
                return refused;
            board.vias.push_back(std::move(made));
        }
        trace.id = "trace-" + project_commands::next_number(result.model, "trace");
        result.name = shown_name(*result.model.netlist, trace.net);
        board.traces.push_back(std::move(trace));
        return std::nullopt;
    });
}

/** Moves a straight piece of a trace across itself. Its pads stay: at an end of the trace a piece is added that leads to the old end. */
std::vector<Point2> moved_piece(std::vector<Point2> points, std::size_t piece, Point2 by) {
    const auto a = points[piece], b = points[piece + 1];
    const double length = std::hypot(b.x - a.x, b.y - a.y);
    const Point2 across{-(b.y - a.y) / length, (b.x - a.x) / length};
    const double far_as = by.x * across.x + by.y * across.y;
    if (piece + 2 == points.size())
        points.push_back(points.back());
    if (piece == 0) {
        points.insert(points.begin(), points.front());
        ++piece;
    }
    for (const auto i : {piece, piece + 1})
        points[i] = {points[i].x + across.x * far_as, points[i].y + across.y * far_as};
    return clean(points);
}

} // namespace

std::variant<Applied, Refusal> change_trace(const Model &before, const json::Value &args) {
    return with_board(before, args, [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        auto &board = layout.board;
        const auto id = text_of(args, "trace");
        const auto found = std::find_if(board.traces.begin(), board.traces.end(), [&](const Trace &one) { return one.id == id; });
        if (found == board.traces.end())
            return project_commands::unknown("trace", id);
        Trace trace = *found;
        result.name = shown_name(*result.model.netlist, trace.net);
        if (const auto *points = args.member("points"))
            trace.points = clean(points_of(points));
        if (const auto segment = given(args, "segment")) {
            const auto *by = args.member("by");
            if (*segment + 1 >= double(trace.points.size()) || !by)
                return Refusal{"`args.segment` is a piece of the trace, counted from 0, and `args.by` how far it moves."};
            trace.points = moved_piece(trace.points, std::size_t(*segment), {number_of(*by, "x", 0), number_of(*by, "y", 0)});
        }
        if (trace.points.size() < 2 || trace.points.size() > MOST_CORNERS)
            return Refusal{"A trace has 2 to " + std::to_string(MOST_CORNERS) + " corners."};
        if (const auto width = given(args, "width")) {
            trace.width = *width;
            if (auto refused = width_refused(board, "A trace", trace.width, rules_of(board).least_width))
                return refused;
        }
        if (const auto layer = text_of(args, "layer"); !layer.empty())
            trace.top = layer == "top";
        if (auto refused = layer_refused(board, trace.top))
            return refused;
        // Only an end that is put somewhere else must find copper: one that a moved part left behind can still be made wider.
        const bool other_side = trace.top != found->top;
        Layout others = layout;
        std::erase_if(others.board.traces, [&](const Trace &one) { return one.id == id; });
        const auto copper = copper_of(others, placed_parts(result.model, layout));
        const auto same = [](Point2 a, Point2 b) { return std::hypot(a.x - b.x, a.y - b.y) < 1e-6; };
        for (const auto &[now, was] : {std::pair(trace.points.front(), found->points.front()), std::pair(trace.points.back(), found->points.back())}) {
            if (same(now, was) && !other_side)
                continue;
            const auto lies_on = under(copper, now, trace.top, trace.net);
            if (!lies_on.any)
                return Refusal{"The trace of " + result.name + " would end in free space on the " + side_name(trace.top) + "."};
            if (lies_on.net != trace.net)
                return Refusal{"The trace of " + result.name + " would end on " +
                               (lies_on.net.empty() ? "the pin " + lies_on.pin + ", which is on no net" : shown_name(*result.model.netlist, lies_on.net)) + ". A trace stays on one net."};
        }
        *found = std::move(trace);
        return std::nullopt;
    });
}

namespace {

Outcome lock_traces(const Model &before, const json::Value &args) {
    const auto ids = texts(args.member("traces"));
    return with_board(before, args, [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        const bool locked = yes(args, "locked", true);
        for (const auto &id : ids) {
            bool found = false;
            const auto lock = [&](auto &list) {
                for (auto &one : list)
                    if (one.id == id) {
                        one.locked = locked;
                        found = true;
                    }
            };
            lock(layout.board.traces);
            lock(layout.board.vias);
            if (!found)
                return project_commands::unknown("traces", id);
        }
        result.name = locked ? "Lock trace" : "Unlock trace";
        return std::nullopt;
    });
}

Outcome delete_board_items(const Model &before, const json::Value &args) {
    const auto ids = texts(args.member("items"));
    const auto net = text_of(args, "net");
    if (ids.empty() == net.empty())
        return Refusal{"Name either `args.items` or `args.net`."};
    return with_board(before, args, [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        auto &board = layout.board;
        std::size_t gone = 0;
        const auto listed = [&](const auto &one) { return std::find(ids.begin(), ids.end(), one.id) != ids.end(); };
        const auto of_net = [&](const auto &one) { return one.net == net; };
        if (net.empty()) {
            gone = std::erase_if(board.traces, listed) + std::erase_if(board.vias, listed) + std::erase_if(board.holes, listed) + std::erase_if(board.keep_outs, listed);
            if (gone != ids.size())
                return Refusal{"`args.items` names something that is not on the board."};
            result.name = ids.size() == 1 ? ids.front() : std::to_string(ids.size()) + " items";
            return std::nullopt;
        }
        gone = std::erase_if(board.traces, of_net) + std::erase_if(board.vias, of_net);
        result.name = shown_name(*result.model.netlist, net);
        return gone == 0 ? std::optional(Refusal{result.name + " has no traces on this board."}) : std::nullopt;
    });
}

Outcome add_via(const Model &before, const json::Value &args) {
    return with_board(before, args, [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        Via via{.id = {}, .net = text_of(args, "net"), .at = {number_of(args, "x", 0), number_of(args, "y", 0)},
                .drill = number_of(args, "drill", VIA_DRILL), .size = number_of(args, "size", VIA_SIZE)};
        const auto &nets = result.model.netlist->nets;
        if (std::none_of(nets.begin(), nets.end(), [&](const Net &one) { return one.id == via.net; }))
            return project_commands::unknown("net", via.net);
        if (auto refused = via_refused(layout.board, via))
            return refused;
        via.id = "via-" + project_commands::next_number(result.model, "via");
        result.name = via.id;
        layout.board.vias.push_back(std::move(via));
        return std::nullopt;
    });
}

Outcome add_board_hole(const Model &before, const json::Value &args) {
    return with_board(before, args, [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        if (auto refused = too_much(layout.board))
            return refused;
        layout.board.holes.push_back({.id = "drill-" + project_commands::next_number(result.model, "drill"),
                                      .at = {number_of(args, "x", 0), number_of(args, "y", 0)},
                                      .diameter = number_of(args, "diameter", 0)});
        result.name = "Hole";
        return std::nullopt;
    });
}

Outcome change_board_hole(const Model &before, const json::Value &args) {
    return with_board(before, args, [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        const auto id = text_of(args, "hole");
        for (auto &hole : layout.board.holes)
            if (hole.id == id) {
                hole.at = {number_of(args, "x", hole.at.x), number_of(args, "y", hole.at.y)};
                hole.diameter = number_of(args, "diameter", hole.diameter);
                result.name = "Hole";
                return std::nullopt;
            }
        return project_commands::unknown("hole", id);
    });
}

Outcome add_keep_out(const Model &before, const json::Value &args) {
    return with_board(before, args, [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        if (auto refused = too_much(layout.board))
            return refused;
        auto points = clean(points_of(args.member("points")));
        if (points.size() < 3 || points.size() > MOST_CORNERS)
            return Refusal{"A keep-out area has 3 to " + std::to_string(MOST_CORNERS) + " corners."};
        layout.board.keep_outs.push_back({.id = "keepout-" + project_commands::next_number(result.model, "keepout"), .points = std::move(points)});
        result.name = "Keep-out area";
        return std::nullopt;
    });
}

Outcome set_board_rules(const Model &before, const json::Value &args) {
    return with_board(before, args, [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        auto &board = layout.board;
        result.name = "Board rules";
        if (const auto *bit = args.member("bit")) {
            board.bit.reset();
            if (bit->as<json::Object>()) {
                board.bit = Bit{.pointed = text_of(*bit, "kind") != "end", .angle = number_of(*bit, "angle", 30), .tip = number_of(*bit, "tip", 0.1),
                                .diameter = number_of(*bit, "diameter", 0), .depth = number_of(*bit, "depth", 0.1)};
                if (auto problem = bit_problem(*board.bit))
                    return Refusal{*problem};
            }
        }
        const auto rules = rules_of(board);
        const auto take = [&](const char *name, std::string_view what, std::optional<double> &into, double least) -> std::optional<Refusal> {
            if (taken_away(args, name))
                into.reset();
            const auto typed = given(args, name);
            if (!typed)
                return std::nullopt;
            into = typed;
            return width_refused(board, what, *typed, least);
        };
        if (auto refused = take("width", "A trace width", board.width, rules.least_width))
            return refused;
        return take("clearance", "A clearance", board.clearance, rules.least_clearance);
    });
}

} // namespace

const Layout *layout_named(const Model &model, std::string_view id) {
    const auto found = std::find_if(model.layouts.begin(), model.layouts.end(), [&](const auto &one) { return one->id == id; });
    return found == model.layouts.end() ? nullptr : found->get();
}

std::optional<Refusal> begin_board(Model &model, Layout &layout, const json::Value &args) {
    if (text_of(args, "sketch").empty() && (!given(args, "width") || !given(args, "height")))
        return Refusal{"A milled board needs `args.width` and `args.height` in mm, or `args.sketch` with its outline."};
    if (auto refused = take_form(model, layout, args))
        return refused;
    const auto name = project_commands::PartNames(model).take("Board");
    core::Part part{"part-" + project_commands::next_number(model, "part"), name, {}};
    part.features.push_back(std::make_shared<const Feature>(Feature{"board-" + project_commands::next_number(model, "board"), "board",
                                                                   project_commands::free_name(model, name), json::Object{{"layout", {layout.id}}}}));
    model.parts.push_back(std::make_shared<const core::Part>(std::move(part)));
    return std::nullopt;
}

void follow_deleted(const Model &before, Model &model) {
    std::vector<std::string> gone;
    for (auto &layout : model.layouts) {
        const auto is_board = [&](const Feature &one) { return belongs(one, "board", layout->id); };
        if (is_proto_board(layout->type) || !has_feature(before, is_board))
            continue;
        if (!has_feature(model, is_board)) {
            gone.push_back(layout->id);
            continue;
        }
        const auto lost = [&](const Placement &one) {
            const auto is_body = [&](const Feature &feature) { return belongs(feature, "board_component", layout->id, one.part); };
            return has_feature(before, is_body) && !has_feature(model, is_body);
        };
        if (std::any_of(layout->placements.begin(), layout->placements.end(), lost)) {
            auto changed = *layout;
            std::erase_if(changed.placements, lost);
            layout = std::make_shared<const Layout>(std::move(changed));
        }
    }
    for (const auto &id : gone) {
        std::erase_if(model.layouts, [&](const auto &one) { return one->id == id; });
        erase_features(model, [&](const Feature &one) { return belongs(one, "board_component", id); });
    }
    forget_bodies(before, model);
}

void forget_part(Model &model, const Netlist &netlist, const std::string &designator) {
    for (auto &layout : model.layouts) {
        const auto id = layout->id;
        erase_features(model, [&](const Feature &one) { return belongs(one, "board_component", id, designator); });
        auto changed = *layout;
        const auto taken = std::erase_if(changed.placements, [&](const Placement &placement) { return placement.part == designator; });
        if (forget_nets(changed, netlist) || taken > 0)
            layout = std::make_shared<const Layout>(std::move(changed));
    }
}

bool forget_nets(Layout &layout, const Netlist &netlist) {
    const auto lost = [&](const auto &one) { return !one.net.empty() && !net_with(netlist, one.net); };
    const auto count = std::erase_if(layout.board.traces, lost) + std::erase_if(layout.board.vias, lost);
    return loosen_nets(layout, netlist) || count > 0;
}

bool loosen_nets(Layout &layout, const Netlist &netlist) {
    auto count = std::erase_if(layout.rails, [&](const auto &rail) { return !net_with(netlist, rail.second); });
    const auto loosen = [&](auto &list) {
        for (auto &one : list)
            if (!one.net.empty() && !net_with(netlist, one.net)) {
                one.net.clear();
                ++count;
            }
    };
    loosen(layout.board.traces);
    loosen(layout.board.vias);
    loosen(layout.wires);
    return count > 0;
}

bool rename_net(Layout &layout, const std::string &from, const std::string &into) {
    bool any = false;
    const auto take = [&](std::string &net) {
        if (net == from) {
            net = into;
            any = true;
        }
    };
    for (auto &trace : layout.board.traces)
        take(trace.net);
    for (auto &via : layout.board.vias)
        take(via.net);
    for (auto &wire : layout.wires)
        take(wire.net);
    for (auto &[rail, net] : layout.rails)
        take(net);
    return any;
}

void merge_copper(Model &model, const std::string &from, const std::string &into) {
    for (auto &layout : model.layouts)
        if (auto changed = *layout; rename_net(changed, from, into))
            layout = std::make_shared<const Layout>(std::move(changed));
}

/** The member goes on in HackCAD: KiCad is not suggested for this board again (R-ELEC-013 C4). */
Outcome decline_kicad(const Model &before, const json::Value &args) {
    return with_board(before, args, [](Applied &, Layout &layout) -> std::optional<Refusal> {
        layout.board.stays_here = true;
        return std::nullopt;
    });
}

std::vector<Command> board_commands() {
    return {{"set_board", &set_board},
            {"place_on_board", &place_on_board},
            {"take_off_board", &take_off_board},
            {"add_trace", &add_trace},
            {"change_trace", &change_trace},
            {"lock_traces", &lock_traces},
            {"delete_board_items", &delete_board_items},
            {"add_via", &add_via},
            {"add_board_hole", &add_board_hole},
            {"change_board_hole", &change_board_hole},
            {"add_keep_out", &add_keep_out},
            {"set_board_rules", &set_board_rules},
            {"decline_kicad", &decline_kicad}};
}

} // namespace core::electronics
