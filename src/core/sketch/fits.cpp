#include "core/sketch/fits.h"

#include "core/sketch/curves.h"
#include "core/sketch/edit.h"
#include "core/sketch/part.h"
#include "core/sketch/solver.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <numbers>
#include <set>
#include <utility>

namespace sketch {
namespace {

/** So many rules are tried to find those that a new one fights with; in a larger part the nearest ones. */
constexpr std::size_t TRIED = 60;
/** So many rules are named in a message. */
constexpr std::size_t NAMED = 3;
/** A part with more entities is locked at once and not one entity after another. */
constexpr std::size_t LARGE = 50;
/** A line or circle that gets smaller than this part of itself has been solved away, which is no solution. */
constexpr double GONE = 1e-3;

using Rules = std::vector<Constraint>;

/** What is selected, by what it is. */
struct Items {
    std::vector<Ref> all, points, lines, rounds, ovals;
    bool others = false; ///< A spline, or something that is not there.

    Items(const Sketch &sketch, const std::vector<Ref> &items) : all(items) {
        for (const auto &item : items) {
            const auto shape = shape_of(sketch, item);
            auto *list = shape == Shape::point                              ? &points
                         : shape == Shape::line                             ? &lines
                         : shape == Shape::circle || shape == Shape::arc    ? &rounds
                         : shape == Shape::ellipse                          ? &ovals
                                                                            : nullptr;
            if (list)
                list->push_back(item);
            else
                others = true;
        }
    }
    /** Exactly so many of each. */
    bool are(std::size_t p, std::size_t l, std::size_t r = 0, std::size_t o = 0) const {
        return !others && points.size() == p && lines.size() == l && rounds.size() == r && ovals.size() == o;
    }
    bool apart(const Ref &a, const Ref &b) const { return a.entity != b.entity; }
};

Vec at(const Sketch &sketch, const Ref &point) { return vec(*position(sketch, point)); }

Vec direction(const Entity &line) { return {line.numbers[2] - line.numbers[0], line.numbers[3] - line.numbers[1]}; }

/** The angle between two lines, from 0 to a quarter of a turn. */
double angle_between(Vec a, Vec b) { return std::atan2(std::abs(cross(a, b)), std::abs(dot(a, b))); }

/** A point on the other side of a line. */
Vec mirrored(const Entity &line, Vec point) {
    const Vec from{line.numbers[0], line.numbers[1]}, along = unit(direction(line));
    return point - left(along) * (2 * cross(along, point - from));
}

Constraint plain(const std::string &type, std::vector<Ref> refs) { return {{}, type, std::move(refs), {}, {}, true}; }

/** Which end of the second line is across from the start of the first. */
bool crosswise(const Sketch &sketch, const std::vector<Ref> &lines) {
    const auto &axis = *sketch.find(lines[2].entity);
    const auto away = [&](Spot a, Spot b) {
        return length(mirrored(axis, at(sketch, {lines[0].entity, a})) - at(sketch, {lines[1].entity, b}));
    };
    return away(Spot::start, Spot::end) + away(Spot::end, Spot::start) < away(Spot::start, Spot::start) + away(Spot::end, Spot::end);
}

/** The rules that say it; empty when the items do not fit. The IDs are still missing. */
Rules build(const Sketch &sketch, const std::string &type, const Items &items) {
    const auto &all = items.all;
    const auto rule = [&]() -> Rules {
        if (type == "horizontal" || type == "vertical")
            return items.are(0, 1) || items.are(2, 0) ? Rules{plain(type, all)} : Rules{};
        if (type == "parallel" || type == "perpendicular" || type == "collinear")
            return items.are(0, 2) ? Rules{plain(type, all)} : Rules{};
        if (type == "tangent")
            return items.are(0, 1, 1) || items.are(0, 0, 2) ? Rules{plain(type, all)} : Rules{};
        if (type == "concentric")
            return items.are(0, 0, 2) ? Rules{plain(type, all)} : Rules{};
        if (type == "coincident" && items.are(2, 0))
            return items.apart(all[0], all[1]) ? Rules{plain(type, all)} : Rules{};
        if (type == "coincident" && items.are(1, 1))
            return items.apart(all[0], all[1]) ? Rules{plain("on", {items.points[0], items.lines[0]})} : Rules{};
        if (type == "midpoint" && items.are(1, 1))
            return items.apart(all[0], all[1]) ? Rules{plain(type, {items.points[0], items.lines[0]})} : Rules{};
        if (type == "on" && (items.are(1, 0, 1) || items.are(1, 0, 0, 1)))
            return items.apart(all[0], all[1]) ? Rules{plain(type, {items.points[0], items.rounds.empty() ? items.ovals[0] : items.rounds[0]})} : Rules{};
        if (type == "equal" && all.size() >= 2 && (items.are(0, all.size()) || items.are(0, 0, all.size()))) {
            Rules chain;
            for (std::size_t i = 1; i < all.size(); ++i)
                chain.push_back(plain(type, {all[i - 1], all[i]}));
            return chain;
        }
        if (type == "symmetric" && all.size() == 3 && shape_of(sketch, all[2]) == Shape::line &&
            shape_of(sketch, all[0]) == shape_of(sketch, all[1]) && items.apart(all[0], all[2]) && items.apart(all[1], all[2])) {
            if (!items.are(0, 3))
                return {plain(type, all)};
            const bool cross = crosswise(sketch, all);
            return {plain(type, {{all[0].entity, Spot::start}, {all[1].entity, cross ? Spot::end : Spot::start}, all[2]}),
                    plain(type, {{all[0].entity, Spot::end}, {all[1].entity, cross ? Spot::start : Spot::end}, all[2]})};
        }
        if (type == "lock" && items.are(1, 0))
            return {lock(sketch, {}, all[0])};
        return {};
    }();
    // Nothing can be asked of what is projected from elsewhere.
    const bool fixed = std::all_of(all.begin(), all.end(), [&](const Ref &item) {
        const auto *entity = sketch.find(item.entity);
        return entity && entity->reference;
    });
    return fixed || std::any_of(rule.begin(), rule.end(), [&](const Constraint &one) { return problem(sketch, one).has_value(); }) ? Rules{} : rule;
}

std::vector<std::string> entities_of(const Rules &rules) {
    std::vector<std::string> ids;
    for (const auto &rule : rules)
        for (const auto &ref : rule.refs)
            if (std::find(ids.begin(), ids.end(), ref.entity) == ids.end())
                ids.push_back(ref.entity);
    return ids;
}

/** Whether the others say it already: it is true now, and takes no freedom. */
bool in_force(const Sketch &sketch, Constraint rule) {
    auto with = sketch;
    rule.id = new_rule(with);
    if (!holds(sketch, rule))
        return false;
    with.constraints.push_back(rule);
    const auto after = hanging_on(with, entities_of({rule}));
    auto before = after;
    std::erase_if(before.constraints, [&](const Constraint &one) { return one.id == rule.id; });
    return analyse(after).freedoms >= analyse(before).freedoms;
}

/** How far the geometry is from meeting a rule: 0 when it does, about 1 when it takes a large change. */
double away_from(const Sketch &sketch, const std::string &type, const Items &items) {
    const double half = std::numbers::pi / 4;
    const auto entity = [&](const Ref &ref) -> const Entity & { return *sketch.find(ref.entity); };
    const auto radius = [&](const Ref &ref) { return entity(ref).numbers[2]; };
    const auto middle = [&](const Ref &ref) { return Vec{entity(ref).numbers[0], entity(ref).numbers[1]}; };
    const auto size = [&](const Ref &ref) {
        const auto &one = entity(ref);
        return std::max(1e-9, one.kind == Kind::line ? length(direction(one)) : one.kind == Kind::circle || one.kind == Kind::arc ? one.numbers[2] : 10.0);
    };
    if (type == "horizontal" || type == "vertical") {
        const Vec way = items.lines.empty() ? at(sketch, items.points[1]) - at(sketch, items.points[0]) : direction(entity(items.lines[0]));
        return angle_between(way, type == "horizontal" ? Vec{1, 0} : Vec{0, 1}) / half;
    }
    if (type == "parallel" || type == "perpendicular" || type == "collinear") {
        const auto &a = entity(items.lines[0]), &b = entity(items.lines[1]);
        const double angle = angle_between(direction(a), direction(b));
        if (type == "perpendicular")
            return (std::numbers::pi / 2 - angle) / half;
        const double aside = std::abs(cross(unit(direction(a)), curve_of(b).at(0.5) - Vec{a.numbers[0], a.numbers[1]}));
        return angle / half + (type == "parallel" ? 0 : aside / size(items.lines[0]));
    }
    if (type == "tangent" && !items.lines.empty()) {
        const auto &line = entity(items.lines[0]);
        const double aside = std::abs(cross(unit(direction(line)), middle(items.rounds[0]) - Vec{line.numbers[0], line.numbers[1]}));
        return std::abs(aside - radius(items.rounds[0])) / radius(items.rounds[0]);
    }
    if (type == "tangent" || type == "concentric") {
        const double a = radius(items.rounds[0]), b = radius(items.rounds[1]), apart = length(middle(items.rounds[0]) - middle(items.rounds[1]));
        return (type == "concentric" ? apart : std::min(std::abs(apart - a - b), std::abs(apart - std::abs(a - b)))) / std::max(a, b);
    }
    if (type == "equal") {
        double least = INFINITY, most = 0;
        for (const auto &item : items.all) {
            least = std::min(least, size(item));
            most = std::max(most, size(item));
        }
        return (most - least) / most;
    }
    if (type == "coincident" && items.lines.empty())
        return length(at(sketch, items.points[0]) - at(sketch, items.points[1])) / std::max(size(items.points[0]), size(items.points[1]));
    if (type == "coincident" || type == "midpoint") {
        const auto line = curve_of(entity(items.lines[0]));
        const auto point = at(sketch, items.points[0]);
        return length(point - line.at(type == "midpoint" ? 0.5 : line.nearest(point))) / size(items.lines[0]);
    }
    if (type == "on") {
        const auto curve = curve_of(entity(items.rounds.empty() ? items.ovals[0] : items.rounds[0]));
        const auto point = at(sketch, items.points[0]);
        return length(point - curve.at(curve.nearest(point))) / std::max(1e-9, length(curve.along));
    }
    if (type == "symmetric") {
        const auto where = [&](const Ref &item) {
            const auto shape = shape_of(sketch, item);
            return shape == Shape::point ? at(sketch, item) : shape == Shape::line ? curve_of(entity(item)).at(0.5) : middle(item);
        };
        const auto a = where(items.all[0]), b = where(items.all[1]);
        return length(mirrored(entity(items.all[2]), a) - b) / std::max(1e-9, length(a - b));
    }
    return type == "lock" ? 10 : 11; // these fit always, so they come last
}

/** How large an entity is, for what may not shrink to nothing; 1 for a point and a spline. */
double size_of(const Entity &one) {
    return one.kind == Kind::line                                  ? length(direction(one))
           : one.kind == Kind::circle || one.kind == Kind::arc     ? one.numbers[2]
           : one.kind == Kind::ellipse                             ? one.numbers[4]
                                                                   : 1;
}

/**
 * The same a little out of place. From a line that is exactly upright the solver finds no way to lay it down: to either
 * side is as good as to the other.
 */
Sketch nudged(Sketch sketch) {
    double turn = 1;
    for (auto &entity : sketch.entities) {
        if (entity.reference || entity.kind == Kind::spline)
            continue;
        const double by = 0.02 * size_of(entity);
        const std::size_t places = entity.kind == Kind::line || entity.kind == Kind::ellipse ? 4 : 2; // numbers that are places
        for (std::size_t i = 0; i < places; ++i, turn += 2.4)
            entity.numbers[i] += by * std::cos(turn);
    }
    return sketch;
}

/** Solves a sketch; nothing when it has no solution, or only one in which something has shrunk to a point. */
std::optional<Sketch> solved(const Sketch &part) {
    for (const bool again : {false, true}) {
        auto result = solve(again ? nudged(part) : part);
        if (result.status != Status::solved)
            continue;
        bool whole = true;
        for (std::size_t i = 0; i < part.entities.size(); ++i)
            whole = whole && size_of(result.sketch.entities[i]) >= GONE * size_of(part.entities[i]);
        if (whole)
            return std::move(result.sketch);
    }
    return {};
}

/**
 * The rules that fight with the new ones: those that cannot hold beside them even with nothing else there, or else those
 * of which each one gone makes room. The nearest come first.
 */
std::vector<std::string> fought(const Sketch &part, const Rules &added) {
    const auto is_new = [&](const Constraint &rule) {
        return std::any_of(added.begin(), added.end(), [&](const Constraint &one) { return one.id == rule.id; });
    };
    // Outwards from what the new rules name.
    std::vector<const Constraint *> near;
    auto reached = entities_of(added);
    std::set<const Constraint *> seen;
    for (std::size_t i = 0; i < reached.size() && near.size() < TRIED; ++i)
        for (const auto &rule : part.constraints) {
            if (is_new(rule) || !rule.driving || std::none_of(rule.refs.begin(), rule.refs.end(), [&](const Ref &ref) { return ref.entity == reached[i]; }) ||
                !seen.insert(&rule).second)
                continue;
            near.push_back(&rule);
            for (const auto &ref : rule.refs)
                if (std::find(reached.begin(), reached.end(), ref.entity) == reached.end())
                    reached.push_back(ref.entity);
        }
    near.resize(std::min(near.size(), TRIED));
    std::vector<std::string> found, joints;
    const auto named = entities_of(added);
    std::vector<const Constraint *> between; // that name nothing else
    for (const auto *rule : near)
        if (rule->type != "coincident" &&
            std::all_of(rule->refs.begin(), rule->refs.end(), [&](const Ref &ref) { return std::find(named.begin(), named.end(), ref.entity) != named.end(); }))
            between.push_back(rule);
    for (const auto *rule : between) {
        Sketch alone;
        std::copy_if(part.entities.begin(), part.entities.end(), std::back_inserter(alone.entities), [&](const Entity &one) {
            return std::find(named.begin(), named.end(), one.id) != named.end();
        });
        alone.constraints = added;
        alone.constraints.push_back(*rule);
        if (!problem(alone) && !solved(alone))
            found.push_back(rule->id);
    }
    if (!found.empty())
        return found;
    for (const auto *rule : near) {
        auto without = part;
        std::erase_if(without.constraints, [&](const Constraint &one) { return one.id == rule->id; });
        if (!problem(without) && solved(without))
            (rule->type == "coincident" ? joints : found).push_back(rule->id);
    }
    if (found.empty())
        found = std::move(joints);
    if (!found.empty())
        return found;
    // No single one is to blame: then those between the same things are the ones to look at.
    for (const auto *rule : between)
        found.push_back(rule->id);
    if (!found.empty())
        return found;
    for (const auto &id : analyse(part).conflicting)
        if (std::none_of(added.begin(), added.end(), [&](const Constraint &one) { return one.id == id; }))
            found.push_back(id);
    return found;
}

std::string explained(const Sketch &sketch, const Rules &added, const std::vector<std::string> &against, const Length &length, const Words &words) {
    const Names names(sketch, words);
    const auto said = sentence(added[0], sketch, names, length, words);
    if (against.empty())
        return fill(words, "clash.unknown", {{"a", said}});
    std::string others;
    const auto count = std::min(against.size(), NAMED);
    for (std::size_t i = 0; i < count; ++i) {
        const auto rule = std::find_if(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &one) { return one.id == against[i]; });
        const auto text = sentence(*rule, sketch, names, length, words, Place::inside);
        others = i == 0 ? text : fill(words, i + 1 == count && count == against.size() ? "and" : "comma", {{"a", others}, {"b", text}});
    }
    if (against.size() > count)
        others = fill(words, "more", {{"a", others}, {"n", std::to_string(against.size() - count)}});
    return fill(words, "clash", {{"a", said}, {"b", others}});
}

/** Locks everything that can still move. */
std::variant<Ruled, Clash> lock_all(const Sketch &sketch, const Words &words) {
    Ruled out{sketch, {}};
    std::set<std::string> done;
    for (const auto &first : sketch.entities) {
        if (done.count(first.id))
            continue;
        auto part = hanging_on(sketch, {first.id});
        const bool large = part.entities.size() > LARGE;
        for (bool more = true; more;) {
            more = false;
            const auto state = analyse(part);
            for (const auto &entity : state.entities) {
                if (!entity.free || part.find(entity.entity)->kind == Kind::spline) // the points of a spline are locked
                    continue;
                const auto rule = lock(sketch, new_rule(out.sketch), {entity.entity, Spot::whole});
                out.sketch.constraints.push_back(rule);
                part.constraints.push_back(rule);
                out.rules.push_back(rule.id);
                more = !large;
                if (more)
                    break;
            }
        }
        for (const auto &entity : part.entities)
            done.insert(entity.id);
    }
    if (out.rules.empty())
        return Clash{fill(words, "already.all", {}), {}};
    return out;
}

} // namespace

const std::vector<std::string_view> &member_rules() {
    static const std::vector<std::string_view> all{"coincident", "horizontal", "vertical",   "parallel",  "perpendicular", "tangent", "equal",
                                                   "symmetric",  "midpoint",   "concentric", "collinear", "on",            "lock",    "construction"};
    return all;
}

Fits fits(const Sketch &sketch, const std::vector<Ref> &items) {
    if (items.empty())
        return {{"lock"}, {}};
    const Items sorted(sketch, items);
    std::vector<std::pair<double, std::string>> found;
    Fits out;
    for (const auto name : member_rules()) {
        const std::string type(name);
        if (type == "construction") {
            found.emplace_back(away_from(sketch, type, sorted), type);
            continue;
        }
        const auto rules = build(sketch, type, sorted);
        if (rules.empty())
            continue;
        if (std::all_of(rules.begin(), rules.end(), [&](const Constraint &rule) { return in_force(sketch, rule); }))
            out.already.push_back(type);
        else
            found.emplace_back(away_from(sketch, type, sorted), type);
    }
    std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first < b.first - 1e-9; });
    for (auto &[away, type] : found)
        out.fitting.push_back(std::move(type));
    return out;
}

std::variant<Ruled, Clash> add_rule(const Sketch &sketch, const std::string &type, const std::vector<Ref> &items, const Length &length, const Words &words) {
    if (type == "lock" && items.empty())
        return lock_all(sketch, words);
    auto rules = build(sketch, type, Items(sketch, items));
    if (rules.empty())
        return Clash{fill(words, "unfit", {}), {}};
    Ruled out{sketch, {}};
    Rules added;
    for (auto &rule : rules) {
        if (in_force(out.sketch, rule))
            continue;
        rule.id = new_rule(out.sketch);
        out.sketch.constraints.push_back(rule);
        out.rules.push_back(rule.id);
        added.push_back(rule);
    }
    if (added.empty())
        return Clash{fill(words, "already", {{"a", sentence(rules[0], sketch, Names(sketch, words), length, words)}}), {}};
    const auto part = hanging_on(out.sketch, entities_of(added));
    if (const auto done = solved(part)) {
        put_back(out.sketch, *done);
        return out;
    }
    auto against = fought(part, added);
    auto why = explained(sketch, added, against, length, words);
    return Clash{std::move(why), std::move(against)};
}

std::optional<std::string> remove_rules(Sketch &sketch, const std::vector<std::string> &ids) {
    for (const auto &id : ids)
        if (std::none_of(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &rule) { return rule.id == id; }))
            return id;
    std::set<std::string> positions; // a Lock position goes as a whole
    for (const auto &rule : sketch.constraints)
        if (!rule.position.empty() && std::find(ids.begin(), ids.end(), rule.id) != ids.end())
            positions.insert(rule.position);
    std::erase_if(sketch.constraints, [&](const Constraint &rule) { return positions.count(rule.position) > 0 || std::find(ids.begin(), ids.end(), rule.id) != ids.end(); });
    // What stood on them, such as the tangent of a spline that is joined no longer.
    for (bool more = true; more;) {
        const auto all = sketch;
        more = std::erase_if(sketch.constraints, [&](const Constraint &rule) { return problem(all, rule).has_value(); }) > 0;
    }
    return {};
}

} // namespace sketch
