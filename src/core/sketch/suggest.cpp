#include "core/sketch/suggest.h"

#include "core/sketch/solver.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <numbers>
#include <set>
#include <utility>

namespace sketch {

const double NEARLY = 3 * std::numbers::pi / 180;

namespace {

/** Less than this apart is the same place, in mm. */
constexpr double SAME = 1e-6;

/** The spots of an entity that are points. */
std::vector<Ref> points_of(const Entity &entity) {
    switch (entity.kind) {
    case Kind::point:
        return {{entity.id, Spot::whole}};
    case Kind::line:
        return {{entity.id, Spot::start}, {entity.id, Spot::end}};
    case Kind::arc:
        return {{entity.id, Spot::start}, {entity.id, Spot::end}, {entity.id, Spot::center}};
    case Kind::circle:
    case Kind::ellipse:
        break;
    case Kind::spline: // its points are entities
        return {};
    }
    return {{entity.id, Spot::center}};
}

/** The entities that hang together with some of them through rules, those included, and the rules between them. */
Sketch hanging_on(const Sketch &sketch, const std::vector<std::string> &some) {
    std::set<std::string> in(some.begin(), some.end());
    for (bool more = true; more;) {
        more = false;
        for (const auto &entity : sketch.entities)
            if (!entity.through.empty() && in.count(entity.id))
                for (const auto &id : entity.through)
                    more = in.insert(id).second || more;
        for (const auto &rule : sketch.constraints) {
            const auto held = static_cast<std::size_t>(
                std::count_if(rule.refs.begin(), rule.refs.end(), [&](const Ref &ref) { return in.count(ref.entity); }));
            if (held == 0 || held == rule.refs.size())
                continue;
            for (const auto &ref : rule.refs)
                more = in.insert(ref.entity).second || more;
        }
    }
    Sketch part;
    std::copy_if(sketch.entities.begin(), sketch.entities.end(), std::back_inserter(part.entities),
                 [&](const Entity &entity) { return in.count(entity.id); });
    std::copy_if(sketch.constraints.begin(), sketch.constraints.end(), std::back_inserter(part.constraints),
                 [&](const Constraint &rule) { return !rule.refs.empty() && in.count(rule.refs[0].entity); });
    return part;
}

/** The same with everything but `free` held where it is, and without the rules between what is held. */
Sketch holding(Sketch part, const std::vector<std::string> &free) {
    const auto is_free = [&](const std::string &id) { return std::find(free.begin(), free.end(), id) != free.end(); };
    for (auto &entity : part.entities)
        entity.reference = entity.reference || !is_free(entity.id);
    auto &rules = part.constraints;
    rules.erase(std::remove_if(rules.begin(), rules.end(),
                               [&](const Constraint &rule) {
                                   return std::none_of(rule.refs.begin(), rule.refs.end(),
                                                       [&](const Ref &ref) { return is_free(ref.entity); });
                               }),
                rules.end());
    return part;
}

/** Puts the numbers of the entities of a part back into the whole. */
void put_back(Sketch &sketch, const Sketch &part) {
    for (const auto &moved : part.entities)
        for (auto &entity : sketch.entities)
            if (entity.id == moved.id)
                entity.numbers = moved.numbers;
}

/** The farthest that a point of an entity has moved. */
double moved(const Sketch &before, const Sketch &after) {
    double most = 0;
    for (const auto &entity : after.entities) {
        for (const auto &ref : points_of(entity))
            most = std::max(most, length(vec(*position(after, ref)) - vec(*position(before, ref))));
        if (entity.kind == Kind::circle || entity.kind == Kind::arc)
            most = std::max(most, std::abs(entity.numbers[2] - before.find(entity.id)->numbers[2]));
    }
    return most;
}

/** The angle between two ways, from 0 to half a turn. */
double turn(Vec a, Vec b) { return std::atan2(std::abs(cross(a, b)), dot(a, b)); }

Vec direction(const Entity &line) {
    return {line.numbers[2] - line.numbers[0], line.numbers[3] - line.numbers[1]};
}

} // namespace

Vec onward(const Sketch &sketch, const Ref &end) {
    const auto &entity = *sketch.find(end.entity);
    const auto curve = curve_of(entity);
    return end.spot == Spot::end ? unit(curve.towards(curve.to)) : unit(curve.towards(curve.from)) * -1;
}

std::optional<Target> target(const Sketch &sketch, Vec point, double reach) {
    std::optional<Target> best;
    double nearest = reach;
    const auto take = [&](const char *rule, Ref ref, Vec at) {
        if (const double away = length(at - point); away <= nearest && (!best || away < nearest)) {
            nearest = away;
            best = Target{rule, std::move(ref), at};
        }
    };
    for (const auto &entity : sketch.entities)
        for (const auto &ref : points_of(entity))
            take("coincident", ref, vec(*position(sketch, ref)));
    if (best)
        return best;
    take("lock", {}, {0, 0});
    if (best)
        return best;
    for (const auto &entity : sketch.entities)
        if (entity.kind == Kind::line)
            take("midpoint", {entity.id, Spot::whole}, curve_of(entity).at(0.5));
    if (best)
        return best;
    for (const auto &entity : sketch.entities)
        if (entity.kind != Kind::point && entity.kind != Kind::spline) { // nothing is kept on a spline yet
            const auto curve = curve_of(entity);
            take("on", {entity.id, Spot::whole}, curve.at(curve.nearest(point)));
        }
    return best;
}

Suggest::Suggest(Drawn &drawn, Ref first, double size, double reach)
    : drawn_(drawn), first_(std::move(first)), size_(size), reach_(reach) {}

bool Suggest::settle() {
    const auto solved = least(hanging_on(drawn_.sketch, drawn_.entities), INFINITY);
    if (solved)
        put_back(drawn_.sketch, *solved);
    return solved.has_value();
}

std::optional<Sketch> Suggest::least(const Sketch &part, double allowed) const {
    auto held = holding(part, drawn_.entities);
    auto pinned = held;
    pinned.constraints.push_back(lock(pinned, "pin", first_));
    for (const auto *attempt : std::initializer_list<const Sketch *>{&pinned, &held, &part}) {
        const auto solved = solve(*attempt);
        if (solved.status != Status::solved || moved(part, solved.sketch) > allowed)
            continue;
        auto result = part;
        put_back(result, solved.sketch);
        return result;
    }
    return {};
}

bool Suggest::offer(Constraint rule, Vec mark) {
    auto with = drawn_.sketch;
    with.constraints.push_back(rule);
    if (problem(with, rule))
        return false;
    const auto after = hanging_on(with, drawn_.entities);
    // Without the rule the same entities, which may then hang together no longer.
    auto before = after;
    before.constraints.erase(std::remove_if(before.constraints.begin(), before.constraints.end(),
                                            [&](const Constraint &c) { return c.id == rule.id; }),
                             before.constraints.end());
    const auto now = least(after, 2 * reach_ + 2 * std::tan(NEARLY) * size_ + SAME);
    if (!now)
        return false;
    const auto was = analyse(before), is = analyse(*now);
    if (is.freedoms >= was.freedoms || is.conflicting.size() > was.conflicting.size() ||
        (rule.type != "coincident" && std::find(is.redundant.begin(), is.redundant.end(), rule.id) != is.redundant.end()))
        return false;
    put_back(with, *now);
    drawn_.sketch = std::move(with);
    drawn_.rules.push_back({std::move(rule), mark});
    return true;
}

bool Suggest::add(const std::string &type, std::vector<Ref> refs, Vec mark) {
    return offer({new_rule(drawn_.sketch), type, std::move(refs), {}, {}, true}, mark);
}

bool Suggest::keep(const Ref &point, Vec at) {
    return offer({new_rule(drawn_.sketch), "lock", {point}, {}, {at.x, at.y}, true}, at);
}

void Suggest::straighten(const std::string &line) {
    const Ref whole{line, Spot::whole};
    const auto way = direction(*drawn_.sketch.find(line));
    const auto middle = curve_of(*drawn_.sketch.find(line)).at(0.5);
    const double slope = std::atan2(std::abs(way.y), std::abs(way.x));
    // A drawn angle of exactly 3 degrees may come out a rounding error above it.
    const double nearly = NEARLY + 1e-9;
    if (slope <= nearly || slope >= std::numbers::pi / 2 - nearly) {
        add(slope <= nearly ? "horizontal" : "vertical", {whole}, middle);
        return;
    }
    const auto others = drawn_.sketch.entities;
    for (const auto spot : {Spot::start, Spot::end}) {
        const auto end = vec(*position(drawn_.sketch, {line, spot}));
        for (const auto &other : others) {
            if (other.kind != Kind::line ||
                std::find(drawn_.entities.begin(), drawn_.entities.end(), other.id) != drawn_.entities.end())
                continue;
            const auto curve = curve_of(other);
            if (length(curve.at(curve.nearest(end)) - end) > SAME)
                continue;
            const double angle = turn(way, direction(other));
            const bool along = std::min(angle, std::numbers::pi - angle) <= nearly;
            if ((along || std::abs(angle - std::numbers::pi / 2) <= nearly) &&
                add(along ? "parallel" : "perpendicular", {{other.id, Spot::whole}, whole}, middle))
                return;
        }
    }
}

void Suggest::smooth(const std::string &arc, const Ref &start) {
    const auto at = vec(*position(drawn_.sketch, start));
    const auto way = onward(drawn_.sketch, start) * -1; // into the arc
    const auto others = drawn_.sketch.entities;
    for (const auto &other : others) {
        if ((other.kind != Kind::line && other.kind != Kind::arc) ||
            std::find(drawn_.entities.begin(), drawn_.entities.end(), other.id) != drawn_.entities.end())
            continue;
        for (const auto spot : {Spot::start, Spot::end}) {
            const Ref end{other.id, spot};
            if (length(vec(*position(drawn_.sketch, end)) - at) <= SAME &&
                turn(way, onward(drawn_.sketch, end)) <= NEARLY + 1e-9 &&
                add("tangent", {{other.id, Spot::whole}, {arc, Spot::whole}}, at))
                return;
        }
    }
}

void Suggest::smooth_spline(const std::string &id) {
    const auto spline = *drawn_.sketch.find(id);
    if (spline.through.front() == spline.through.back())
        return;
    const auto curves = curves_of(drawn_.sketch, spline);
    if (curves.empty())
        return;
    for (const bool first : {true, false}) {
        const auto way = first ? curves.front().towards(0) : curves.back().towards(1) * -1;
        for (const auto &end : joined_with(drawn_.sketch, {first ? spline.through.front() : spline.through.back(), Spot::whole})) {
            const auto &other = *drawn_.sketch.find(end.entity);
            if ((other.kind != Kind::line && other.kind != Kind::arc) || end.spot == Spot::center ||
                turn(way, onward(drawn_.sketch, end)) > NEARLY + 1e-9)
                continue;
            // It takes no freedom from the points, only the direction from the curve, so there is nothing to solve.
            const Constraint rule{new_rule(drawn_.sketch), "tangent", {{other.id, Spot::whole}, {id, Spot::whole}}, {}, {}, true};
            drawn_.sketch.constraints.push_back(rule);
            drawn_.rules.push_back({rule, vec(*position(drawn_.sketch, end))});
            break;
        }
    }
}

} // namespace sketch
