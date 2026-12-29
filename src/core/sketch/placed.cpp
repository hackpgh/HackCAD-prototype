#include "core/sketch/placed.h"

#include "core/sketch/curves.h"
#include "core/sketch/measure.h"
#include "core/sketch/pattern.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

constexpr double SAME = 1e-6;   // mm and rad
constexpr double STAYS = 1e-4;  // mm: how far the solver may take a moved shape before the move is refused

double direction(const Rigid &move, double angle) {
    const auto way = move.turned({std::cos(angle), std::sin(angle)});
    return std::atan2(way[1], way[0]);
}

void move_numbers(Entity &entity, const Rigid &move) {
    auto &n = entity.numbers;
    const auto point = [&](std::size_t i) {
        const auto at = move({n[i], n[i + 1]});
        n[i] = at[0];
        n[i + 1] = at[1];
    };
    if (entity.kind == Kind::spline || n.size() < 2)
        return;
    point(0);
    if (entity.kind == Kind::line || entity.kind == Kind::ellipse)
        point(2);
    if (entity.kind == Kind::arc) { // it still runs counter-clockwise, so a mirror makes its end the start
        const double sweep = n[4] - n[3];
        const double start = direction(move, move.mirrors() ? n[4] : n[3]);
        n[3] = start;
        n[4] = start + sweep;
    }
}

/** The same spot after a mirror: the ends of an arc change places. */
Ref moved_ref(const Sketch &sketch, const Ref &ref, const Rigid &move) {
    const auto *entity = sketch.find(ref.entity);
    if (!move.mirrors() || !entity || entity->kind != Kind::arc || (ref.spot != Spot::start && ref.spot != Spot::end))
        return ref;
    return {ref.entity, ref.spot == Spot::start ? Spot::end : Spot::start};
}

bool is_size(const Constraint &rule) { return rule.value.has_value() && rule.type != "lock"; }

/** The rule after the move, its value measured in the moved sketch; whether its size stayed. */
bool move_value(const Sketch &before, const Sketch &after, Constraint &rule, const Rigid &move) {
    const double was = *rule.value;
    if (move.crosses() && (rule.type == "horizontal_distance" || rule.type == "vertical_distance"))
        rule.type = rule.type == "horizontal_distance" ? "vertical_distance" : "horizontal_distance";
    if (rule.type == "offset") { // a mirror puts a line's copy on its other side; a circle's stays outside
        const auto *first = rule.refs.empty() ? nullptr : before.find(rule.refs[0].entity);
        if (move.mirrors() && first && first->kind == Kind::line)
            rule.value = -was;
        return true;
    }
    const bool two_lines = rule.type == "angle" && rule.refs.size() == 2 && shape_of(before, rule.refs[0]) == Shape::line &&
                           shape_of(before, rule.refs[1]) == Shape::line;
    if (move.mirrors() && two_lines) { // from the second to the first is the same size the other way round
        std::swap(rule.refs[0], rule.refs[1]);
        rule.turned = ((rule.turned & 1) << 1) | ((rule.turned & 2) >> 1);
    }
    const auto now = measured(after, rule);
    if (!now)
        return true;
    rule.value = *now;
    const double full = rule.type == "angle" ? full_turn : std::numeric_limits<double>::infinity();
    const double off = std::abs(std::abs(*now) - std::abs(was));
    return off < SAME || std::abs(off - full) < SAME;
}

bool stays(const Sketch &moved_sketch) {
    const auto solution = solve(moved_sketch);
    if (solution.status != Status::solved)
        return false;
    for (std::size_t i = 0; i < moved_sketch.entities.size(); ++i) {
        const auto &a = moved_sketch.entities[i].numbers;
        const auto &b = solution.sketch.entities[i].numbers;
        for (std::size_t k = 0; k < a.size() && k < b.size(); ++k) {
            const bool angle = moved_sketch.entities[i].kind == Kind::arc && k >= 3;
            const double off = angle ? std::remainder(a[k] - b[k], full_turn) * a[2] : a[k] - b[k];
            if (std::abs(off) > STAYS)
                return false;
        }
    }
    return true;
}

} // namespace

std::array<double, 2> Rigid::turned(const std::array<double, 2> &way) const {
    return {xx * way[0] + xy * way[1], yx * way[0] + yy * way[1]};
}

std::array<double, 2> Rigid::operator()(const std::array<double, 2> &p) const {
    const auto way = turned(p);
    return {way[0] + shift[0], way[1] + shift[1]};
}

Rigid rigid_of(const Placement &placement) {
    Rigid turn; // a quarter turn anticlockwise, as often as asked
    for (int i = 0; i < ((placement.turns % 4) + 4) % 4; ++i)
        turn = then(turn, Rigid{0, -1, 1, 0, {0, 0}});
    const Rigid mirror{placement.mirrored ? -1 : 1, 0, 0, 1, {0, 0}};
    const Rigid to_anchor{1, 0, 0, 1, {-placement.anchor[0], -placement.anchor[1]}};
    const Rigid to_position{1, 0, 0, 1, placement.position};
    return then(then(then(to_anchor, mirror), turn), to_position);
}

Rigid inverse(const Rigid &move) {
    // The matrix turns by multiples of a quarter and mirrors, so it is orthogonal and its inverse is its transpose.
    Rigid back{move.xx, move.yx, move.xy, move.yy, {0, 0}};
    const auto shift = back.turned(move.shift);
    back.shift = {-shift[0], -shift[1]};
    return back;
}

Rigid then(const Rigid &first, const Rigid &second) {
    Rigid out{second.xx * first.xx + second.xy * first.yx, second.xx * first.xy + second.xy * first.yy,
              second.yx * first.xx + second.yy * first.yx, second.yx * first.xy + second.yy * first.yy, second(first.shift)};
    return out;
}

std::variant<Moved, std::string> moved(const Sketch &sketch, const Rigid &move) {
    Moved out{sketch, {}};
    auto &made = out.sketch;
    for (auto &entity : made.entities)
        move_numbers(entity, move);
    made.origin = move(origin_of(sketch));
    for (auto &rule : made.constraints) {
        for (auto &ref : rule.refs)
            ref = moved_ref(sketch, ref, move);
        if (rule.from || is_from_origin(sketch, rule))
            rule.from = move(base_of(rule));
        if (move.crosses() && (rule.type == "horizontal" || rule.type == "vertical"))
            rule.type = rule.type == "horizontal" ? "vertical" : "horizontal";
    }
    for (auto &rule : made.constraints) {
        if (rule.type == "lock" && !rule.refs.empty()) {
            if (const auto now = lockable(made, rule.refs[0]))
                rule.locked = *now;
        } else if (is_size(rule) && !move_value(sketch, made, rule, move)) {
            out.resized.insert(rule.id);
        }
    }
    for (auto &shape : made.corners) {
        for (auto &corner : shape.corners) {
            corner.in = moved_ref(sketch, corner.in, move);
            corner.out = moved_ref(sketch, corner.out, move);
            if (move.mirrors()) // clockwise turns anticlockwise: the line before a corner comes after it
                std::swap(corner.in, corner.out);
        }
        if (move.mirrors())
            std::reverse(shape.corners.begin(), shape.corners.end());
    }
    for (auto &pattern : made.patterns) {
        pattern.about = move(pattern.about);
        pattern.centre = moved_ref(sketch, pattern.centre, move);
        pattern.clockwise = pattern.clockwise != move.mirrors();
        for (auto *steps : {&pattern.first, &pattern.second}) {
            const double angle = steps->angle * std::numbers::pi / 180;
            const auto way = move.turned({std::cos(angle), std::sin(angle)});
            steps->angle = std::atan2(way[1], way[0]) * 180 / std::numbers::pi;
        }
    }
    lay(made); // the copies of arcs in their own words
    if (solve(sketch).status == Status::solved && !stays(made))
        return std::string{"The rules of this sketch do not allow it to be turned that way"};
    return out;
}

std::array<double, 2> outline_centre(const Sketch &sketch) {
    double low_x = std::numeric_limits<double>::infinity(), low_y = low_x, high_x = -low_x, high_y = -low_x;
    const auto take = [&](double x, double y, double r) {
        low_x = std::min(low_x, x - r);
        high_x = std::max(high_x, x + r);
        low_y = std::min(low_y, y - r);
        high_y = std::max(high_y, y + r);
    };
    for (const auto &entity : sketch.entities) {
        const auto &n = entity.numbers;
        if (entity.construction || n.size() < 2)
            continue;
        const bool round = entity.kind == Kind::circle || entity.kind == Kind::arc;
        take(n[0], n[1], round ? n[2] : 0);
        if (entity.kind == Kind::line)
            take(n[2], n[3], 0);
        if (entity.kind == Kind::ellipse) // the box around the centre and the far end of its long axis, both ways
            take(n[0], n[1], std::hypot(n[2] - n[0], n[3] - n[1]) + n[4]);
    }
    if (!(low_x <= high_x))
        return origin_of(sketch);
    return {(low_x + high_x) / 2, (low_y + high_y) / 2};
}

} // namespace sketch
