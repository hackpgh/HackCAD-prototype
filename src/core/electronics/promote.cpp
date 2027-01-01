#include "core/electronics/promote.h"

#include "core/at_once.h"
#include "core/electronics/arrange.h"
#include "core/electronics/board.h"
#include "core/electronics/boards.h"
#include "core/electronics/change_layout.h"
#include "core/electronics/flat.h"
#include "core/electronics/holes.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/legs.h"
#include "core/electronics/placed.h"
#include "core/electronics/promote_grid.h"
#include "core/electronics/wiring.h"
#include "core/json_fields.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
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
using Outcome = std::variant<Applied, Refusal>;

std::string whole_number(double value) { return std::to_string(std::lround(value)); }

/** The rectangle around a part: its outline and its copper. */
Block block_of(const PlacedPart &part) {
    Block result{.part = part.part, .at = part.spot.at, .rotation = part.rotation, .low = {HUGE_VAL, HUGE_VAL}, .high = {-HUGE_VAL, -HUGE_VAL}};
    const auto hold = [&](Point2 low, Point2 high) {
        result.low = {std::min(result.low.x, low.x - part.spot.at.x), std::min(result.low.y, low.y - part.spot.at.y)};
        result.high = {std::max(result.high.x, high.x - part.spot.at.x), std::max(result.high.y, high.y - part.spot.at.y)};
    };
    for (const auto &corner : part.outline)
        hold(corner, corner);
    for (const auto &pad : part.pads) {
        const auto box = box_of(pad.copper);
        hold(box.low, box.high);
    }
    return result;
}

/** One promotion on its way. */
class Work {
public:
    Work(const Model &before, const json::Value &args, const Layout &from) : m_args(args), m_from(from) { m_out.result.model = before; }

    Promotion run() {
        if (auto refused = circuit())
            m_out.problem = refused->reason;
        sort_parts();
        auto refused = text_of(m_args, "type") == "perfboard" ? perfboard() : milled();
        if (refused && m_out.problem.empty())
            m_out.problem = refused->reason;
        return std::move(m_out);
    }

private:
    const json::Value &m_args;
    const Layout &m_from;
    Promotion m_out;
    std::vector<std::string> m_beside;

    [[nodiscard]] Model &model() { return m_out.result.model; }

    /** The connections of the board become those of the circuit (C2, C3). */
    std::optional<Refusal> circuit() {
        auto netlist = netlist_to_change(model());
        RailNames typed;
        if (const auto *rails = m_args.member("rails"))
            for (const auto &[rail, name] : *rails->as<json::Object>())
                typed.emplace(rail, *name.as<std::string>());
        if (auto refused = take_connections(model(), netlist, m_from, typed, m_out.nameless))
            return refused;
        for (const auto &one : wiring_of(&netlist, m_from).connections)
            m_out.unwired += one.made ? 0 : 1;
        auto kept = keep_netlist(m_out.result, std::move(netlist));
        if (const auto *refused = std::get_if<Refusal>(&kept))
            return *refused;
        m_out.result = std::get<Applied>(std::move(kept));
        if (m_out.nameless.empty())
            return std::nullopt;
        const auto &first = m_out.nameless.front();
        std::string pins;
        for (const auto &pin : first.pins)
            pins += (pins.empty() ? "" : ", ") + pin;
        return Refusal{"rail_needs_name: Nothing on the rail " + first.rail + " says what it carries. Name its net, such as 5V. On it: " + pins + "."};
    }

    /** Which parts are not on the board, and which of them can be (C7). */
    void sort_parts() {
        for (const auto &part : model().netlist->parts) {
            Applied trial{model(), ""};
            if (!std::holds_alternative<std::string>(part_to_place(trial, {json::Object{{"part", {part.designator}}}})))
                m_out.off.push_back(part.designator);
            else if (std::ranges::find(m_from.placements, part.designator, &Placement::part) == m_from.placements.end())
                m_beside.push_back(part.designator);
        }
        m_out.beside = m_beside;
    }

    Refusal too_small(const std::string &size, const std::string &what) const {
        return {"board_too_small: These parts need at least " + size + ". Pick a larger " + what + "."};
    }

    std::optional<Refusal> begin(json::Object form) {
        auto added = add_layout(model(), {std::move(form)});
        if (const auto *refused = std::get_if<Refusal>(&added))
            return *refused;
        m_out.result = std::get<Applied>(std::move(added));
        return std::nullopt;
    }

    std::optional<Refusal> perfboard() {
        const auto read = on_grid(model(), m_from);
        if (const auto *both = std::get_if<std::string>(&read))
            return Refusal{"arrangement_off_grid: " + *both + " would share a hole, because the power rails are not in line with the other holes. Move one of them and promote again."};
        const auto &arranged = std::get<std::vector<OnGrid>>(read);
        std::vector<OnGrid> beside;
        for (const auto &part : m_beside) {
            auto one = alone_on_grid(model(), part);
            if (!one)
                return Refusal{part + " does not fit the holes of a perfboard. Take it out of the circuit, or make a milled board."};
            beside.push_back(*std::move(one));
        }
        const auto least = least_grid(arranged, beside);
        if (!least)
            return Refusal{"board_too_small: These parts need more than " + std::to_string(MOST_PROTO) + " columns or rows."};
        m_out.least = {least->first, least->second};
        const GridSize size = m_args.member("columns") ? GridSize{int(number_of(m_args, "columns", 0)), int(number_of(m_args, "rows", 0))} : *least;
        m_out.size = {size.first, size.second};
        if (auto refused = begin({{"type", {"perfboard"}}, {"columns", {double(size.first)}}, {"rows", {double(size.second)}}}))
            return refused;
        auto placed = arrange_on_grid(arranged, beside, size);
        if (!placed)
            return too_small(std::to_string(least->first) + " × " + std::to_string(least->second) + " holes", "board");
        auto layout = *model().layouts.back();
        layout.placements = *std::move(placed);
        model().layouts.back() = std::make_shared<const Layout>(std::move(layout));
        return std::nullopt;
    }

    /** A part as it lies on the board, or would at its middle, seen from above; on the bottom it is mirrored (C4). */
    std::optional<Block> block(Placement placement, bool top) {
        if (!placement.spot)
            placement.spot = Spot{};
        placement.spot->top = top;
        if (!top) {
            placement.spot->at.x = -placement.spot->at.x;
            placement.rotation = -placement.rotation;
        }
        const auto placed = placed_part(model(), placement);
        return placed ? std::optional(block_of(*placed)) : std::nullopt;
    }

    std::optional<Refusal> milled() {
        const bool top = text_of(m_args, "side") != "bottom";
        const auto holes = holes_of(m_from);
        std::vector<Block> arranged, beside;
        for (const auto &placement : m_from.placements)
            if (auto one = block(with_spot(model(), holes, placement), top))
                arranged.push_back(*std::move(one));
        for (const auto &part : m_beside)
            if (auto one = block({.part = part, .holes = {}}, top))
                beside.push_back(*std::move(one));
        const auto least = least_board(arranged, beside, false);
        m_out.least = {least.width, least.height};
        auto size = Size{number_of(m_args, "width", 0), number_of(m_args, "height", 0)};
        if (!m_args.member("width"))
            size = text_of(m_args, "priority") == "size" ? least_board(arranged, beside, true) : whole_board(arranged, beside);
        m_out.size = {size.width, size.height};
        if (auto refused = begin({{"type", {"milled"}}, {"width", {size.width}}, {"height", {size.height}}, {"copper", {number_of(m_args, "copper", 1)}}}))
            return refused;
        if (auto refused = rules())
            return refused;
        const auto placed = arrange(arranged, beside, size);
        if (!placed)
            return too_small(whole_number(least.width) + " × " + whole_number(least.height) + " mm", "blank");
        const auto board = model().layouts.back()->id;
        for (const auto &one : *placed)
            if (auto refused = take(place_on_board(model(), {json::Object{{"layout", {board}},
                                                                          {"part", {one.part}},
                                                                          {"x", {one.at.x}},
                                                                          {"y", {one.at.y}},
                                                                          {"rotation", {std::remainder(one.rotation, 360)}},
                                                                          {"side", {top ? "top" : "bottom"}}}})))
                return refused;
        return std::nullopt;
    }

    std::optional<Refusal> rules() {
        if (const auto *bit = m_args.member("bit"))
            if (auto refused = take(set_board_rules(model(), {json::Object{{"layout", {model().layouts.back()->id}}, {"bit", *bit}}})))
                return refused;
        m_out.rules = rules_of(model().layouts.back()->board);
        return std::nullopt;
    }

    std::optional<Refusal> take(Outcome next) {
        if (const auto *refused = std::get_if<Refusal>(&next))
            return *refused;
        m_out.result.model = std::get<Applied>(std::move(next)).model;
        return std::nullopt;
    }
};

Promotion refused(std::string why) {
    Promotion result;
    result.problem = std::move(why);
    return result;
}

Outcome promote_board(const Model &before, const json::Value &args) {
    auto made = promote(before, args);
    if (!made.problem.empty())
        return Refusal{std::move(made.problem)};
    made.result.name = type_name(text_of(args, "type"));
    return std::move(made.result);
}

json::Value texts_of(const std::vector<std::string> &all) {
    json::Array list;
    for (const auto &one : all)
        list.push_back({one});
    return {std::move(list)};
}

json::Value read_plan(const Model &model, const json::Value &args, const std::function<bool()> &) {
    const auto made = promote(model, args);
    json::Object result{{"problem", {made.problem}}, {"beside", texts_of(made.beside)}, {"off", texts_of(made.off)}, {"unwired", {double(made.unwired)}}};
    json::Array rails;
    for (const auto &one : made.nameless)
        rails.push_back({json::Object{{"rail", {one.rail}}, {"pins", texts_of(one.pins)}}});
    result.emplace("rails", json::Value{std::move(rails)});
    for (const auto &[name, size] : {std::pair("least", made.least), std::pair("size", made.size)})
        if (size)
            result.emplace(name, json::Value{json::Array{{size->first}, {size->second}}});
    if (made.rules)
        result.emplace("rules", json::Value{json::Object{{"width", {made.rules->width}}, {"clearance", {made.rules->clearance}}}});
    return {std::move(result)};
}

} // namespace

Promotion promote(const Model &before, const json::Value &args) {
    const auto id = text_of(args, "layout");
    const auto *from = layout_named(before, id);
    if (!from || !is_proto_board(from->type) || !before.netlist)
        return refused("The project has no breadboard or perfboard " + id + ".");
    if (!args.member("width") != !args.member("height") || !args.member("columns") != !args.member("rows"))
        return refused("A size has both sides: `args.width` and `args.height`, or `args.columns` and `args.rows`.");
    if (from->placements.empty())
        return refused("nothing_to_promote: This board has no parts. Put parts on it first.");
    return Work(before, args, *from).run();
}

std::vector<Command> promote_commands() { return {{"promote_board", &promote_board}}; }

std::vector<NamedView> promote_views() { return {{"promote_plan", &at_once<&read_plan>}}; }

std::vector<ApartView> promote_apart_views() { return {{"promote_plan", &read_plan}}; }

} // namespace core::electronics
