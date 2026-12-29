#include "core/sketch/polygons.h"

#include "core/params/views.h"
#include "core/sketch/args.h"
#include "core/sketch/commands.h"
#include "core/sketch/curves.h"
#include "core/sketch/pattern.h"
#include "core/sketch/polygon_turn.h"
#include "core/sketch/sizes.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

constexpr int FEWEST = 3, MOST = 64;

/** How close two places, or a place and a circle, are to count as one, for a circle of this radius. */
double close_for(double radius) { return 1e-6 * std::max(1.0, radius); }

Vec start(const Entity &line) { return {line.numbers[0], line.numbers[1]}; }
Vec end(const Entity &line) { return {line.numbers[2], line.numbers[3]}; }
Vec centre(const Entity &circle) { return {circle.numbers[0], circle.numbers[1]}; }

bool is_side(const Entity *entity) { return entity && entity->kind == Kind::line && !entity->construction && !entity->copied; }
bool is_circle(const Entity *entity) { return entity && entity->kind == Kind::circle && entity->construction && !entity->overlay && !entity->copied; }

/** Whether an ID was given before another one: `line-9` before `line-10`. */
bool earlier(const std::string &a, const std::string &b) { return a.size() != b.size() ? a.size() < b.size() : a < b; }

/** Whether the sketch still has everything a polygon it keeps names, each of its kind. */
bool whole(const Sketch &sketch, const Polygon &polygon) {
    if (!is_circle(sketch.find(polygon.circle)) || polygon.sides.size() < FEWEST)
        return false;
    return std::all_of(polygon.sides.begin(), polygon.sides.end(), [&](const std::string &id) { return is_side(sketch.find(id)); });
}

bool on(const Entity &circle, Vec at) {
    return std::abs(length(at - centre(circle)) - circle.numbers[2]) <= close_for(circle.numbers[2]);
}

/**
 * The closed chain of equal lines with every corner on the circle that a line is part of, starting from the earliest line; nothing
 * when it has none (C9).
 */
std::optional<Polygon> chain_from(const Sketch &sketch, const Entity &circle, const Entity &line) {
    const double close = close_for(circle.numbers[2]);
    const double side = length(end(line) - start(line));
    std::vector<const Entity *> lines;
    for (const auto &entity : sketch.entities)
        if (is_side(&entity) && on(circle, start(entity)) && on(circle, end(entity)) &&
            std::abs(length(end(entity) - start(entity)) - side) <= close)
            lines.push_back(&entity);
    std::vector<std::string> sides{line.id};
    const Entity *at = &line;
    while (sides.size() <= static_cast<std::size_t>(MOST)) {
        const auto next = std::find_if(lines.begin(), lines.end(), [&](const Entity *other) {
            return other != at && length(start(*other) - end(*at)) <= close;
        });
        if (next == lines.end())
            return std::nullopt;
        if ((*next)->id == line.id)
            break;
        if (std::find(sides.begin(), sides.end(), (*next)->id) != sides.end())
            return std::nullopt;
        sides.push_back((*next)->id);
        at = *next;
    }
    if (sides.size() < FEWEST || sides.size() > static_cast<std::size_t>(MOST) || side <= close)
        return std::nullopt;
    std::rotate(sides.begin(), std::min_element(sides.begin(), sides.end(), earlier), sides.end());
    return Polygon{circle.id, sides};
}

/** The polygon found from the shape around one entity (C9). */
std::optional<Polygon> shaped(const Sketch &sketch, const std::string &id) {
    const auto *entity = sketch.find(id);
    if (is_circle(entity)) {
        for (const auto &line : sketch.entities)
            if (is_side(&line) && on(*entity, start(line)))
                if (auto found = chain_from(sketch, *entity, line))
                    return found;
        return std::nullopt;
    }
    if (!is_side(entity))
        return std::nullopt;
    for (const auto &circle : sketch.entities)
        if (is_circle(&circle) && on(circle, start(*entity)) && on(circle, end(*entity)))
            if (auto found = chain_from(sketch, circle, *entity))
                return found;
    return std::nullopt;
}

std::optional<FoundPolygon> around(const Sketch &sketch, const std::string &id) {
    for (const auto &polygon : sketch.polygons)
        if (whole(sketch, polygon) &&
            (polygon.circle == id || std::find(polygon.sides.begin(), polygon.sides.end(), id) != polygon.sides.end()))
            return FoundPolygon{polygon, true};
    if (auto found = shaped(sketch, id))
        return FoundPolygon{std::move(*found), false};
    return std::nullopt;
}

bool same(const Polygon &a, const Polygon &b) {
    return a.circle == b.circle && std::set<std::string>(a.sides.begin(), a.sides.end()) == std::set<std::string>(b.sides.begin(), b.sides.end());
}

/** Whether a rule only holds the polygon together, as the Polygon tool made it: it goes with a side without being counted. */
bool holds_it(const Constraint &rule, const Polygon &polygon) {
    const auto side = [&](const Ref &ref) { return std::find(polygon.sides.begin(), polygon.sides.end(), ref.entity) != polygon.sides.end(); };
    if (rule.refs.size() != 2)
        return false;
    const auto &a = rule.refs[0], &b = rule.refs[1];
    if (rule.type == "coincident" || rule.type == "equal")
        return side(a) && side(b);
    if (rule.type == "on")
        return side(a) && b.entity == polygon.circle && b.spot == Spot::whole;
    return false;
}

bool names(const Constraint &rule, const std::set<std::string> &ids) {
    return std::any_of(rule.refs.begin(), rule.refs.end(), [&](const Ref &ref) { return ids.count(ref.entity) > 0; });
}

/** Whether a rule joins the end of the last side to the start of the first, closing the polygon. */
bool closes(const Constraint &rule, const std::string &last, const std::string &first) {
    if (rule.type != "coincident" || rule.refs.size() != 2)
        return false;
    const Ref from{last, Spot::end}, to{first, Spot::start};
    return (rule.refs[0] == from && rule.refs[1] == to) || (rule.refs[0] == to && rule.refs[1] == from);
}

void add_rule(Sketch &sketch, const std::string &type, std::vector<Ref> refs) {
    sketch.constraints.push_back({new_rule(sketch), type, std::move(refs), std::nullopt, {}, true});
}

} // namespace

std::optional<FoundPolygon> polygon_of(const Sketch &sketch, const std::vector<std::string> &entities) {
    if (entities.empty())
        return std::nullopt;
    auto found = around(sketch, entities.front());
    if (!found)
        return std::nullopt;
    for (std::size_t i = 1; i < entities.size(); ++i) {
        const auto other = around(sketch, entities[i]);
        if (!other || !same(other->polygon, found->polygon))
            return std::nullopt;
    }
    return found;
}

std::variant<Resided, std::string> with_sides(const Sketch &sketch, const FoundPolygon &found, double sides) {
    if (!(sides >= FEWEST && sides <= MOST && sides == std::floor(sides)))
        return std::string(POLYGON_SIDES);
    const auto &polygon = found.polygon;
    for (const auto &shape : sketch.corners)
        for (const auto &corner : shape.corners)
            if (std::find(polygon.sides.begin(), polygon.sides.end(), corner.in.entity) != polygon.sides.end() ||
                std::find(polygon.sides.begin(), polygon.sides.end(), corner.out.entity) != polygon.sides.end())
                return std::string("Set its corners to Sharp in the Corners panel before you change the number of sides");
    const auto count = static_cast<std::size_t>(sides);
    Resided out{sketch, 0};
    auto &drawing = out.sketch;
    const auto &circle = *sketch.find(polygon.circle);
    const Vec middle = centre(circle);
    const double radius = circle.numbers[2];
    const double first = std::atan2(start(*sketch.find(polygon.sides[0])).y - middle.y, start(*sketch.find(polygon.sides[0])).x - middle.x);
    Polygon made{polygon.circle, {}};
    if (count < polygon.sides.size()) {
        const std::set<std::string> gone(polygon.sides.begin() + static_cast<std::ptrdiff_t>(count), polygon.sides.end());
        std::vector<Constraint> kept;
        for (const auto &rule : drawing.constraints)
            if (!names(rule, gone))
                kept.push_back(rule);
            else if (!holds_it(rule, polygon))
                ++out.removed;
        drawing.constraints = std::move(kept);
        std::erase_if(drawing.entities, [&](const Entity &entity) { return gone.count(entity.id) > 0; });
        made.sides.assign(polygon.sides.begin(), polygon.sides.begin() + static_cast<std::ptrdiff_t>(count));
        add_rule(drawing, "coincident", {{made.sides.back(), Spot::end}, {made.sides.front(), Spot::start}});
    } else {
        made.sides = polygon.sides;
        if (count > polygon.sides.size()) {
            std::erase_if(drawing.constraints, [&](const Constraint &rule) { return closes(rule, polygon.sides.back(), polygon.sides.front()); });
            while (made.sides.size() < count) {
                const auto id = new_entity(drawing, Kind::line);
                drawing.entities.push_back({id, Kind::line, {0, 0, 0, 0}, false});
                add_rule(drawing, "coincident", {{made.sides.back(), Spot::end}, {id, Spot::start}});
                add_rule(drawing, "on", {{id, Spot::start}, {polygon.circle, Spot::whole}});
                add_rule(drawing, "equal", {{made.sides.front(), Spot::whole}, {id, Spot::whole}});
                made.sides.push_back(id);
            }
            add_rule(drawing, "coincident", {{made.sides.back(), Spot::end}, {made.sides.front(), Spot::start}});
        }
    }
    const auto corner = [&](std::size_t i) {
        const double angle = first + full_turn * static_cast<double>(i % count) / static_cast<double>(count);
        return middle + Vec{std::cos(angle), std::sin(angle)} * radius;
    };
    for (std::size_t i = 0; i < count; ++i)
        for (auto &entity : drawing.entities)
            if (entity.id == made.sides[i]) {
                const Vec from = corner(i), to = corner(i + 1);
                entity.numbers = {from.x, from.y, to.x, to.y};
            }
    std::erase_if(drawing.polygons, [&](const Polygon &other) { return other.circle == polygon.circle || !whole(drawing, other); });
    drawing.polygons.push_back(std::move(made));
    // The circle is held where it is while the rules turn the polygon, so that it keeps its centre and width (C4); a sketch whose
    // rules move the circle all the same is solved without that.
    auto held = drawing;
    held.constraints.push_back(lock(held, "polygon-held", {polygon.circle, Spot::whole}));
    auto solved = solve(held);
    if (solved.status == Status::solved)
        std::erase_if(solved.sketch.constraints, [](const Constraint &rule) { return rule.id == "polygon-held"; });
    else
        solved = solve(drawing);
    if (solved.status != Status::solved)
        return solved.reason.empty() ? std::string("The polygon cannot have that many sides with its rules") : solved.reason;
    out.sketch = std::move(solved.sketch);
    return out;
}

} // namespace sketch

namespace core {
namespace {

using sketch_args::Changed;
using sketch_args::problem;
using sketch_args::text;

std::vector<std::string> ids_of(const json::Value &args) { return sketch_args::names_in(args, "entities"); }

/** The driving diameter dimension of a circle; null when it has none. */
const sketch::Constraint *diameter_of(const sketch::Sketch &sketch, const std::string &circle) {
    for (const auto &rule : sketch.constraints)
        if (rule.type == "diameter" && rule.driving && rule.refs.size() == 1 && rule.refs[0].entity == circle)
            return &rule;
    return nullptr;
}

} // namespace

namespace sketch_commands {

std::variant<Applied, Refusal> set_polygon_sides(const Model &before, const json::Value &args) {
    const auto ready = worked(before, args);
    if (const auto *refused = std::get_if<Refusal>(&ready))
        return *refused;
    const auto &work = std::get<Worked>(ready);
    return with_sketch(work.model, work.args, [&](const sketch::Sketch &was) -> Changed {
        const auto found = sketch::polygon_of(was, {text(work.args, "entity")});
        if (!found)
            return Refusal{"`args.entity` is no side of a polygon and no polygon's construction circle"};
        auto made = sketch::with_sides(was, *found, *work.args.member("sides")->as<double>());
        if (auto *why = std::get_if<std::string>(&made))
            return Refusal{std::move(*why)};
        auto &now = std::get<sketch::Resided>(made).sketch;
        sketch::adopt(was, now); // a polygon that is repeated is so with its new sides
        return std::move(now);
    });
}

} // namespace sketch_commands

namespace sketch_views {

json::Value read_polygon(const Session &session, const json::Value &given) {
    return sketch_commands::with_sketch_view(session, given, [](const Model &model, const json::Value &args, const sketch::Sketch &sketch) -> json::Value {
        const auto found = sketch::polygon_of(sketch, ids_of(args));
        if (!found)
            return {json::Object{}};
        const auto &polygon = found->polygon;
        const auto &circle = *sketch.find(polygon.circle);
        json::Array lines;
        for (const auto &side : polygon.sides)
            lines.push_back({side});
        json::Object out{{"sides", {static_cast<double>(polygon.sides.size())}},
                         {"width", {2 * circle.numbers[2]}},
                         {"circle", {polygon.circle}},
                         {"centre", sketch_args::pair({circle.numbers[0], circle.numbers[1]})},
                         {"lines", {std::move(lines)}},
                         {"kept", {found->kept}}};
        if (const auto *rule = diameter_of(sketch, polygon.circle)) {
            out.emplace("rule", rule->id);
            const auto found_sketch = sketch_args::find_sketch(model, text(args, "feature"));
            if (const auto formula = found_sketch.feature->formulas.find(rule->id); formula != found_sketch.feature->formulas.end())
                out.emplace("formula", params::shown_formula(model, formula->second, found_sketch.part->id,
                                                             {params::Kind::length, rule->value.value_or(2 * circle.numbers[2])}));
        }
        const auto *held = sketch::angle_rule(sketch, polygon);
        const double angle = held ? *held->value : sketch::angle_of(sketch, polygon);
        const params::Quantity degrees{params::Kind::angle, std::round(angle * 180 / std::numbers::pi * 1e9) / 1e9};
        out.emplace("angle", angle);
        out.emplace("angleFormula", params::written_size(model, degrees) + "°"); // as people write an angle
        if (held) {
            out.emplace("angleRule", held->id);
            const auto found_sketch = sketch_args::find_sketch(model, text(args, "feature"));
            if (const auto formula = found_sketch.feature->formulas.find(held->id); formula != found_sketch.feature->formulas.end()) {
                auto shown = params::shown_formula(model, formula->second, found_sketch.part->id, degrees);
                if (shown.find_first_not_of("0123456789.") == std::string::npos)
                    shown += "°"; // typed as a plain number
                out.insert_or_assign("angleFormula", json::Value{std::move(shown)});
            }
        }
        if (auto by = sketch::held_by(sketch, polygon, sketch_commands::length_of(model)); !by.empty())
            out.emplace("heldBy", std::move(by));
        if (const auto *sides = args.member("sides")) {
            auto made = sketch::with_sides(sketch, *found, *sides->as<double>());
            if (const auto *why = std::get_if<std::string>(&made))
                out.emplace("problem", *why);
            else
                out.emplace("removes", static_cast<double>(std::get<sketch::Resided>(made).removed));
        }
        return {std::move(out)};
    });
}

} // namespace sketch_views
} // namespace core
