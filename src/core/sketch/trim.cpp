// Taking a piece away up to what crosses it, and going on to the next curve (R-SKT-013 C5 to C7).
#include "core/sketch/edit.h"
#include "core/sketch/pattern.h"
#include "core/sketch/solver.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

constexpr double SAME = 2e-6; // mm
constexpr double FAR = 1e5;   // mm: far beyond every sketch

/** The curve that is meant, and where. */
struct Target {
    const Entity *entity;
    Curve curve; ///< Of a spline, the piece that is near.
    double t;
};

std::variant<Target, Refused> target(const Sketch &sketch, const Ask &ask, const char *none) {
    if (ask.points.size() != 1 || ask.entities.size() > 1)
        return Refused{none};
    std::optional<Target> found;
    double least = INFINITY;
    for (const auto &entity : sketch.entities) {
        if (entity.kind == Kind::point || (!ask.entities.empty() && entity.id != ask.entities[0]))
            continue;
        for (const auto &curve : curves_of(sketch, entity)) {
            const double t = curve.nearest(ask.points[0]);
            if (const double away = length(curve.at(t) - ask.points[0]); away < least) {
                least = away;
                found = Target{&entity, curve, t};
            }
        }
    }
    if (!found || (ask.entities.empty() && least > std::max(ask.reach, SAME)))
        return Refused{none};
    return *found;
}

/** Another curve that is met, at a t of this one. */
struct Stop {
    double t;
    std::string entity;
};

/** Where the others meet a curve, in the order of its t. */
std::vector<Stop> stops(const Sketch &sketch, const Entity &self, const Curve &curve) {
    std::vector<Stop> all;
    for (const auto &entity : sketch.entities)
        if (entity.kind != Kind::point && entity.id != self.id)
            for (const auto &other : curves_of(sketch, entity))
                for (const auto &meeting : meetings(curve, other))
                    all.push_back({meeting.a, entity.id});
    std::stable_sort(all.begin(), all.end(), [](const Stop &a, const Stop &b) { return a.t < b.t; });
    return all;
}

/** Holds a new end on what it ends at, unless the rest says so already. */
void hold_at(Edited &edited, const Ref &end, const std::string &at) {
    const auto place = vec(*position(edited.sketch, end));
    const auto &other = *edited.sketch.find(at);
    if (other.kind == Kind::spline)
        return;
    auto with = edited.sketch;
    Constraint rule{new_rule(with), "on", {end, {at, Spot::whole}}, {}, {}, true};
    for (const auto spot : {Spot::start, Spot::end})
        if (const auto there = position(with, {at, spot}); there && length(vec(*there) - place) <= SAME)
            rule = {rule.id, "coincident", {end, {at, spot}}, {}, {}, true};
    with.constraints.push_back(std::move(rule));
    auto solved = solve(with);
    if (solved.status != Status::solved)
        return;
    const auto state = analyse(solved.sketch);
    if (state.redundant.empty() && state.conflicting.empty())
        edited.sketch = std::move(solved.sketch);
}

Entity &entity_of(Sketch &sketch, const std::string &id) {
    return *std::find_if(sketch.entities.begin(), sketch.entities.end(), [&](const Entity &one) { return one.id == id; });
}

/** Moves one end of a line or arc to a t of its curve. */
void set_end(Entity &entity, const Curve &curve, Spot spot, double t) {
    const std::size_t first = spot == Spot::start ? 0 : 1;
    if (entity.kind == Kind::line) {
        const auto at = curve.at(t);
        entity.numbers[2 * first] = at.x;
        entity.numbers[2 * first + 1] = at.y;
    } else {
        entity.numbers[3 + first] = t;
    }
}

Edit without(const Sketch &sketch, const Entity &entity) {
    Edited out{sketch};
    std::vector<std::string> gone{entity.id};
    for (const auto &curve : curves_of(sketch, entity))
        out.cut.push_back(curve.corners(curve.from, curve.to));
    for (const auto &id : entity.through) // its points go with it, unless another one needs them
        if (std::none_of(sketch.entities.begin(), sketch.entities.end(), [&](const Entity &other) {
                return other.id != entity.id && std::find(other.through.begin(), other.through.end(), id) != other.through.end();
            }))
            gone.push_back(id);
    drop(out, gone);
    if (!settle(out, {}))
        return Refused{"The rules of this sketch don't allow this to be removed"};
    return out;
}

/** Takes away the copies in the place of one, and the place itself: they are the same shape as the original or not there. */
Edit without_place(const Sketch &sketch, const Copied &copy) {
    Edited out{sketch};
    std::vector<std::string> gone;
    for (const auto &entity : sketch.entities) {
        if (!entity.copied || entity.copied->pattern != copy.pattern || entity.copied->place != copy.place)
            continue;
        gone.push_back(entity.id);
        for (const auto &curve : curves_of(sketch, entity))
            out.cut.push_back(curve.corners(curve.from, curve.to));
    }
    drop(out, gone);
    take_out(out.sketch, copy);
    if (!settle(out, {}))
        return Refused{"The rules of this sketch don't allow this to be removed"};
    return out;
}

/** A circle that is open now is an arc, with what was said about the circle. */
Edit opened(const Sketch &sketch, const Target &from, const std::vector<Stop> &at) {
    Stop before = at.back(), after = at.front();
    before.t -= full_turn;
    for (std::size_t i = 0; i < at.size(); ++i)
        if (at[i].t <= from.t) {
            before = at[i];
            after = i + 1 < at.size() ? at[i + 1] : Stop{at[0].t + full_turn, at[0].entity};
        }
    Edited out{sketch};
    auto &made = out.sketch;
    const auto &n = from.entity->numbers;
    const auto arc = new_entity(made, Kind::arc);
    out.cut = {from.curve.corners(before.t, after.t)};
    const double first = std::remainder(after.t, full_turn);
    entity_of(made, from.entity->id) = {arc, Kind::arc, {n[0], n[1], n[2], first, first + full_turn - (after.t - before.t)}, from.entity->construction};
    for (auto &rule : made.constraints)
        for (auto &ref : rule.refs)
            if (ref.entity == from.entity->id)
                ref.entity = arc;
    out.entities = {arc};
    if (!settle(out, {arc}))
        return Refused{"The rules of this sketch don't allow this to be cut"};
    hold_at(out, {arc, Spot::start}, after.entity);
    hold_at(out, {arc, Spot::end}, before.entity);
    return out;
}

} // namespace

Edit trim(const Sketch &sketch, const Ask &ask) {
    const auto found = target(sketch, ask, "Point at the piece to remove");
    if (const auto *no = std::get_if<Refused>(&found))
        return *no;
    const auto &at = std::get<Target>(found);
    const auto &entity = *at.entity;
    if (entity.reference) // it follows its source, so a piece of it cannot go, but all of it can
        return without(sketch, entity);
    if (entity.copied)
        return without_place(sketch, *entity.copied);
    if (entity.kind == Kind::spline) {
        std::size_t count = 0;
        for (const auto &curve : curves_of(sketch, entity))
            for (const auto &stop : stops(sketch, entity, curve)) {
                const auto place = curve.at(stop.t);
                const auto end_of = [&](const std::string &id) { return length(vec(*position(sketch, {id, Spot::whole})) - place) <= SAME; };
                count += !end_of(entity.through.front()) && !end_of(entity.through.back());
            }
        if (count > 0)
            return Refused{"A spline can't be cut where it is crossed yet"};
        return without(sketch, entity);
    }
    const auto &curve = at.curve;
    auto all = stops(sketch, entity, curve);
    const double slack = SAME / length(curve.towards(at.t));
    if (curve.closed()) {
        std::vector<Stop> apart;
        for (const auto &stop : all)
            if (apart.empty() || stop.t - apart.back().t > slack)
                apart.push_back(stop);
        if (apart.size() > 1 && apart.front().t + full_turn - apart.back().t <= slack)
            apart.pop_back();
        if (apart.size() < 2)
            return without(sketch, entity);
        if (entity.kind == Kind::ellipse)
            return Refused{"An ellipse can't be cut where it is crossed yet"};
        return opened(sketch, at, apart);
    }
    std::erase_if(all, [&](const Stop &stop) { return stop.t <= curve.from + slack || stop.t >= curve.to - slack; });
    std::optional<Stop> before, after;
    for (const auto &stop : all)
        if (stop.t <= at.t)
            before = stop;
        else if (!after)
            after = stop;
    if (!before && !after)
        return without(sketch, entity);
    Edited out{sketch};
    auto &made = out.sketch;
    out.cut = {curve.corners(before ? before->t : curve.from, after ? after->t : curve.to)};
    out.entities = {entity.id};
    std::string rest = entity.id; // what has the old end now
    if (before && after) {        // two pieces stay, the second one as a new entity
        auto second = entity;
        second.id = rest = new_entity(made, entity.kind);
        set_end(second, curve, Spot::start, after->t);
        for (auto &rule : made.constraints) {
            // What touches it at its end touches the new piece.
            if (rule.type == "tangent")
                for (const std::size_t k : {0U, 1U})
                    if (rule.refs[k].entity == entity.id) {
                        const auto &other = *sketch.find(rule.refs[1 - k].entity);
                        const auto same = joined_with(sketch, {entity.id, Spot::end});
                        if (std::any_of(same.begin(), same.end(), [&](const Ref &ref) {
                                return ref.entity == other.id || std::find(other.through.begin(), other.through.end(), ref.entity) != other.through.end();
                            }))
                            rule.refs[k].entity = rest;
                    }
            if (rule.type == "offset")
                continue;
            for (auto &ref : rule.refs)
                if (ref == Ref{entity.id, Spot::end})
                    ref.entity = rest;
        }
        made.entities.push_back(std::move(second));
        out.entities.push_back(rest);
        const Ref a{entity.id, Spot::whole}, b{rest, Spot::whole};
        for (const char *type : entity.kind == Kind::line ? std::vector<const char *>{"collinear"} : std::vector<const char *>{"concentric", "equal"})
            made.constraints.push_back({new_rule(made), type, {a, b}, {}, {}, true});
    }
    if (before)
        set_end(entity_of(made, entity.id), curve, Spot::end, before->t);
    else
        set_end(entity_of(made, entity.id), curve, Spot::start, after->t);
    if (!settle(out, out.entities))
        return Refused{"The rules of this sketch don't allow this to be cut"};
    if (before)
        hold_at(out, {entity.id, Spot::end}, before->entity);
    if (after)
        hold_at(out, {rest, Spot::start}, after->entity);
    return out;
}

Edit extend(const Sketch &sketch, const Ask &ask) {
    const auto found = target(sketch, ask, "Point at the end to make longer");
    if (const auto *no = std::get_if<Refused>(&found))
        return *no;
    if (std::get<Target>(found).entity->reference)
        return Refused{"This comes from outside the sketch and can't be changed here"};
    if (std::get<Target>(found).entity->copied)
        return Refused{COPY_STAYS};
    const auto &at = std::get<Target>(found);
    const auto &entity = *at.entity;
    const auto &curve = at.curve;
    if (entity.kind != Kind::line && entity.kind != Kind::arc)
        return Refused{"Only lines and arcs can be made longer"};
    const bool up = at.t - curve.from > curve.to - at.t;
    const double end = up ? curve.to : curve.from, sign = up ? 1 : -1;
    const double slack = SAME / length(curve.towards(end));
    auto ahead = curve; // what is beyond the end
    if (curve.straight)
        ahead = {curve.at(end), unit(curve.along) * (sign * FAR), {}, 0, 1, true};
    else if (up)
        ahead.from = curve.to, ahead.to = curve.from + full_turn;
    else
        ahead.from = curve.to - full_turn, ahead.to = curve.from;
    std::optional<Stop> next;
    for (const auto &stop : stops(sketch, entity, ahead)) {
        const double by = curve.straight ? stop.t * FAR / length(curve.along) : (stop.t - end) * sign;
        const bool around = !curve.straight && by >= full_turn - (curve.to - curve.from) - slack;
        if (by > slack && !around && (!next || by < (next->t - end) * sign))
            next = Stop{end + by * sign, stop.entity};
    }
    if (!next)
        return Refused{"Nothing lies ahead of this end"};
    const auto spot = up ? Spot::end : Spot::start;
    Edited out{sketch, {entity.id}};
    set_end(entity_of(out.sketch, entity.id), curve, spot, next->t);
    if (auto &n = entity_of(out.sketch, entity.id).numbers; entity.kind == Kind::arc && n[3] < -full_turn)
        n[3] += full_turn, n[4] += full_turn;
    if (!settle(out, {entity.id}))
        return Refused{"The rules of this sketch don't allow this to be longer"};
    hold_at(out, {entity.id, spot}, next->entity);
    return out;
}

} // namespace sketch
