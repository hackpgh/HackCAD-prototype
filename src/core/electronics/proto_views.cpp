/**
 * @file
 * The views of a proto board: `proto_board`, all there is to draw on it with the holes that are joined and what is in them (SCR-ELEC-01
 * E2, R-ELEC-005); `joined_holes`, the same for one hole; and `hole_preview`, which holes a part under the pointer would go into
 * (R-ELEC-004 C1). They give kinds and values; the window words them, but for the reason why a part does not fit.
 */
#include "core/electronics/board_json.h"
#include "core/electronics/boards.h"
#include "core/electronics/holes.h"
#include "core/electronics/legs.h"
#include "core/electronics/netlist.h"
#include "core/electronics/placed.h"
#include "core/electronics/wiring.h"
#include "core/json_fields.h"
#include "core/session.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::number_of;
using json_fields::text_of;
using kernel::Point2;
using Stop = std::function<bool()>;

/** What is in the holes of a board. */
struct Contents {
    struct Leg {
        std::string part, pin, hole;
    };
    std::vector<std::vector<Leg>> legs;                              ///< By group, as Holes::joined.
    std::vector<std::vector<std::pair<std::size_t, std::string>>> wires; ///< The wire and the hole of each end.
    std::vector<std::vector<std::string>> nets;                      ///< Those of the legs, the wires and the rail, each once.
};

Contents contents_of(const Model &model, const Layout &layout, const Holes &holes, const Wiring &wiring) {
    Contents result;
    result.legs.resize(holes.joined.size());
    result.wires.resize(holes.joined.size());
    result.nets.resize(holes.joined.size());
    const auto on_net = [&](std::size_t group, const std::string &net) {
        auto &nets = result.nets[group];
        if (!net.empty() && std::ranges::find(nets, net) == nets.end())
            nets.push_back(net);
    };
    for (const auto &placement : layout.placements)
        for (const auto &[pin, name] : placement.holes)
            if (const auto *hole = holes.named(name)) {
                result.legs[hole->group].push_back({placement.part, pin, name});
                const auto *net = model.netlist ? net_of(*model.netlist, placement.part + "." + pin) : nullptr;
                on_net(hole->group, net ? net->id : std::string());
            }
    for (std::size_t i = 0; i < layout.wires.size(); ++i)
        for (const auto &name : {layout.wires[i].from, layout.wires[i].to})
            if (const auto *hole = holes.named(name)) {
                result.wires[hole->group].emplace_back(i, name);
                on_net(hole->group, wiring.nets[i]);
            }
    for (const auto &[rail, net] : layout.rails)
        if (const auto *hole = holes.named(rail + "1"))
            on_net(hole->group, net);
    return result;
}

/** The name of a pin that says something, such as `anode` or `D9`; a plain number does not. */
std::string pin_name(const Model &model, const std::string &part, const std::string &pin) {
    const auto *listed = model.netlist ? part_named(*model.netlist, part) : nullptr;
    if (listed)
        for (const auto &one : listed->pins)
            if (one.number == pin && !one.name.empty())
                return one.name;
    return pin.find_first_not_of("0123456789") == std::string::npos ? std::string() : pin;
}

/** Holes that are joined and what is in them; a list that would be empty is left out, as a perfboard has 10 000 pads. */
json::Object joined_json(const Model &model, const Holes &holes, const Contents &contents, std::size_t group) {
    json::Array runs, legs, wires, nets;
    for (const auto &run : holes.joined[group].runs) {
        json::Object one{{"kind", {run.kind}}, {"column", {double(run.column)}}, {"last_column", {double(run.last_column)}}};
        if (!run.rail.empty())
            one.emplace("rail", json::Value{run.rail});
        else {
            one.emplace("row", json::Value{run.row});
            one.emplace("last_row", json::Value{run.last_row});
        }
        if (run.board > 1)
            one.emplace("board", json::Value{double(run.board)});
        runs.push_back({std::move(one)});
    }
    for (const auto &leg : contents.legs[group])
        legs.push_back({json::Object{{"part", {leg.part}}, {"pin", {leg.pin}}, {"name", {pin_name(model, leg.part, leg.pin)}}, {"hole", {leg.hole}}}});
    for (const auto &[wire, hole] : contents.wires[group])
        wires.push_back({json::Object{{"wire", {double(wire)}}, {"hole", {hole}}}});
    for (const auto &net : contents.nets[group])
        nets.push_back({json::Object{{"id", {net}}, {"shown", {shown(model, net)}}}});
    json::Object result{{"runs", {std::move(runs)}}};
    const auto add = [&](const char *name, json::Array list) {
        if (!list.empty())
            result.emplace(name, json::Value{std::move(list)});
    };
    add("legs", std::move(legs));
    add("wires", std::move(wires));
    add("nets", std::move(nets));
    return result;
}

/** The part of a line from `out` to the middle of an outline that lies outside it, to draw a lead by; nothing when the hole is under the body. */
std::optional<std::vector<Point2>> lead_line(const std::vector<Point2> &outline, Point2 out, Point2 middle) {
    if (outline.empty() || inside(outline, out))
        return std::nullopt;
    double low = 0, high = 1; // of the way from the hole to the middle
    for (int step = 0; step < 20; ++step) {
        const double half = (low + high) / 2;
        (inside(outline, {out.x + ((middle.x - out.x) * half), out.y + ((middle.y - out.y) * half)}) ? high : low) = half;
    }
    return std::vector<Point2>{out, {out.x + ((middle.x - out.x) * high), out.y + ((middle.y - out.y) * high)}};
}

/** A part drawn with its pads at the holes that its legs reach. */
json::Value proto_part(const Model &model, const Placement &placement, const std::vector<std::optional<Point2>> &at, const std::optional<double> &span) {
    auto part = placed_part(model, placement);
    if (!part)
        return {};
    for (std::size_t i = 0; i < part->pads.size() && i < at.size(); ++i) {
        if (!at[i])
            continue;
        const auto &pad = part->library->electronic->pads[i];
        const auto was = on_board(part->spot, part->rotation, pad.at);
        const auto move = [&](Flat &flat) {
            for (auto &point : flat.core)
                point = {point.x + at[i]->x - was.x, point.y + at[i]->y - was.y};
        };
        move(part->pads[i].copper);
        if (part->pads[i].hole)
            move(*part->pads[i].hole);
    }
    if (span) { // the leads as they are bent, instead of those of the footprint
        std::erase_if(part->marks, [&](const auto &mark) { return std::ranges::any_of(mark, [&](Point2 point) { return !inside(part->outline, point); }); });
        for (const auto &hole : at)
            if (auto line = hole ? lead_line(part->outline, *hole, part->spot.at) : std::nullopt)
                part->marks.push_back(std::move(*line));
    }
    auto result = part_json(model, *part);
    auto &fields = std::get<json::Object>(result.content);
    json::Array legs;
    for (const auto &[pin, hole] : placement.holes)
        legs.push_back({json::Object{{"pin", {pin}}, {"name", {pin_name(model, placement.part, pin)}}, {"hole", {hole}}}});
    fields.emplace("legs", json::Value{std::move(legs)});
    fields.emplace("span", optional_json(span));
    return result;
}

const Layout *proto(const Model &model, const json::Value &args) {
    const auto *layout = layout_named(model, text_of(args, "layout"));
    return layout && is_proto_board(layout->type) ? layout : nullptr;
}

json::Value unknown_layout(const json::Value &args) { return {json::Object{{"layout", {text_of(args, "layout")}}, {"problem", {"The project has no such board."}}}}; }

json::Value pairs_json(const std::vector<Bridge> &bridges) {
    json::Array result;
    for (const auto &one : bridges)
        result.push_back({json::Object{{"from", {one.from}}, {"to", {one.to}}}});
    return {std::move(result)};
}

json::Value terminal_json(const Terminal &one) {
    json::Object fields{{"hole", {one.hole}}, {"x", {one.at.x}}, {"y", {one.at.y}}};
    fields.emplace(one.pin.empty() ? "rail" : "pin", json::Value{one.what()});
    return {std::move(fields)};
}

json::Value wires_json(const Model &model, const Layout &layout, const Wiring &wiring) {
    json::Array result;
    for (std::size_t i = 0; i < layout.wires.size(); ++i) {
        const auto &wire = layout.wires[i];
        const auto *net = model.netlist ? net_with(*model.netlist, wiring.nets[i]) : nullptr;
        const bool flat = wire.style != "flexible";
        result.push_back({json::Object{{"from", {wire.from}},
                                       {"to", {wire.to}},
                                       {"bends", text_list(wire.bends)},
                                       {"style", {flat ? "flat" : "flexible"}},
                                       {"side", {wire.below ? "bottom" : "top"}},
                                       {"length", optional_json(flat ? flat_length(wire, wiring.bare) : std::nullopt)},
                                       {"colour", {wire_colour(net)}},
                                       {"net", {wiring.nets[i]}},
                                       {"shown", {shown(model, wiring.nets[i])}}}});
    }
    return {std::move(result)};
}

json::Value connections_json(const Model &model, const Wiring &wiring) {
    json::Array result;
    for (const auto &one : wiring.connections)
        result.push_back({json::Object{{"net", {one.net}}, {"shown", {shown(model, one.net)}}, {"from", terminal_json(one.from)}, {"to", terminal_json(one.to)}, {"made", {one.made}}}});
    return {std::move(result)};
}

json::Value extras_json(const Wiring &wiring) {
    json::Array result;
    for (const auto &one : wiring.extras) {
        const auto *kind = one.kind == Extra::Kind::wire ? "wire" : one.kind == Extra::Kind::bridge ? "bridge" : "holes";
        result.push_back({json::Object{{"kind", {kind}}, {"place", {double(one.place)}}, {"hole", {one.hole}}, {"one", {one.one}}, {"other", {one.other}}, {"nets", {one.nets}}}});
    }
    return {std::move(result)};
}

json::Value read_proto(const Model &model, const json::Value &args) {
    const auto *layout = proto(model, args);
    if (!layout)
        return unknown_layout(args);
    const auto holes = holes_of(*layout);
    const auto wiring = wiring_of(model.netlist.get(), *layout);
    const auto contents = contents_of(model, *layout, holes, wiring);
    json::Array all, joined, parts, rails;
    for (const auto &hole : holes.all)
        all.push_back({json::Object{{"hole", {hole.name}}, {"x", {hole.at.x}}, {"y", {hole.at.y}}, {"group", {double(hole.group)}}}});
    for (std::size_t group = 0; group < holes.joined.size(); ++group) {
        auto fields = joined_json(model, holes, contents, group);
        const auto &first = holes.all[holes.joined[group].holes.front()].name;
        fields.emplace("conductor", json::Value{double(wiring.island_of(first).value_or(0))});
        joined.push_back({std::move(fields)});
    }
    for (const auto &placement : layout->placements) {
        const auto *listed = model.netlist ? part_named(*model.netlist, placement.part) : nullptr;
        const auto library = listed ? electronic_part(model, listed->library) : nullptr;
        const auto at = library ? pad_holes(*library->electronic, holes, placement) : std::vector<std::optional<Point2>>();
        if (std::ranges::none_of(at, [](const auto &one) { return one.has_value(); }))
            continue; // from a file: without a footprint, or in holes that the board does not have
        if (auto part = proto_part(model, with_spot(model, holes, placement), at, span_of(model, holes, placement)); part.as<json::Object>())
            parts.push_back(std::move(part));
    }
    for (const auto &rail : rails_of(*layout)) {
        const auto net = layout->rails.find(rail);
        const auto id = net == layout->rails.end() ? std::string() : net->second;
        rails.push_back({json::Object{{"rail", {rail}}, {"net", {id}}, {"shown", {shown(model, id)}}}});
    }
    return {json::Object{{"layout", {layout->id}},
                         {"problem", {holes.all.empty() ? "This board has more than " + std::to_string(MOST_PROTO) + " columns or rows, which HackCAD cannot draw." : std::string()}},
                         {"type", {layout->type}},
                         {"name", {layout_name(*layout)}},
                         {"columns", {double(layout->columns)}},
                         {"rows", {double(layout->rows)}},
                         {"width", {holes.width}},
                         {"height", {holes.height}},
                         {"holes", {std::move(all)}},
                         {"joined", {std::move(joined)}},
                         {"rails", {std::move(rails)}},
                         {"parts", {std::move(parts)}},
                         {"wires", wires_json(model, *layout, wiring)},
                         {"connections", connections_json(model, wiring)},
                         {"unmade", {double(std::ranges::count(wiring.connections, false, &Connection::made))}},
                         {"extras", extras_json(wiring)},
                         {"underside", {has_underside(layout->type)}},
                         {"bridges", pairs_json(layout->bridges)},
                         {"cuts", text_list(layout->cuts)},
                         {"unplaced", unplaced_json(model, *layout)},
                         {"nets", nets_json(model)}}};
}

json::Value read_joined(const Model &model, const json::Value &args) {
    const auto *layout = proto(model, args);
    if (!layout)
        return unknown_layout(args);
    const auto holes = holes_of(*layout);
    const auto name = text_of(args, "hole");
    const auto *hole = holes.named(name);
    if (!hole)
        return {json::Object{{"layout", {layout->id}}, {"problem", {"The board has no hole " + name + "."}}}};
    auto result = joined_json(model, holes, contents_of(model, *layout, holes, wiring_of(model.netlist.get(), *layout)), hole->group);
    std::vector<std::string> names;
    for (const auto one : holes.joined[hole->group].holes)
        names.push_back(holes.all[one].name);
    result.emplace("layout", json::Value{layout->id});
    result.emplace("problem", json::Value{std::string()});
    result.emplace("holes", text_list(names));
    return {std::move(result)};
}

json::Value read_preview(const Model &model, const json::Value &args) {
    const auto *layout = proto(model, args);
    if (!layout)
        return unknown_layout(args);
    const auto problem = [](std::string text) { return json::Value{json::Object{{"problem", {std::move(text)}}}}; };
    Applied tried{model, ""};
    const auto taken = part_to_place(tried, args);
    if (const auto *refused = std::get_if<Refusal>(&taken))
        return problem(refused->reason);
    const auto &designator = std::get<std::string>(taken);
    Aim aim{.middle = {}, .hole = text_of(args, "hole"), .to_hole = text_of(args, "to_hole"), .rotation = {}};
    if (args.member("rotation"))
        aim.rotation = number_of(args, "rotation", 0);
    if (args.member("x") && args.member("y"))
        aim.middle = Point2{number_of(args, "x", 0), number_of(args, "y", 0)};
    const auto fitted = fit(tried.model, *layout, designator, aim);
    if (!fitted)
        return problem(designator + " has no legs that HackCAD knows.");
    json::Array legs;
    std::vector<std::optional<Point2>> at;
    std::size_t good = 0;
    for (const auto &leg : fitted->legs) {
        good += leg.reason.empty() ? 1 : 0;
        at.push_back(leg.at);
        legs.push_back({json::Object{{"pin", {leg.pin}}, {"hole", {leg.hole}}, {"x", {leg.at.x}}, {"y", {leg.at.y}}, {"good", {leg.reason.empty()}}, {"reason", {leg.reason}}}});
    }
    return {json::Object{{"problem", {std::string()}},
                         {"part", {designator}},
                         {"legs", {std::move(legs)}},
                         {"good", {double(good)}},
                         {"reason", {fitted->reason}},
                         {"text", {fitted->text}},
                         {"rotation", {fitted->placement.rotation}},
                         {"span", optional_json(fitted->span)},
                         {"drawing", proto_part(tried.model, fitted->placement, at, fitted->span)}}};
}

const Model &model_of(const Session &session) { return *session.document().snapshot(); }

} // namespace

std::vector<NamedView> proto_views() {
    return {{"proto_board", [](const Session &session, const json::Value &args) { return read_proto(model_of(session), args); }},
            {"joined_holes", [](const Session &session, const json::Value &args) { return read_joined(model_of(session), args); }},
            {"hole_preview", [](const Session &session, const json::Value &args) { return read_preview(model_of(session), args); }}};
}

std::vector<ApartView> proto_apart_views() {
    return {{"proto_board", [](const Model &model, const json::Value &args, const Stop &) { return read_proto(model, args); }},
            {"joined_holes", [](const Model &model, const json::Value &args, const Stop &) { return read_joined(model, args); }},
            {"hole_preview", [](const Model &model, const json::Value &args, const Stop &) { return read_preview(model, args); }}};
}

} // namespace core::electronics
