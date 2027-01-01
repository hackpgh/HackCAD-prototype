// The commands that make jumpers on a milled board, change them and make traces of them again (R-ELEC-018).
#include "core/electronics/board.h"
#include "core/electronics/boards.h"
#include "core/electronics/change_layout.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/jumper.h"
#include "core/electronics/route_assist.h"
#include "core/electronics/route_change.h"
#include "core/json_fields.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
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

/** Why a board cannot have such a jumper: what it has and where it lies is for the design check. */
std::optional<Refusal> refused(const Model &model, const Board &board, const Jumper &jumper) {
    if (!model.netlist || !net_with(*model.netlist, jumper.net))
        return project_commands::unknown("net", jumper.net);
    if (jumper.size <= jumper.drill)
        return Refusal{"The copper ring of a jumper pad is wider than its hole."};
    const double steps = length_of(jumper) / JUMPER_STEP;
    if (std::abs(steps - std::round(steps)) > 1e-3 || steps < 0.5 || steps > MOST_JUMPER_STEPS + 0.5)
        return Refusal{"The holes of a jumper are 0.1 to 2.0 in apart, in steps of 0.1 in."};
    if (count_on(board) >= MOST_ON_BOARD)
        return Refusal{"A board has " + std::to_string(MOST_ON_BOARD) + " traces, vias, jumpers, holes and areas at most."};
    return std::nullopt;
}

/** A jumper that begins at a point and runs at an angle for some steps of 0.1 in. */
void lay_out(Jumper &jumper, Point2 from, double rotation, double steps) {
    const double angle = rotation * std::numbers::pi / 180, length = steps * JUMPER_STEP;
    jumper.from = from;
    jumper.to = {from.x + std::cos(angle) * length, from.y + std::sin(angle) * length};
}

Outcome make_jumper(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::milled, "Jumper", [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        const auto old = layout;
        auto &board = layout.board;
        if (const auto trace = text_of(args, "trace"); !trace.empty() && std::erase_if(board.traces, [&](const Trace &one) { return one.id == trace; }) == 0)
            return Refusal{"The board has no such trace."};
        const auto &given = *args.member("jumper");
        const auto points = points_of(given.member("points"));
        if (points.size() != 2)
            return Refusal{"A jumper has two holes."};
        Jumper jumper{.id = free_jumper(before, "J"), .net = text_of(given, "net"), .from = points[0], .to = points[1],
                      .drill = number_of(given, "drill", JUMPER_DRILL), .size = number_of(given, "size", JUMPER_SIZE)};
        if (auto why = refused(result.model, board, jumper))
            return why;
        if (auto why = apply_change(result.model, board, *args.member("change")))
            return why;
        result.name = jumper.id;
        board.jumpers.push_back(std::move(jumper));
        if (const auto why = made_worse(result.model, old, layout))
            return Refusal{*why + " The board stays as it was."};
        return std::nullopt;
    });
}

Outcome make_trace(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::milled, "Trace", [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        const auto old = layout;
        const auto *jumper = jumper_named(layout.board, text_of(args, "jumper"));
        if (!jumper)
            return Refusal{"The board has no such jumper."};
        result.name = jumper->id;
        std::erase_if(layout.board.jumpers, [id = jumper->id](const Jumper &one) { return one.id == id; });
        if (auto why = apply_change(result.model, layout.board, *args.member("change")))
            return why;
        if (const auto why = made_worse(result.model, old, layout))
            return Refusal{*why + " " + result.name + " stays."};
        return std::nullopt;
    });
}

Outcome add_jumper(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::milled, "Jumper", [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        Jumper jumper{.id = free_jumper(before, "J"), .net = text_of(args, "net"), .from = {}, .to = {},
                      .drill = number_of(args, "drill", JUMPER_DRILL), .size = number_of(args, "size", JUMPER_SIZE)};
        lay_out(jumper, {number_of(args, "x", 0), number_of(args, "y", 0)}, number_of(args, "rotation", 0), number_of(args, "steps", 3));
        if (auto why = refused(result.model, layout.board, jumper))
            return why;
        result.name = jumper.id;
        layout.board.jumpers.push_back(std::move(jumper));
        return std::nullopt;
    });
}

Outcome change_jumper(const Model &before, const json::Value &args) {
    return change_layout(before, args, Boards::milled, "Jumper", [&](Applied &result, Layout &layout) -> std::optional<Refusal> {
        const auto old = layout;
        const auto *named = jumper_named(layout.board, text_of(args, "jumper"));
        if (!named)
            return Refusal{"The board has no such jumper."};
        auto &jumper = layout.board.jumpers[std::size_t(named - layout.board.jumpers.data())];
        result.name = jumper.id;
        jumper.drill = number_of(args, "drill", jumper.drill);
        jumper.size = number_of(args, "size", jumper.size);
        if (jumper.size <= jumper.drill)
            return Refusal{"The copper ring of a jumper pad is wider than its hole."};
        const auto part = text_of(args, "part");
        if (part.empty() || (part == "resistor") == jumper.resistor)
            return std::nullopt;
        if (part == "resistor" && !spans_resistor(length_of(jumper)))
            return Refusal{"The leads of a 0 Ω resistor reach over 0.2 to 1.2 in. The holes of " + jumper.id + " are not that far apart."};
        jumper.resistor = part == "resistor";
        jumper.id = free_jumper(before, jumper.resistor ? "R" : "J");
        if (const auto why = made_worse(result.model, old, layout))
            return Refusal{*why + " " + result.name + " stays as it was."};
        return std::nullopt;
    });
}

} // namespace

std::vector<Command> jumper_commands() { return {{"make_jumper", &make_jumper}, {"make_trace", &make_trace}, {"add_jumper", &add_jumper}, {"change_jumper", &change_jumper}}; }

} // namespace core::electronics
