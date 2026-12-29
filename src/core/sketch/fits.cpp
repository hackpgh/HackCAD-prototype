#include "core/sketch/fits.h"

#include "core/sketch/curves.h"
#include "core/sketch/edit.h"
#include "core/sketch/measure.h"
#include "core/sketch/part.h"
#include "core/sketch/pattern.h"
#include "core/sketch/polygon_turn.h"
#include "core/sketch/solver.h"
#include "core/sketch/spline.h"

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
        return entity && entity->fixed();
    });
    return fixed || std::any_of(rule.begin(), rule.end(), [&](const Constraint &one) { return problem(sketch, one).has_value(); }) ? Rules{} : rule;
}

} // namespace

bool in_force(const Sketch &sketch, Constraint rule) {
    auto with = sketch;
    rule.id = new_rule(with);
    if (!holds(sketch, rule))
        return false;
    with.constraints.push_back(rule);
    const auto after = hanging_on(with, entities_of({rule}));
    auto before = after;
    std::erase_if(before.constraints, [&](const Constraint &one) { return one.id == rule.id; });
    return freedoms(after) >= freedoms(before);
}

namespace {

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
        return Clash{fill(words, "already.all", {})};
    return out;
}

/** What a wish comes to. */
struct Asked {
    Rules rules;                    ///< Empty when the items do not fit. New ones have no ID yet.
    std::optional<std::size_t> at;  ///< The place of the dimension whose size changes.
    std::optional<double> was;      ///< The size that a dimension has or had.
    const char *why = "unfit";      ///< Which words say why there are no rules.
};

/** Which words say why a typed size cannot be one; null when it can. */
const char *refused(const Sketch &sketch, const Constraint &rule, double size) {
    if (rule.type == "angle")
        return rule.refs.size() == 2 && shape_of(sketch, rule.refs[0]) == Shape::line && !(size > 0 && size < full_turn) ? "angle.range" : nullptr;
    return size > 0 || rule.type == "offset" ? nullptr : "size.zero";
}

Asked asked_for(const Sketch &sketch, const Wish &wish) {
    Asked out;
    Constraint rule;
    if (!wish.rule.empty()) {
        const auto known = std::find_if(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &one) { return one.id == wish.rule; });
        if (known == sketch.constraints.end() || !known->value || (!wish.value && !wish.measure))
            return out;
        out.at = static_cast<std::size_t>(known - sketch.constraints.begin());
        out.was = known->value;
        rule = *known;
        rule.driving = true; // until the others turn out to say it already
    } else {
        const Items items(sketch, wish.items);
        out.rules = build(sketch, wish.type, items);
        if (!out.rules.empty() || wish.items.empty())
            return out;
        rule = {{}, wish.type, wish.items, 1.0, {}, true};
        rule.turned = wish.turned;
        rule.label = wish.label;
        count_from_origin(sketch, rule);
        if (problem(sketch, rule)) // no dimension either, or not of these items
            return out;
        out.was = measured(sketch, rule);
        if (!out.was)
            return out;
    }
    if (wish.value)
        if (const auto *why = refused(sketch, rule, *wish.value)) {
            out.why = why;
            return out;
        }
    rule.value = wish.value.value_or(*out.was);
    const bool sided = rule.type == "horizontal_distance" || rule.type == "vertical_distance" || (rule.type == "angle" && rule.refs.size() == 1);
    if (wish.value && sided && *rule.value > 0)
        rule.value = std::copysign(*rule.value, *out.was); // a typed size says how far, and not to which side
    if (!problem(sketch, rule))
        out.rules = {rule};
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
    return add_rule(sketch, Wish{.type = type, .items = items}, length, words);
}

std::variant<Ruled, Clash> add_rule(const Sketch &sketch, const Wish &wish, const Length &length, const Words &words) {
    if (wish.type == "lock" && wish.items.empty())
        return lock_all(sketch, words);
    auto all = sketch;
    if (const auto unknown = remove_rules(all, wish.remove))
        return Clash{fill(words, "gone", {})};
    auto asked = asked_for(all, wish);
    if (asked.rules.empty())
        return Clash{fill(words, asked.why, {})};
    auto &place = all.constraints;
    if (asked.at) // a changed size is tried like a new one, and gets its old place back
        place.erase(place.begin() + static_cast<std::ptrdiff_t>(*asked.at));
    const auto before = all;
    const bool is_size = asked.rules[0].value.has_value();
    Ruled out{std::move(all), {}};
    Rules added;
    for (auto &rule : asked.rules) {
        rule.driving = !(is_size && (wish.measure || in_force(out.sketch, rule))); // one that the others say already only measures
        if (!is_size && in_force(out.sketch, rule))
            continue;
        if (rule.id.empty())
            rule.id = new_rule(out.sketch);
        if (asked.at && rule.driving)
            lead(out.sketch, rule); // a polygon keeps its place and shape while its angle changes (R-SKT-058)
        out.sketch.constraints.push_back(rule);
        out.rules.push_back(rule.id);
        added.push_back(rule);
    }
    if (added.empty())
        return Clash{fill(words, "already", {{"a", sentence(asked.rules[0], sketch, Names(sketch, words), length, words)}})};
    if (added[0].driving) {
        const auto part = hanging_on(out.sketch, entities_of(added));
        const bool large = part.entities.size() > LARGE, nearby = large && fight_nearby(out.sketch, added);
        auto done = nearby ? std::nullopt : solved(part, added[0], false);
        bool sure = !large || nearby || (wish.single && !wish.patient);
        if (!done && !sure) {
            auto verdict = judged(part, added[0]);
            done = std::move(verdict.done);
            sure = verdict.sure;
        }
        if (!done) {
            if (wish.single)
                return Clash{};
            if (!part.patterns.empty() && solve(part).reason == COPY_FOLLOWS)
                return Clash{COPY_FOLLOWS};
            const auto without = [&](const std::vector<std::string> &ids, bool patient) -> std::optional<Sketch> {
                if (wish.looking.stop && wish.looking.stop())
                    return std::nullopt; // the result is not wanted
                auto other = wish;
                other.remove.insert(other.remove.end(), ids.begin(), ids.end());
                other.single = true;
                other.patient = patient;
                auto made = add_rule(sketch, other, length, words);
                return std::holds_alternative<Ruled>(made) ? std::optional(std::move(std::get<Ruled>(made).sketch)) : std::nullopt;
            };
            const auto whole = [&] { return (done = solved(part, added[0], true)).has_value(); };
            if (auto clash = explained(before, added, asked.was, wish.ways ? without : Without{}, sure ? std::function<bool()>{} : whole, length, words,
                                         wish.looking))
                return std::move(*clash);
        }
        put_back(out.sketch, *done);
    }
    if (asked.at)
        std::rotate(out.sketch.constraints.begin() + static_cast<std::ptrdiff_t>(*asked.at), out.sketch.constraints.end() - 1, out.sketch.constraints.end());
    measure(out.sketch);
    return out;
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
