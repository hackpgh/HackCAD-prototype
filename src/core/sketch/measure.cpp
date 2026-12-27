#include "core/sketch/measure.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>

namespace sketch {
namespace {

Vec at(const Sketch &sketch, const Ref &point) { return vec(*position(sketch, point)); }

Vec middle(const Entity &round) { return {round.numbers[0], round.numbers[1]}; }

Vec start_of(const Entity &line) { return {line.numbers[0], line.numbers[1]}; }

Vec end_of(const Entity &line) { return {line.numbers[2], line.numbers[3]}; }

/** The larger half axis of an ellipse, from its focus and its smaller one. */
double long_half(const Entity &oval) { return std::hypot(oval.numbers[4], length(Vec{oval.numbers[2], oval.numbers[3]} - middle(oval))); }

/** Between two lines it is from 0 to a whole turn; one that a file has below 0 stays there. */
bool is_open(const Sketch &sketch, const Constraint &rule) {
    return rule.refs.size() == 2 && shape_of(sketch, rule.refs[0]) == Shape::line && rule.value.value_or(0) >= 0;
}

/** An angle of a way, in the turn in which it is nearest to the one that it had. */
double nearby(double angle, double was) { return angle + full_turn * std::round((was - angle) / full_turn); }

double angle_of(const Sketch &sketch, const Constraint &rule) {
    const auto &refs = rule.refs;
    const auto turn = [](Vec way) { return std::atan2(way.y, way.x); };
    if (shape_of(sketch, refs[0]) == Shape::point)
        return turn(at(sketch, refs[1]) - at(sketch, refs[0]));
    const auto &first = *sketch.find(refs[0].entity);
    if (first.kind == Kind::ellipse)
        return turn(Vec{first.numbers[2], first.numbers[3]} - middle(first));
    const double from = turn((end_of(first) - start_of(first)) * (rule.turned & 1 ? -1 : 1));
    if (refs.size() == 1)
        return from;
    const auto &second = *sketch.find(refs[1].entity);
    return turn((end_of(second) - start_of(second)) * (rule.turned & 2 ? -1 : 1)) - from;
}

} // namespace

std::optional<std::pair<Vec, Vec>> span(const Sketch &sketch, const Constraint &rule) {
    const bool sideways = rule.type == "horizontal_distance", up = rule.type == "vertical_distance";
    if (rule.type == "turning_diameter") { // from the other side of the centre line, straight across it (R-WOOD-013 C2)
        const bool first = shape_of(sketch, rule.refs[0]) == Shape::point;
        const auto point = at(sketch, rule.refs[first ? 0 : 1]);
        const auto &axis = *sketch.find(rule.refs[first ? 1 : 0].entity);
        const auto along = unit(end_of(axis) - start_of(axis)), foot = start_of(axis) + along * dot(point - start_of(axis), along);
        return std::pair{foot + foot - point, point};
    }
    if (rule.type != "length" && rule.type != "distance" && !sideways && !up)
        return {};
    const auto &refs = rule.refs;
    const auto is_point = [&](std::size_t i) { return shape_of(sketch, refs[i]) == Shape::point; };
    std::pair<Vec, Vec> ends;
    if (refs.size() == 2 && is_point(0) && is_point(1)) {
        ends = {at(sketch, refs[0]), at(sketch, refs[1])};
    } else if (refs.size() == 2) { // a point and what it is away from
        const auto point = at(sketch, refs[is_point(0) ? 0 : 1]);
        const auto &other = *sketch.find(refs[is_point(0) ? 1 : 0].entity);
        if (other.kind == Kind::line) {
            const auto along = unit(end_of(other) - start_of(other));
            ends = {start_of(other) + along * dot(point - start_of(other), along), point};
        } else {
            ends = {middle(other) + unit(point - middle(other)) * other.numbers[2], point};
        }
    } else if (is_point(0)) {
        ends = {vec(base_of(rule)), at(sketch, refs[0])};
    } else if (rule.type == "distance") { // a line and the origin
        const auto &line = *sketch.find(refs[0].entity);
        const auto from = vec(base_of(rule)), along = unit(end_of(line) - start_of(line));
        ends = {from, start_of(line) + along * dot(from - start_of(line), along)};
    } else {
        const auto &line = *sketch.find(refs[0].entity);
        ends = {start_of(line), end_of(line)};
    }
    if (sideways)
        ends.second.y = ends.first.y;
    if (up)
        ends.second.x = ends.first.x;
    return ends;
}

std::optional<double> measured(const Sketch &sketch, const Constraint &rule) {
    if (const auto ends = span(sketch, rule)) {
        const auto way = ends->second - ends->first;
        return rule.type == "horizontal_distance" ? way.x : rule.type == "vertical_distance" ? way.y : length(way);
    }
    if (rule.type == "angle" && is_open(sketch, rule)) {
        const double angle = angle_of(sketch, rule);
        return angle - full_turn * std::floor(angle / full_turn);
    }
    if (rule.type == "angle")
        return nearby(angle_of(sketch, rule), rule.value.value_or(0));
    const auto *first = rule.refs.empty() ? nullptr : sketch.find(rule.refs[0].entity);
    if (!first)
        return {};
    if (rule.type == "radius")
        return first->numbers[2];
    if (rule.type == "diameter")
        return 2 * first->numbers[2];
    if (rule.type == "arc_length")
        return first->numbers[2] * (first->numbers[4] - first->numbers[3]);
    if (rule.type == "major_diameter")
        return 2 * long_half(*first);
    if (rule.type == "minor_diameter")
        return 2 * first->numbers[4];
    if (rule.type == "overall_length") {
        const auto &second = *sketch.find(rule.refs[1].entity);
        return length(middle(*first) - middle(second)) + first->numbers[2] + second.numbers[2];
    }
    return {};
}

void measure(Sketch &sketch) {
    for (auto &rule : sketch.constraints)
        if (!rule.driving)
            if (const auto now = measured(sketch, rule); now && std::isfinite(*now))
                rule.value = now;
}

} // namespace sketch
