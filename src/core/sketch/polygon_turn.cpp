#include "core/sketch/polygon_turn.h"

#include "core/sketch/args.h"
#include "core/sketch/commands.h"
#include "core/sketch/curves.h"
#include "core/sketch/fits.h"
#include "core/sketch/part.h"
#include "core/sketch/sizes.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

constexpr double DEGREE = std::numbers::pi / 180;

bool has_side(const Polygon &polygon, const std::string &id) { return std::find(polygon.sides.begin(), polygon.sides.end(), id) != polygon.sides.end(); }

/** From 0 to less than a full turn; what is a full turn but for rounding is 0. */
double within_turn(double angle) {
    angle = std::fmod(angle, full_turn);
    if (angle < 0)
        angle += full_turn;
    return angle < 1e-9 || full_turn - angle < 1e-9 ? 0 : angle;
}

/** An angle without what rounding left of it: 30.000000004° is 30°. */
double tidy(double angle) {
    const double turned = angle / DEGREE, tidied = std::round(turned * 1e6) / 1e6;
    return within_turn(std::abs(turned - tidied) < 1e-7 ? tidied * DEGREE : angle);
}

/** The first corner: where the first side begins, or the point that stands for it when the corners are set (R-SKT-034 C8). */
Ref first_corner(const Sketch &sketch, const Polygon &polygon) {
    const Ref begins{polygon.sides.front(), Spot::start};
    for (const auto &shape : sketch.corners)
        for (const auto &corner : shape.corners)
            if (!corner.point.empty() && (corner.in == begins || corner.out == begins) && sketch.find(corner.point))
                return {corner.point, Spot::whole};
    return begins;
}

/** Whether a rule gives the angle of the first corner about the centre. */
bool gives_angle(const Constraint &rule, const Sketch &sketch, const Polygon &polygon) {
    return rule.type == "angle" && rule.driving && rule.value && rule.refs.size() == 2 && rule.refs[0] == Ref{polygon.circle, Spot::center} &&
           (rule.refs[1] == first_corner(sketch, polygon) || rule.refs[1] == Ref{polygon.sides.front(), Spot::start});
}

/** Everything that turns with a polygon: its sides, and at each corner that is set its point and what rounds or cuts it. */
std::set<std::string> pieces_of(const Sketch &sketch, const Polygon &polygon) {
    std::set<std::string> out(polygon.sides.begin(), polygon.sides.end());
    for (const auto &shape : sketch.corners)
        for (const auto &corner : shape.corners)
            if (has_side(polygon, corner.in.entity) || has_side(polygon, corner.out.entity))
                out.insert({corner.point, corner.piece, corner.help});
    return out;
}

void rotate(Sketch &sketch, const Polygon &polygon, double by) {
    const auto &circle = *sketch.find(polygon.circle);
    const Vec middle{circle.numbers[0], circle.numbers[1]};
    const double c = std::cos(by), s = std::sin(by);
    const auto pieces = pieces_of(sketch, polygon);
    for (auto &entity : sketch.entities) {
        if (!pieces.contains(entity.id))
            continue;
        auto &numbers = entity.numbers;
        const std::size_t points = entity.kind == Kind::line ? 2 : 1;
        for (std::size_t i = 0; i < points; ++i) {
            const Vec from = Vec{numbers[2 * i], numbers[2 * i + 1]} - middle;
            numbers[2 * i] = middle.x + c * from.x - s * from.y;
            numbers[2 * i + 1] = middle.y + s * from.x + c * from.y;
        }
        if (entity.kind == Kind::arc) {
            numbers[3] += by;
            numbers[4] += by;
        }
    }
}

/** Whether a rule says of the polygon only what makes it one, as the Polygon tool did. */
bool shapes_it(const Constraint &rule, const Sketch &sketch, const Polygon &polygon) {
    const auto pieces = pieces_of(sketch, polygon);
    const auto own = [&](const Ref &ref) { return ref.entity == polygon.circle || pieces.contains(ref.entity); };
    return (rule.type == "coincident" || rule.type == "equal" || rule.type == "on") && std::all_of(rule.refs.begin(), rule.refs.end(), own);
}

/** One line of the list of rules that may be in the way. */
struct Hold {
    std::vector<std::string> rules;
    std::string text;
};

/** The lines of the list that could hold a polygon: those that name a side or a corner first, then all others that it hangs together with. */
std::vector<Hold> holds_on(const Sketch &sketch, const Polygon &polygon, const Length &length) {
    const auto part = hanging_on(sketch, {polygon.circle});
    std::set<std::string> outer; // the rules that do more than make the polygon one
    for (const auto &rule : part.constraints)
        if (rule.driving && !shapes_it(rule, sketch, polygon))
            outer.insert(rule.id);
    const auto pieces = pieces_of(sketch, polygon);
    std::vector<Hold> naming, others;
    for (auto &row : rows(sketch, Names(sketch), length)) {
        std::erase_if(row.rules, [&](const std::string &id) { return !outer.contains(id); });
        if (row.rules.empty())
            continue;
        const bool names_it = std::any_of(row.items.begin(), row.items.end(), [&](const Ref &item) { return pieces.contains(item.entity); });
        (names_it ? naming : others).push_back({std::move(row.rules), std::move(row.text)});
    }
    std::move(others.begin(), others.end(), std::back_inserter(naming));
    return naming;
}

/**
 * Which of some rules are in the way: the first one without which `works`, or else as few of them as do it together, joined. Empty
 * when it does not work without all of them either.
 */
std::string in_the_way(const Sketch &sketch, const std::vector<Hold> &holds, const std::function<bool(const Sketch &)> &works) {
    const auto without = [&](const std::vector<const Hold *> &some) {
        auto tried = sketch;
        std::vector<std::string> ids;
        for (const auto *hold : some)
            ids.insert(ids.end(), hold->rules.begin(), hold->rules.end());
        remove_rules(tried, ids);
        return works(tried);
    };
    for (const auto &hold : holds)
        if (without({&hold}))
            return hold.text;
    std::vector<const Hold *> together;
    for (const auto &hold : holds)
        together.push_back(&hold);
    if (together.empty() || !without(together))
        return {};
    for (std::size_t i = together.size(); i-- > 0;) { // those named last are the first to be left out
        auto fewer = together;
        fewer.erase(fewer.begin() + static_cast<std::ptrdiff_t>(i));
        if (without(fewer))
            together = std::move(fewer);
    }
    std::string text;
    for (const auto *hold : together)
        text += (text.empty() ? "" : "; ") + hold->text;
    return text;
}

/** Whether the rules leave a polygon no other angle than it has. */
bool is_set(const Sketch &sketch, const Polygon &polygon) {
    return in_force(sketch, {{}, "angle", {{polygon.circle, Spot::center}, first_corner(sketch, polygon)}, angle_of(sketch, polygon), {}, true});
}

Sketch without_angle_rule(Sketch sketch, const Polygon &polygon) {
    std::erase_if(sketch.constraints, [&, all = sketch](const Constraint &rule) { return gives_angle(rule, all, polygon); });
    return sketch;
}

/** Solves a sketch with a polygon turned to an angle and its circle held where it is; nothing when that cannot be. */
std::optional<Sketch> solved_at(Sketch sketch, const Polygon &polygon, double angle) {
    rotate(sketch, polygon, angle - angle_of(sketch, polygon));
    sketch.constraints.push_back(lock(sketch, "polygon-held", {polygon.circle, Spot::whole}));
    const bool has_own = angle_rule(sketch, polygon) != nullptr;
    if (!has_own)
        sketch.constraints.push_back({"polygon-angle", "angle", {{polygon.circle, Spot::center}, first_corner(sketch, polygon)}, angle, {}, true});
    auto solved = solve(sketch);
    if (solved.status != Status::solved)
        solved = solve_patiently(sketch);
    if (solved.status != Status::solved)
        return std::nullopt;
    std::erase_if(solved.sketch.constraints, [](const Constraint &rule) { return rule.id == "polygon-held" || rule.id == "polygon-angle"; });
    return std::move(solved.sketch);
}

} // namespace

double angle_of(const Sketch &sketch, const Polygon &polygon) {
    const auto &circle = *sketch.find(polygon.circle);
    const auto at = *position(sketch, first_corner(sketch, polygon));
    return within_turn(std::atan2(at[1] - circle.numbers[1], at[0] - circle.numbers[0]));
}

const Constraint *angle_rule(const Sketch &sketch, const Polygon &polygon) {
    const auto found = std::find_if(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &rule) { return gives_angle(rule, sketch, polygon); });
    return found == sketch.constraints.end() ? nullptr : &*found;
}

std::string held_by(const Sketch &sketch, const Polygon &polygon, const Length &length) {
    const auto others = without_angle_rule(sketch, polygon);
    if (!is_set(others, polygon))
        return {};
    return in_the_way(others, holds_on(others, polygon, length), [&](const Sketch &tried) { return !is_set(tried, polygon); });
}

std::variant<Turned, std::string> turned(const Sketch &sketch, const FoundPolygon &found, std::optional<double> angle, const Length &length) {
    const auto &polygon = found.polygon;
    if (const auto held = held_by(sketch, polygon, length); !held.empty())
        return "Its angle is held by: " + held;
    const auto *own = angle_rule(sketch, polygon);
    const double to = angle ? within_turn(*angle)
                            : tidy((own ? *own->value : angle_of(sketch, polygon)) + std::numbers::pi / static_cast<double>(polygon.sides.size()));
    Turned out{sketch, own ? own->id : std::string()};
    auto &drawing = out.sketch;
    if (!found.kept)
        drawing.polygons.push_back(polygon); // so that its first corner stays the first
    if (own) {
        std::find_if(drawing.constraints.begin(), drawing.constraints.end(), [&](const Constraint &rule) { return rule.id == out.rule; })->value = to;
    } else if (angle) {
        out.rule = new_rule(drawing);
        drawing.constraints.push_back({out.rule, "angle", {{polygon.circle, Spot::center}, first_corner(drawing, polygon)}, to, {}, true});
    }
    if (auto solved = solved_at(drawing, polygon, to)) {
        drawing = std::move(*solved);
        return out;
    }
    const auto why = in_the_way(drawing, holds_on(without_angle_rule(drawing, polygon), polygon, length),
                                [&](const Sketch &tried) { return solved_at(tried, polygon, to).has_value(); });
    return "The polygon can't turn to " + degrees(to) + " around its centre" + (why.empty() ? " with its rules" : ". In the way: " + why);
}

void lead(Sketch &sketch, const Constraint &rule) {
    if (rule.type != "angle" || !rule.value || rule.refs.size() != 2)
        return;
    for (const auto &polygon : sketch.polygons)
        if (!polygon.sides.empty() && sketch.find(polygon.circle) &&
            std::all_of(polygon.sides.begin(), polygon.sides.end(), [&](const std::string &id) { return sketch.find(id) != nullptr; }) &&
            gives_angle(rule, sketch, polygon)) {
            rotate(sketch, polygon, *rule.value - angle_of(sketch, polygon));
            return;
        }
}

} // namespace sketch

namespace core::sketch_commands {

std::variant<Applied, Refusal> turn_polygon(const Model &before, const json::Value &args) {
    const auto ready = worked(before, args);
    if (const auto *refused = std::get_if<Refusal>(&ready))
        return *refused;
    const auto &work = std::get<Worked>(ready);
    std::optional<double> angle;
    if (const auto *given = work.args.member("angle"))
        angle = *given->as<double>();
    if (angle && !(*angle >= 0 && *angle < sketch::full_turn))
        return Refusal{"The angle must be from 0° to less than 360°"};
    Kept kept;
    return with_sketch(work.model, work.args, [&](const sketch::Sketch &was) -> sketch_args::Changed {
        const auto found = sketch::polygon_of(was, {sketch_args::text(work.args, "entity")});
        if (!found)
            return Refusal{"`args.entity` is no side of a polygon and no polygon's construction circle"};
        auto made = sketch::turned(was, *found, angle, length_of(work.model));
        if (auto *why = std::get_if<std::string>(&made))
            return Refusal{std::move(*why)};
        auto &done = std::get<sketch::Turned>(made);
        kept.clear();
        if (!done.rule.empty()) { // a plain number, and Turn, take the place of a formula (C4)
            const auto formula = work.taken.find("angle");
            kept.emplace(done.rule, formula == work.taken.end() ? std::nullopt : std::optional(formula->second));
        }
        return std::move(done.sketch);
    }, &kept);
}

} // namespace core::sketch_commands
