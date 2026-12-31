#include "core/assembly/placing_rules.h"

#include "core/assembly/instances.h"
#include "core/assembly/scene.h"
#include "core/assembly/shelf_parts.h"
#include "core/assembly/solver.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <numbers>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using core::Model;
using kernel::Motion;
using solver::Asks;
using solver::Equation;

/** One end of a placing in the axes of the instance that moves with it. */
struct Seat {
    std::size_t body = 0;
    Motion in_body;
    Vec3 at, way;
    bool line = false;
};

/** The way of a spot in a plane with this normal, both in the axes of its part. */
std::pair<Vec3, bool> way_in(const Spot &spot, const Vec3 &normal) {
    const auto frame = motion_of(spot.end.frame);
    const auto z = column(frame, 2);
    const auto flat = [&](const Vec3 &way) { return add(way, normal, -dot(way, normal)); };
    if (spot.end.sort == Sort::line || spot.end.sort == Sort::plane) {
        const auto way = spot.end.sort == Sort::line ? flat(z) : cross(normal, z);
        if (dot(way, way) > 0.25)
            return {unit(way), true};
    }
    const auto x = column(frame, 0);
    return {unit(flat(std::abs(dot(x, normal)) < 0.9 ? x : column(frame, 1))), false};
}

/** A placing in the axes of the bodies. */
struct Seated {
    std::vector<Seat> ends;
    Motion plane; ///< To the axes of the body of the base; no shift.
    std::size_t on = 0;

    Vec3 axis(std::size_t which) const { return kernel::turned_by(plane, which == 0 ? Vec3{1, 0, 0} : which == 1 ? Vec3{0, 1, 0} : Vec3{0, 0, 1}); }
};
std::optional<Seated> seated(const Model &model, const Placing &placing, const std::map<std::string_view, std::size_t, std::less<>> &bodies) {
    Seated result;
    const auto normal = column(motion_of(placing.plane), 2);
    for (const auto &spot : placing.ends) {
        const auto there = reached(model, placing.parent, spot.end.place);
        const auto body = bodies.find(spot.end.body());
        if (!there || body == bodies.end())
            return std::nullopt;
        const auto [way, line] = way_in(spot, kernel::turned_by(back(motion_of(spot.seat)), normal));
        result.ends.push_back({.body = body->second,
                               .in_body = there->in_body,
                               .at = kernel::applied(there->in_body, motion_of(spot.end.frame).shift),
                               .way = kernel::turned_by(there->in_body, way),
                               .line = line});
    }
    const auto &base = result.ends[placing.base()];
    result.on = base.body;
    result.plane = kernel::then(motion_of(placing.plane), base.in_body);
    result.plane.shift = {};
    return result;
}

double degrees_of(const Seated &its, const Vec3 &way) { return std::atan2(dot(way, its.axis(1)), dot(way, its.axis(0))) * 180 / std::numbers::pi; }

/** The rule of a placing. */
solver::Rule rule_of(const Placing &placing, const Seated &its) {
    solver::Rule rule;
    const auto &ends = its.ends;
    const auto right = its.axis(0), up = its.axis(1), normal = its.axis(2);
    const auto term = [&](std::size_t end, double weight) { return solver::Term{.body = ends[end].body, .at = ends[end].at, .weight = weight}; };
    const auto along = [&](const Vec3 &x, std::vector<solver::Term> terms, double value) {
        rule.equations.push_back({.asks = Asks::along, .terms = std::move(terms), .on = its.on, .x = x, .z = normal, .value = value});
    };
    const auto turned = [&](std::vector<solver::Term> terms, double value, bool lines) {
        rule.equations.push_back({.asks = Asks::turned, .terms = std::move(terms), .on = its.on, .x = right, .z = normal, .value = value, .again = lines ? 180.0 : 360.0});
    };
    const auto way = [&](std::size_t end, double weight) { return solver::Term{.body = ends[end].body, .at = ends[end].way, .weight = weight}; };
    const double value = placing.value ? placing.value->value : 0;
    switch (placing.kind) {
    case Holds::centre:
    case Holds::concentric:
        along(right, {term(0, 1), term(1, -1)}, 0);
        along(up, {term(0, 1), term(1, -1)}, 0);
        break;
    case Holds::distance:
        if (ends[1].line) {
            along(cross(ends[1].way, normal), {term(0, 1), term(1, -1)}, placing.side * value);
        } else if (ends[0].line) { // measured across the line of the part that moves, so on a plane that goes along with it
            const auto its_normal = kernel::turned_by(ends[0].in_body, kernel::turned_by(back(motion_of(placing.ends[0].seat)), column(motion_of(placing.plane), 2)));
            rule.equations.push_back({.asks = Asks::along,
                                      .terms = {term(0, 1), term(1, -1)},
                                      .on = ends[0].body,
                                      .x = cross(ends[0].way, its_normal),
                                      .z = its_normal,
                                      .value = placing.side * value});
        } else if (placing.along == "straight") {
            rule.equations.push_back({.asks = Asks::apart, .terms = {term(0, 1), term(1, -1)}, .on = its.on, .x = right, .z = normal, .value = value});
        } else {
            along(placing.along == "y" ? up : right, {term(0, 1), term(1, -1)}, placing.side * value);
        }
        break;
    case Holds::align:
        along(placing.along == "y" ? right : up, {term(0, 1), term(1, -1)}, 0);
        break;
    case Holds::angle:
        turned({way(0, 1), way(1, -1)}, value, ends[0].line && ends[1].line);
        break;
    case Holds::lock:
        along(right, {term(0, 1), term(1, -1)}, placing.u);
        along(up, {term(0, 1), term(1, -1)}, placing.v);
        turned({way(0, 1)}, placing.turn, false);
        break;
    case Holds::symmetric: {
        const auto line = ends[2].line ? ends[2].way : placing.along == "x" ? right : up;
        along(cross(line, normal), {term(0, 0.5), term(1, 0.5), term(2, -1)}, 0);
        along(line, {term(0, 1), term(1, -1)}, 0);
        turned({way(0, 1), way(1, 1)}, placing.turn + 2 * degrees_of(its, line), ends[0].line || ends[1].line);
        break;
    }
    case Holds::spacing: {
        const auto row = placing.along == "y" ? up : right, beside = placing.along == "y" ? right : up;
        const auto last = ends.size() - 1;
        for (std::size_t i = 1; i <= last; ++i) {
            if (placing.value) {
                along(row, {term(i, 1), term(i - 1, -1)}, placing.side * value);
                along(beside, {term(i, 1), term(i - 1, -1)}, 0);
            } else if (i < last) {
                const auto part = static_cast<double>(i) / static_cast<double>(last);
                along(row, {term(i, 1), term(0, part - 1), term(last, -part)}, 0);
                along(beside, {term(i, 1), term(0, part - 1), term(last, -part)}, 0);
            }
        }
        break;
    }
    }
    return rule;
}

std::map<std::string_view, std::size_t, std::less<>> numbered(const std::vector<std::string> &bodies) {
    std::map<std::string_view, std::size_t, std::less<>> all;
    for (std::size_t i = 0; i < bodies.size(); ++i)
        all.emplace(bodies[i], i);
    return all;
}

/** The turn that a body has now on the plane of a body, as a rule. */
Equation kept_turn(const solver::Assembly &there, std::size_t body, std::size_t on, const Vec3 &x, const Vec3 &z) {
    const auto way = kernel::turned_by(back(there.bodies[body]), kernel::turned_by(there.bodies[on], x));
    return {.asks = Asks::turned, .terms = {{.body = body, .at = way, .weight = 1}}, .on = on, .x = x, .z = z, .value = 0};
}

bool turns(const Placing &placing) { return placing.kind == Holds::angle || placing.kind == Holds::symmetric || placing.kind == Holds::lock; }

/** What two places differ by off a plane with a normal: mm, and how far their normals lean. */
bool other_depth(const Motion &a, const Motion &b, const Vec3 &normal) {
    constexpr double SAME = 1e-7;
    const auto lean = add(kernel::turned_by(back(a), normal), kernel::turned_by(back(b), normal), -1);
    return std::abs(dot(add(a.shift, b.shift, -1), normal)) > SAME || dot(lean, lean) > SAME * SAME;
}

} // namespace

std::shared_ptr<const Placing> find_placing(const Model &model, std::string_view id) {
    const auto found = std::ranges::find_if(model.placings, [id](const auto &one) { return one->id == id; });
    return found == model.placings.end() ? nullptr : *found;
}

void keep(Model &model, Placing placing) {
    auto kept = std::make_shared<const Placing>(std::move(placing));
    const auto found = std::ranges::find_if(model.placings, [&](const auto &one) { return one->id == kept->id; });
    if (found == model.placings.end())
        model.placings.push_back(std::move(kept));
    else
        *found = std::move(kept);
}

std::vector<std::size_t> movers(const Placing &placing) {
    if (placing.kind != Holds::spacing)
        return {0};
    std::vector<std::size_t> all;
    for (std::size_t i = 1; i < placing.ends.size() - (placing.value ? 0 : 1); ++i)
        all.push_back(i);
    return all;
}

std::optional<HeldBy> held_by(const Model &model, const std::string &parent, std::string_view body) {
    for (const auto &placing : model.placings) {
        if (placing->parent != parent || !placing->active())
            continue;
        for (const auto &spot : placing->ends)
            if (const auto its = spot.end.body() == body ? stands_in(model, parent, spot.end.place) : std::nullopt)
                return HeldBy{.placing = placing, .at = kernel::applied(*its, motion_of(spot.end.frame).shift)};
    }
    return std::nullopt;
}

bool moves(const Placing &placing, std::string_view body) {
    return std::ranges::any_of(movers(placing), [&](auto end) { return placing.ends[end].end.body() == body; });
}

std::optional<Motion> seat_now(const Model &model, const Placing &placing, const Spot &spot) {
    const auto its = stands_in(model, placing.parent, spot.end.place), base = stands_in(model, placing.parent, placing.ends[placing.base()].end.place);
    return its && base ? std::optional(kernel::then(*its, back(*base))) : std::nullopt;
}

std::optional<std::vector<OnPlane>> on_plane(const Model &model, const Placing &placing) {
    const auto plane = motion_of(placing.plane);
    const auto right = column(plane, 0), up = column(plane, 1), normal = column(plane, 2);
    std::vector<OnPlane> all;
    for (const auto &spot : placing.ends) {
        const auto seat = seat_now(model, placing, spot);
        if (!seat)
            return std::nullopt;
        const auto at = kernel::applied(*seat, motion_of(spot.end.frame).shift);
        const auto [way, line] = way_in(spot, kernel::turned_by(back(*seat), normal));
        const auto there = kernel::turned_by(*seat, way);
        const std::array<double, 2> flat{dot(there, right), dot(there, up)};
        all.push_back({.at = {dot(at, right), dot(at, up)}, .way = flat, .line = line, .turn = std::atan2(flat[1], flat[0]) * 180 / std::numbers::pi});
    }
    return all;
}

std::optional<double> measured(const Model &model, const Placing &placing) {
    const auto there = has_value(placing) ? on_plane(model, placing) : std::nullopt;
    if (!there)
        return std::nullopt;
    const auto &ends = *there;
    const auto between = [&](std::size_t a, std::size_t b) { return std::array{ends[a].at[0] - ends[b].at[0], ends[a].at[1] - ends[b].at[1]}; };
    const auto which = placing.along == "y" ? 1U : 0U;
    if (placing.kind == Holds::angle) {
        const double again = ends[0].line && ends[1].line ? 180 : 360, wanted = placing.value ? placing.value->value : 0;
        return wanted + std::remainder(ends[0].turn - ends[1].turn - wanted, again);
    }
    if (placing.kind == Holds::spacing)
        return placing.side * between(ends.size() - 1, 0)[which] / static_cast<double>(ends.size() - 1);
    const auto apart = between(0, 1);
    for (const std::size_t end : {1, 0})
        if (ends[end].line) // across the line: way x normal
            return placing.side * (apart[0] * ends[end].way[1] - apart[1] * ends[end].way[0]);
    return placing.along == "straight" ? std::hypot(apart[0], apart[1]) : placing.side * apart[which];
}

void hold_placings(const Model &model, const std::string &parent, Held &held) {
    const auto bodies = numbered(held.bodies);
    auto &there = held.assembly;
    std::vector<std::size_t> group(held.bodies.size());
    std::iota(group.begin(), group.end(), std::size_t{0});
    const auto of = [&](std::size_t body) {
        while (group[body] != body)
            body = group[body] = group[group[body]];
        return body;
    };
    bool any = false;
    for (const auto &placing : model.placings) {
        if (placing->parent != parent || !placing->active())
            continue;
        const auto its = seated(model, *placing, bodies);
        const auto of_base = [&](std::size_t end) { return end != placing->base() && its->ends[end].body == its->on; };
        if (!its || std::ranges::any_of(movers(*placing), of_base))
            continue;
        if (!std::exchange(any, true))
            for (const auto &link : there.links)
                group[of(link.moving)] = of(link.still);
        for (std::size_t i = 0; i < its->ends.size(); ++i) {
            const auto &end = its->ends[i];
            if (of(end.body) == of(its->on))
                continue;
            const auto &spot = placing->ends[i];
            const auto &in_base = its->ends[placing->base()].in_body;
            const auto seat = motion_of(spot.seat);
            auto frame = motion_of(placing->plane);
            frame.shift = kernel::applied(seat, motion_of(spot.end.frame).shift);
            frame = kernel::then(frame, in_base);
            const auto to_base = kernel::then(kernel::then(back(end.in_body), seat), in_base);
            solver::Link link{.still = its->on,
                              .moving = end.body,
                              .type = solver::Type::planar,
                              .on_still = frame,
                              .on_moving = kernel::then(frame, back(to_base)),
                              .pivot = {},
                              .ranges = {},
                              .values = {}};
            const auto now = kernel::then(kernel::then(link.on_moving, there.bodies[link.moving]), back(kernel::then(link.on_still, there.bodies[link.still])));
            link.values = solver::values_at(link, now, {});
            there.links.push_back(link);
            held.by.push_back(placing->id);
            group[of(end.body)] = of(its->on);
        }
        there.rules.push_back(rule_of(*placing, *its));
        held.placings.push_back(placing->id);
    }
}

bool hold_turns(const Model &model, const Held &held, solver::Assembly &assembly) {
    solver::Rule rule;
    for (std::size_t i = held.mates.size(); i < held.assembly.links.size(); ++i) {
        const auto &link = held.assembly.links[i];
        const auto &body = held.bodies[link.moving];
        const bool turned = std::ranges::any_of(held.placings, [&](const auto &id) {
            const auto placing = find_placing(model, id);
            return turns(*placing) && std::ranges::any_of(placing->ends, [&](const auto &spot) { return spot.end.body() == body; });
        });
        if (!turned)
            rule.equations.push_back(kept_turn(held.assembly, link.moving, link.still, column(link.on_still, 0), column(link.on_still, 2)));
    }
    if (rule.equations.empty())
        return false;
    assembly.rules.push_back(std::move(rule));
    return true;
}

void note_depths(Model &model, const std::string &parent) {
    for (auto &placing : model.placings) {
        if (placing->parent != parent || !placing->active())
            continue;
        std::optional<Placing> changed;
        const auto normal = column(motion_of(placing->plane), 2);
        for (std::size_t i = 0; i < placing->ends.size(); ++i) {
            const auto now = seat_now(model, *placing, placing->ends[i]);
            if (!now || !other_depth(*now, motion_of(placing->ends[i].seat), normal))
                continue;
            if (!changed)
                changed = *placing;
            changed->ends[i].seat = at_of(*now);
        }
        if (changed)
            placing = std::make_shared<const Placing>(std::move(*changed));
    }
}

void shift_depths(Model &model, const std::vector<std::string> &ids, const Vec3 &by) {
    const auto moved = [&](const Spot &spot) { return std::ranges::find(ids, spot.end.body()) != ids.end(); };
    for (auto &placing : model.placings) {
        const auto &base = placing->ends[placing->base()];
        const auto stands = placing->active() ? stands_in(model, placing->parent, base.end.place) : std::nullopt;
        if (!stands)
            continue;
        const auto normal = column(motion_of(placing->plane), 2);
        const double depth = dot(kernel::turned_by(back(*stands), by), normal);
        auto changed = *placing;
        bool any = false;
        for (auto &spot : changed.ends) {
            if (moved(spot) == moved(base) || std::abs(depth) < 1e-9)
                continue;
            auto seat = motion_of(spot.seat);
            seat.shift = add(seat.shift, normal, moved(spot) ? depth : -depth);
            spot.seat = at_of(seat);
            any = true;
        }
        if (any)
            placing = std::make_shared<const Placing>(std::move(changed));
    }
}

std::optional<Clash> bring(Model &model, const std::string &id) {
    const auto placing = find_placing(model, id);
    const auto there = held(model, placing->parent);
    const auto rule = std::ranges::find(there.placings, id);
    if (rule == there.placings.end())
        return std::nullopt; // it holds nothing now
    const auto &assembly = there.assembly;
    const auto base = *there.body(placing->ends[placing->base()].end.body());
    std::vector<std::size_t> moved;
    for (const auto end : movers(*placing))
        moved.push_back(*there.body(placing->ends[end].end.body()));
    const auto is_moved = [&](std::size_t body) { return std::ranges::find(moved, body) != moved.end(); };

    auto stiff = assembly; // all other parts stay as they are to each other
    for (std::size_t i = 0; i < stiff.links.size(); ++i) {
        auto &link = stiff.links[i];
        const bool geared = std::ranges::any_of(stiff.ratios, [i](const auto &ratio) { return ratio.driver.link == i || ratio.driven.link == i; });
        if (geared || is_moved(link.still) || is_moved(link.moving))
            continue;
        link.on_moving = kernel::then(back(solver::motion_at(link, link.values)), link.on_moving);
        link.type = solver::Type::fastened;
        link.ranges = {};
        link.values = {};
    }
    solver::Solved solved{.holds = false, .bodies = {}, .values = {}};
    if (!turns(*placing)) {
        auto level = stiff;
        const auto plane = motion_of(placing->plane);
        const auto &in_base = reached(model, placing->parent, placing->ends[placing->base()].end.place)->in_body;
        solver::Rule rule_of_turns;
        for (const auto body : moved)
            rule_of_turns.equations.push_back(
                kept_turn(assembly, body, base, kernel::turned_by(in_base, column(plane, 0)), kernel::turned_by(in_base, column(plane, 2))));
        level.rules.push_back(std::move(rule_of_turns));
        solved = solver::settle(level);
    }
    if (!solved.holds)
        solved = solver::settle(stiff);
    if (solved.holds)
        for (std::size_t i = 0; i < stiff.links.size(); ++i)
            if (stiff.links[i].type != assembly.links[i].type)
                solved.values[i] = assembly.links[i].values;
    if (!solved.holds)
        return solve(model, placing->parent, id);

    const auto roots = solver::roots(assembly);
    if (roots[base] != assembly.still) { // nothing holds them all, so the target is what stays
        const auto home = kernel::then(back(solved.bodies[base]), assembly.bodies[base]);
        for (std::size_t i = 0; i < roots.size(); ++i)
            if (roots[i] == roots[base])
                solved.bodies[i] = kernel::then(solved.bodies[i], home);
    }
    put(model, there, solved);
    return std::nullopt;
}

bool lock_here(const Model &model, Placing &placing) {
    const auto still = still_in(model, placing.parent);
    placing.ends.resize(1);
    if (placing.ends.front().end.body() == still)
        return false;
    Spot base;
    base.end = {.place = still, .sort = Sort::point};
    placing.ends.push_back(std::move(base));
    placing.ends.front().seat = at_of(*seat_now(model, placing, placing.ends.front()));
    const auto there = *on_plane(model, placing);
    placing.u = there[0].at[0] - there[1].at[0];
    placing.v = there[0].at[1] - there[1].at[1];
    placing.turn = there[0].turn;
    return true;
}

void settle_placings(const Model &before, Model &after) {
    if (after.placings.empty() || (before.instances == after.instances && before.placings == after.placings))
        return;
    const auto gone = [&](const Placing &placing, const Spot &spot) { return !reached(after, placing.parent, spot.end.place); };
    std::vector<std::shared_ptr<const Placing>> kept;
    for (const auto &placing : after.placings) {
        if (std::ranges::none_of(placing->ends, [&](const auto &spot) { return spot.end.state != "gone" && gone(*placing, spot); })) {
            kept.push_back(placing);
            continue;
        }
        auto changed = *placing;
        if (changed.kind == Holds::spacing) {
            // The seats are those to the first, which may be the one that is gone; the others stand where they stood.
            std::erase_if(changed.ends, [&](const auto &spot) { return gone(changed, spot); });
            if (changed.ends.size() < (changed.value ? 2U : 3U))
                continue;
            if (changed.ends.front().end.place != placing->ends.front().end.place) {
                const auto turn = seat_now(before, *placing, changed.ends.front());
                auto plane = turn ? kernel::then(motion_of(placing->plane), back(*turn)) : motion_of(placing->plane);
                plane.shift = {};
                changed.plane = at_of(plane);
            }
            for (auto &spot : changed.ends)
                spot.seat = at_of(*seat_now(after, changed, spot));
        } else if (gone(changed, changed.ends.front())) {
            continue;
        } else if (changed.kind == Holds::lock) {
            const auto turn = stands_in(before, changed.parent, changed.ends.back().end.place);
            const auto still = stands_in(after, changed.parent, still_in(after, changed.parent));
            if (!turn || !still)
                continue;
            auto plane = kernel::then(kernel::then(motion_of(changed.plane), *turn), back(*still));
            plane.shift = {};
            changed.plane = at_of(plane);
            if (!lock_here(after, changed))
                continue; // it is the one that stays still now
        } else {
            for (auto &spot : changed.ends)
                if (gone(changed, spot) && spot.end.state != "gone") {
                    spot.end.state = "gone";
                    spot.called = name_at(before, spot.end.place);
                }
        }
        kept.push_back(std::make_shared<const Placing>(std::move(changed)));
    }
    after.placings = std::move(kept);
}

// ------------------------------------------------------------------------------------------------------------- in words

std::string spot_words(const Model &model, const Spot &spot) {
    if (spot.opening && !spot.words.empty())
        return spot.words;
    const auto name = spot.called.empty() ? name_at(model, spot.end.place) : spot.called;
    return spot.words.empty() ? name : "the " + spot.words + " of " + name;
}

std::string quoted(const Model &model, const Placing &placing) { return "\"" + words(model, placing) + "\""; }

std::string words(const Model &model, const Placing &placing) {
    std::vector<std::string> names;
    for (const auto &spot : placing.ends)
        names.push_back(spot_words(model, spot));
    auto first = names.front();
    first.front() = static_cast<char>(first.starts_with("the ") ? 'T' : first.front());
    const auto &target = names.back();
    const auto length = [&](double value) { return stock::length_text(value, model.units); };
    const double value = placing.value ? placing.value->value : 0;
    switch (placing.kind) {
    case Holds::centre:
        return first + " is centred on " + target;
    case Holds::concentric:
        return first + " is concentric with " + target;
    case Holds::distance:
        return first + " is " + length(std::abs(value)) + " from " + target;
    case Holds::align:
        return first + (placing.along == "y" ? " lines up with " + target + ", one above the other" : " is level with " + target);
    case Holds::spacing: {
        std::vector<std::string> all{first};
        all.insert(all.end(), names.begin() + 1, names.end());
        return listed(all) + (placing.value ? " are " + length(value) + " apart" : " are evenly spaced");
    }
    case Holds::symmetric:
        return first + " mirrors " + names[1] + " about " + target;
    case Holds::angle:
        return first + " is turned " + stock::decimals(value) + "\xC2\xB0 to " + target;
    case Holds::lock:
        return first + " is locked where it is";
    }
    return first;
}

std::string short_words(const Model &model, const Placing &placing) {
    if (placing.kind != Holds::spacing)
        return said(placing.kind) + ": " + name_at(model, placing.ends.front().end.place);
    return said(placing.kind) + ": " + std::to_string(placing.ends.size()) + " parts";
}

} // namespace assembly
