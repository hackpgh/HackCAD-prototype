// The corner of two lines or arcs, replaced by an arc that goes on from one into the other (R-SKT-012 C5 to C7).
#include "core/sketch/edit.h"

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

constexpr double PI = std::numbers::pi;
constexpr double SAME = 2e-6; // mm: ends that a rule joins are this near

/** A line or arc with the end of it that is at the corner. */
struct Side {
    Ref corner, distant;
    Curve curve;
    double from, to; ///< The t at the corner and at the far end.

    /** The way away from the corner at t. */
    Vec away(double t) const { return unit(curve.towards(t)) * (to > from ? 1 : -1); }
    /** The curve with both ends much farther out, or all around, and `by` to its left. */
    Curve beside(double by) const {
        if (curve.straight) {
            const auto way = unit(curve.along) * 1e5;
            return {curve.middle + left(unit(curve.along)) * by - way, way * 2, {}, 0, 1, true};
        }
        const double radius = length(curve.along) - by;
        return {curve.middle, {radius, 0}, {0, radius}, 0, 2 * PI, false};
    }
};

/** An arc that fits in the corner. */
struct Fit {
    Vec middle;
    double radius;
    double at[2];  ///< Where it meets the sides, as their t.
    Vec point[2];
    bool left;     ///< Whether it turns left on the way from the first side to the second one.
    bool whole[2]; ///< Whether it needs all of a side.
};

std::optional<Fit> fit(const Side (&sides)[2], double radius) {
    std::optional<Fit> best;
    double least = INFINITY;
    for (const double a : {-radius, radius})
        for (const double b : {-radius, radius}) {
            const auto first = sides[0].beside(a), second = sides[1].beside(b);
            if ((!first.straight && !(first.along.x > 0)) || (!second.straight && !(second.along.x > 0)))
                continue;
            for (const auto &meeting : meetings(first, second)) {
                Fit now{meeting.at, radius, {}, {}, false, {}};
                double way = 0;
                bool good = true;
                for (int i = 0; i < 2; ++i) {
                    const auto &side = sides[i];
                    const auto &c = side.curve;
                    double t = c.straight ? dot(now.middle - c.middle, c.along) / dot(c.along, c.along)
                                          : c.within(std::atan2(now.middle.y - c.middle.y, now.middle.x - c.middle.x));
                    const double slack = 1e-8 / length(c.towards(t));
                    good = good && t >= c.from - slack && t <= c.to + slack && std::abs(t - side.from) > slack;
                    now.whole[i] = std::abs(t - side.to) <= 1e-6 / length(c.towards(t));
                    if (now.whole[i])
                        t = side.to;
                    now.at[i] = t;
                    now.point[i] = c.at(t);
                    way += std::abs(t - side.from) * length(c.towards(t));
                }
                const bool in = cross(now.point[0] - now.middle, sides[0].away(now.at[0]) * -1) > 0;
                const bool on = cross(now.point[1] - now.middle, sides[1].away(now.at[1])) > 0;
                now.left = in;
                if (good && in == on && way < least) {
                    least = way;
                    best = now;
                }
            }
        }
    return best;
}

/** The sides of the corner at a place, or why there is none. */
std::variant<std::vector<Side>, std::string> corner(const Sketch &sketch, Vec place, double reach) {
    std::optional<Vec> at;
    std::vector<Side> all;
    double least = std::max(reach, SAME);
    for (const auto &entity : sketch.entities)
        if (entity.kind == Kind::line || entity.kind == Kind::arc) {
            const auto c = curve_of(entity);
            const Ref start{entity.id, Spot::start}, end{entity.id, Spot::end};
            all.push_back({start, end, c, c.from, c.to});
            all.push_back({end, start, c, c.to, c.from});
            for (const double t : {c.from, c.to})
                if (const double away = length(c.at(t) - place); away <= least) {
                    least = away;
                    at = c.at(t);
                }
        }
    if (!at)
        return std::string("Point at a corner of two lines or arcs");
    std::erase_if(all, [&](const Side &side) { return length(side.curve.at(side.from) - *at) > SAME; });
    const auto drawn = [&](const Side &side) { return !sketch.find(side.corner.entity)->construction; };
    if (std::count_if(all.begin(), all.end(), drawn) >= 2)
        std::erase_if(all, [&](const Side &side) { return !drawn(side); });
    if (all.size() < 2)
        return std::string("Only one line ends here; a fillet needs a corner of two");
    if (all.size() > 2)
        return std::string("More than two lines meet here; a fillet needs a corner of two");
    for (const auto &side : all)
        if (sketch.find(side.corner.entity)->reference)
            return std::string("This corner comes from outside the sketch and can't be changed here");
    if (all[0].corner.entity == all[1].corner.entity || std::abs(cross(all[0].away(all[0].from), all[1].away(all[1].from))) <= 1e-5)
        return std::string("There is no corner here: one goes on straight into the other");
    return all;
}

/** Puts what is known about the corner and the whole of a side that is cut shorter on the corner's point. */
void move_rules(Sketch &sketch, const Side (&sides)[2], const bool (&whole)[2], const std::string &corner) {
    const Ref point{corner, Spot::whole};
    std::vector<Constraint> extra;
    for (auto &rule : sketch.constraints) {
        for (auto &ref : rule.refs)
            if (ref == sides[0].corner || ref == sides[1].corner)
                ref = point;
        for (int i = 0; i < 2; ++i) {
            const Ref line{sides[i].corner.entity, Spot::whole};
            const auto named = std::find(rule.refs.begin(), rule.refs.end(), line);
            if (whole[i] || !sides[i].curve.straight || named == rule.refs.end())
                continue;
            const bool from_corner = sides[i].corner.spot == Spot::start;
            const Ref first = from_corner ? point : sides[i].distant, second = from_corner ? sides[i].distant : point;
            if (rule.type == "length") {
                rule.type = "distance";
                rule.refs = {first, second};
            } else if ((rule.type == "horizontal_distance" || rule.type == "vertical_distance") && rule.refs.size() == 1) {
                rule.refs = {first, second};
            } else if (rule.type == "midpoint") {
                const auto middle = rule.refs[named == rule.refs.begin() ? 1 : 0];
                rule.type = "symmetric";
                rule.refs = {first, second, middle};
            } else if (rule.type == "lock") {
                auto other = rule;
                rule.refs = {first};
                rule.locked.resize(2);
                other.refs = {second};
                other.locked.erase(other.locked.begin(), other.locked.begin() + 2);
                other.id.clear();
                extra.push_back(std::move(other));
            }
        }
    }
    for (auto &rule : extra) {
        rule.id = new_rule(sketch);
        sketch.constraints.push_back(std::move(rule));
    }
    // What joined the sides joins the point with itself now, or says the same twice.
    std::vector<Constraint> kept;
    for (auto &rule : sketch.constraints) {
        const bool joins = rule.type == "coincident" && rule.refs.size() == 2 && (rule.refs[0] == point || rule.refs[1] == point);
        const bool again = joins && std::any_of(kept.begin(), kept.end(), [&](const Constraint &other) {
            return other.type == "coincident" && (other.refs == rule.refs || (other.refs[0] == rule.refs[1] && other.refs[1] == rule.refs[0]));
        });
        if (!joins || (rule.refs[0] != rule.refs[1] && !again))
            kept.push_back(std::move(rule));
    }
    sketch.constraints = std::move(kept);
}

} // namespace

Edit fillet(const Sketch &sketch, const Ask &ask) {
    if (ask.points.size() != 1 || !ask.size)
        return Refused{"A fillet needs a corner and a radius"};
    if (!(*ask.size > 0))
        return Refused{"A size has to be more than 0"};
    const auto found = corner(sketch, ask.points[0], ask.reach);
    if (const auto *why = std::get_if<std::string>(&found))
        return Refused{*why};
    const auto &both = std::get<std::vector<Side>>(found);
    const Side sides[2] = {both[0], both[1]};
    const auto fitted = fit(sides, *ask.size);
    if (!fitted) {
        const double most = largest(0, *ask.size, [&](double radius) { return radius > 0 && fit(sides, radius); });
        if (!(most > 1e-3))
            return Refused{"No fillet fits in this corner"};
        return Refused{largest_text(most), most};
    }
    Edited out{sketch};
    auto &made = out.sketch;
    const auto place = sides[0].curve.at(sides[0].from);
    const auto point = new_entity(made, Kind::point);
    made.entities.push_back({point, Kind::point, {place.x, place.y}, true});
    move_rules(made, sides, fitted->whole, point);
    std::vector<std::string> touched{point};
    Ref ends[2];
    const auto rule = [&](const char *type, std::vector<Ref> refs, std::optional<double> value = {}) {
        made.constraints.push_back({new_rule(made), type, std::move(refs), value, {}, true});
    };
    for (int i = 0; i < 2; ++i) {
        const auto &side = sides[i];
        auto &entity = *std::find_if(made.entities.begin(), made.entities.end(),
                                     [&](const Entity &one) { return one.id == side.corner.entity; });
        touched.push_back(entity.id);
        if (fitted->whole[i]) { // nothing of it is left to draw; it still carries the corner
            entity.construction = true;
            ends[i] = side.distant;
            rule("coincident", {{point, Spot::whole}, side.corner});
            continue;
        }
        ends[i] = side.corner;
        const std::size_t first = side.corner.spot == Spot::start ? 0 : 1;
        if (entity.kind == Kind::line) {
            entity.numbers[2 * first] = fitted->point[i].x;
            entity.numbers[2 * first + 1] = fitted->point[i].y;
        } else {
            entity.numbers[3 + first] = fitted->at[i];
        }
        rule("on", {{point, Spot::whole}, {entity.id, Spot::whole}});
    }
    const int begins = fitted->left ? 0 : 1; // an arc entity runs counter-clockwise
    const auto from = fitted->point[begins] - fitted->middle, to = fitted->point[1 - begins] - fitted->middle;
    const double first = std::atan2(from.y, from.x);
    double last = std::atan2(to.y, to.x);
    while (last <= first)
        last += 2 * PI;
    const auto arc = new_entity(made, Kind::arc);
    const bool construction = sketch.find(sides[0].corner.entity)->construction && sketch.find(sides[1].corner.entity)->construction;
    made.entities.push_back({arc, Kind::arc, {fitted->middle.x, fitted->middle.y, fitted->radius, first, last}, construction});
    for (int i = 0; i < 2; ++i) {
        rule("coincident", {ends[i], {arc, i == begins ? Spot::start : Spot::end}});
        rule("tangent", {{ends[i].entity, Spot::whole}, {arc, Spot::whole}});
    }
    rule("radius", {{arc, Spot::whole}}, fitted->radius);
    touched.push_back(arc);
    out.entities = touched;
    if (!settle(out, touched))
        return Refused{"The rules of this sketch don't allow a fillet here"};
    return out;
}

} // namespace sketch
