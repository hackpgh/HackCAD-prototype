#include "core/sketch/lock_position.h"

#include "core/sketch/figures.h"
#include "core/sketch/outlines.h"
#include "core/sketch/part.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <set>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

/** The point that a projected item stands for: itself, its centre, or where it begins. */
Ref point_of(const Sketch &sketch, const Ref &item) {
    if (shape_of(sketch, item) == Shape::point)
        return item;
    const auto spots = points_of(*sketch.find(item.entity));
    const auto centre = std::find_if(spots.begin(), spots.end(), [](const Ref &spot) { return spot.spot == Spot::center; });
    return centre == spots.end() ? spots.front() : *centre;
}

/** A distance along one axis, from a projected point or from the origin. */
Constraint distance(const Sketch &sketch, bool sideways, const std::optional<Ref> &from, const Ref &to) {
    const std::size_t axis = sideways ? 0 : 1;
    Constraint rule;
    rule.type = sideways ? "horizontal_distance" : "vertical_distance";
    rule.refs = {to};
    rule.value = position(sketch, to).value()[axis];
    if (from) {
        rule.refs = {*from, to};
        rule.value = *rule.value - position(sketch, *from).value()[axis];
    } else {
        rule.value = *rule.value - origin_of(sketch)[axis];
        rule.from = sketch.origin;
    }
    return rule;
}

/** The way that a shape points, by the first thing of it that has one. */
std::optional<Constraint> heading(const Sketch &sketch, const Figure &figure) {
    Constraint rule;
    rule.type = "angle";
    const auto between = [&](const Ref &a, const Ref &b) {
        const auto from = position(sketch, a).value(), to = position(sketch, b).value();
        rule.refs = {a, b};
        rule.value = std::atan2(to[1] - from[1], to[0] - from[0]);
        return rule;
    };
    const auto &first = *sketch.find(figure.edges.front());
    switch (first.kind) {
    case Kind::line:
        rule = between({first.id, Spot::start}, {first.id, Spot::end});
        rule.refs = {{first.id, Spot::whole}};
        return rule;
    case Kind::arc:
        return between({first.id, Spot::center}, {first.id, Spot::start});
    case Kind::ellipse:
        rule.refs = {{first.id, Spot::whole}};
        rule.value = std::atan2(first.numbers[3] - first.numbers[1], first.numbers[2] - first.numbers[0]);
        return rule;
    case Kind::spline:
        return between({first.through[0], Spot::whole}, {first.through[1], Spot::whole});
    case Kind::point:
    case Kind::circle:
        break;
    }
    return {};
}

/** The next rule that a shape needs to be in place; nothing when it is. */
std::optional<Constraint> next_rule(const Sketch &sketch, const Figure &figure, const std::vector<Freedom> &ways, const std::optional<Ref> &from) {
    std::vector<const Freedom *> moves;
    for (const auto &way : ways)
        if (way.kind == Freedom::Kind::move)
            moves.push_back(&way);
    if (moves.size() == 2 && !from) {
        auto rule = lock(sketch, {}, figure.anchor);
        rule.from = sketch.origin;
        return rule;
    }
    if (!moves.empty())
        return distance(sketch, std::abs(moves[0]->x) >= std::abs(moves[0]->y), from, figure.anchor);
    return ways.empty() ? std::nullopt : heading(sketch, figure);
}

} // namespace

std::variant<Sketch, std::string> lock_position(const Sketch &sketch, const std::vector<Ref> &items, const Words &words) {
    std::optional<Ref> from;
    for (const auto &item : items)
        if (const auto *entity = sketch.find(item.entity); entity && entity->reference && entity->kind != Kind::spline && !from)
            from = point_of(sketch, item);
    auto wanted = figures(sketch, words);
    const auto names = [&](const Figure &figure) {
        return std::any_of(items.begin(), items.end(), [&](const Ref &item) { return std::find(figure.entities.begin(), figure.entities.end(), item.entity) != figure.entities.end(); });
    };
    if (std::any_of(wanted.begin(), wanted.end(), names))
        std::erase_if(wanted, [&](const Figure &figure) { return !names(figure); });
    Sets hung; // what hangs together: a rule for one shape can put the next in place too
    for (const auto &rule : sketch.constraints)
        for (const auto &ref : rule.refs)
            if (const auto *entity = sketch.find(ref.entity); entity && !entity->reference)
                for (const auto &other : rule.refs)
                    if (const auto *with = sketch.find(other.entity); with && !with->reference)
                        hung.join(ref.entity, other.entity);
    std::vector<std::string> all;
    for (const auto &figure : wanted)
        all.insert(all.end(), figure.entities.begin(), figure.entities.end());
    Sketch out = sketch;
    std::string position;
    bool more = true;
    for (std::size_t round = 0; more && round < 3 * wanted.size() + 1; ++round) { // each has a rule for one shape of each group; a shape needs three at most
        more = false;
        const auto report = analyse(hanging_on(out, all), wanted);
        if (report.analysis.state == State::conflict)
            return fill(words, "disagree", {});
        std::set<std::string> changed;
        for (std::size_t i = 0; i < wanted.size(); ++i) {
            const auto group = hung.root(wanted[i].entities.front());
            if (changed.count(group))
                continue;
            auto rule = next_rule(out, wanted[i], report.figures[i].directions, from);
            if (!rule)
                continue;
            changed.insert(group);
            more = true;
            rule->id = new_rule(out);
            if (position.empty())
                position = rule->id;
            rule->position = position;
            out.constraints.push_back(std::move(*rule));
        }
    }
    if (position.empty())
        return fill(words, "in_place", {});
    return out;
}

} // namespace sketch
