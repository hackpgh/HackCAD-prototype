#include "core/sketch/dimensions.h"

#include "core/sketch/measure.h"
#include "core/sketch/outlines.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

constexpr double PI = std::numbers::pi;
/** Lines whose ways differ by less have no corner that anyone could see, in radians. */
constexpr double PARALLEL = 1e-4;

Vec start_of(const Entity &line) { return {line.numbers[0], line.numbers[1]}; }
Vec end_of(const Entity &line) { return {line.numbers[2], line.numbers[3]}; }
Vec middle_of(const Entity &round) { return {round.numbers[0], round.numbers[1]}; }
Vec along(double angle) { return {std::cos(angle), std::sin(angle)}; }
double angle_of(Vec way) { return std::atan2(way.y, way.x); }

/** An angle from 0 to a whole turn. */
double open_angle(double angle) { return angle - full_turn * std::floor(angle / full_turn); }

/** One of two opposite ways: the one that points to the right, or straight up. */
Vec upright(Vec way) { return way.x < -1e-9 || (way.x < 1e-9 && way.y < 0) ? way * -1 : way; }

/** The line of an angle, from its corner in the way in which it is counted. */
struct Side {
    Vec way;
    std::pair<double, double> drawn; ///< From where to where it is drawn, as distances from the corner.
};

Side side_of(const Entity &line, bool turned, Vec corner) {
    const auto way = unit(end_of(line) - start_of(line)) * (turned ? -1 : 1);
    const double a = dot(start_of(line) - corner, way), b = dot(end_of(line) - corner, way);
    return {way, {std::min(a, b), std::max(a, b)}};
}

/** Where two lines meet, also far from both; nothing when they are parallel. */
std::optional<Vec> corner_of(const Entity &a, const Entity &b) {
    const auto one = end_of(a) - start_of(a), other = end_of(b) - start_of(b);
    const double turn = cross(unit(one), unit(other));
    if (std::abs(turn) < PARALLEL)
        return {};
    return start_of(a) + unit(one) * (cross(start_of(b) - start_of(a), unit(other)) / turn);
}

Measure straight(Vec from, Vec to, Vec way) {
    Measure out;
    out.from = from;
    out.to = to;
    out.way = upright(unit(way));
    return out;
}

Measure round(const Entity &one, Measure::Form form) {
    Measure out;
    out.form = form;
    out.middle = middle_of(one);
    out.radius = one.numbers[2];
    if (one.kind == Kind::arc) {
        out.start = one.numbers[3];
        out.sweep = open_angle(one.numbers[4] - one.numbers[3]);
    }
    return out;
}

Measure angle(const Sketch &sketch, const Constraint &rule) {
    Measure out;
    out.form = Measure::Form::angle;
    const double value = *rule.value;
    const auto &first = *sketch.find(rule.refs[0].entity);
    const auto shape = shape_of(sketch, rule.refs[0]);
    if (shape == Shape::line && rule.refs.size() == 2) {
        const auto &second = *sketch.find(rule.refs[1].entity);
        out.middle = corner_of(first, second).value_or(rule.turned & 1 ? end_of(first) : start_of(first));
        const auto one = side_of(first, (rule.turned & 1) != 0, out.middle), other = side_of(second, (rule.turned & 2) != 0, out.middle);
        out.start = angle_of(one.way);
        out.sweep = open_angle(value);
        out.sides = {one.drawn, other.drawn};
        return out;
    }
    // From the x axis.
    std::pair<double, double> drawn{0, 0};
    if (shape == Shape::point) {
        out.middle = vec(*position(sketch, rule.refs[0]));
    } else if (first.kind == Kind::ellipse) {
        out.middle = middle_of(first);
    } else {
        out.middle = rule.turned & 1 ? end_of(first) : start_of(first);
        drawn.second = length(end_of(first) - start_of(first));
    }
    const double nearest = value - full_turn * std::round(value / full_turn);
    out.start = std::min(0.0, nearest);
    out.sweep = std::abs(nearest);
    out.sides = {{0, 0}, drawn};
    if (nearest < 0)
        std::swap(out.sides[0], out.sides[1]);
    return out;
}

/** What a distance from a line, circle or arc is measured to: the place on it that is nearest to the point. */
Vec foot(const Entity &other, Vec point) {
    if (other.kind != Kind::line)
        return middle_of(other) + unit(point - middle_of(other)) * other.numbers[2];
    const auto way = unit(end_of(other) - start_of(other));
    return start_of(other) + way * dot(point - start_of(other), way);
}

/** Whether two points are one, by a rule or through several. */
bool joined(const Sketch &sketch, const Ref &a, const Ref &b) {
    const auto all = joined_with(sketch, a);
    return std::find(all.begin(), all.end(), b) != all.end();
}

/** The round-ended slot that an entity is part of: two parallel lines of one length between two arcs of one size. */
std::optional<Slot> round_slot(const Sketch &sketch, const Entity &part) {
    std::vector<const Entity *> lines, arcs;
    const auto *at = &part;
    auto spot = Spot::start;
    for (int i = 0; i < 4; ++i) {
        (at->kind == Kind::line ? lines : arcs).push_back(at);
        const auto leave = spot == Spot::start ? Spot::end : Spot::start;
        const Entity *next = nullptr;
        for (const auto &one : joined_with(sketch, {at->id, leave}))
            if (const auto *other = sketch.find(one.entity); other != at && !other->construction && (other->kind == Kind::line || other->kind == Kind::arc) && one.spot != Spot::center) {
                if (next)
                    return {};
                next = other;
                spot = one.spot;
            }
        if (!next)
            return {};
        at = next;
    }
    if (at != &part || lines.size() != 2 || arcs.size() != 2 || lines[0] == lines[1] || arcs[0] == arcs[1])
        return {};
    const double radius = arcs[0]->numbers[2], nearby = 1e-4 * radius;
    const auto way = unit(end_of(*lines[0]) - start_of(*lines[0]));
    const bool parallel = std::abs(cross(way, unit(end_of(*lines[1]) - start_of(*lines[1])))) < PARALLEL;
    const auto half = [&](const Entity &arc) { return std::abs(open_angle(arc.numbers[4] - arc.numbers[3]) - PI) < 1e-3; };
    if (!parallel || std::abs(arcs[1]->numbers[2] - radius) > nearby || !half(*arcs[0]) || !half(*arcs[1]))
        return {};
    return Slot{middle_of(*arcs[0]), middle_of(*arcs[1]), {lines[0]->id, lines[1]->id}, {Ref{arcs[0]->id, Spot::center}, Ref{arcs[1]->id, Spot::center}}};
}

/** A rectangle as a slot along one of its ways. */
Slot square_slot(const Rectangle &one, bool upright) {
    const auto *first = upright ? one.bottom : one.left, *last = upright ? one.top : one.right;
    const auto middle = [](const Entity &line) { return (start_of(line) + end_of(line)) * 0.5; };
    const auto &a = upright ? one.left->id : one.bottom->id, &b = upright ? one.right->id : one.top->id;
    return {middle(*first), middle(*last), {a, b}, {Ref{first->id}, Ref{last->id}}};
}

/** The rectangle with sharp corners that has an entity as an edge. */
std::optional<Rectangle> rectangle_of(const Sketch &sketch, const Entity &edge) {
    for (const auto &one : rectangles(sketch))
        if (!one.is_rounded() && (&edge == one.top || &edge == one.bottom || &edge == one.left || &edge == one.right))
            return one;
    return {};
}

/** The line that is the middle of a slot already; empty when none is. */
std::string middle_in(const Sketch &sketch, const Slot &slot) {
    const auto has = [&](const std::string &type, const std::vector<Ref> &refs) {
        return std::any_of(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &rule) { return rule.type == type && rule.refs == refs; });
    };
    for (const auto &line : sketch.entities) {
        if (line.kind != Kind::line)
            continue;
        const auto on = [&](Spot spot, const Ref &end) {
            return end.spot == Spot::whole ? has("midpoint", {{line.id, spot}, end}) : joined(sketch, {line.id, spot}, end);
        };
        if ((on(Spot::start, slot.ends[0]) && on(Spot::end, slot.ends[1])) || (on(Spot::start, slot.ends[1]) && on(Spot::end, slot.ends[0])))
            return line.id;
    }
    return {};
}

/** Where the pointer is beside a straight piece: which of its sizes is meant (R-SKT-028 C1). */
std::string straight_type(Vec a, Vec b, Vec at, const char *whole) {
    const double level = 1e-6 * length(b - a);
    if (std::abs(a.x - b.x) <= level || std::abs(a.y - b.y) <= level)
        return whole;
    const double aside = std::max(std::min(a.x, b.x) - at.x, at.x - std::max(a.x, b.x));
    const double above = std::max(std::min(a.y, b.y) - at.y, at.y - std::max(a.y, b.y));
    if (aside <= 0 && above <= 0)
        return whole;
    return above >= aside ? "horizontal_distance" : "vertical_distance";
}

/** Says what the picks come to: the type and the items of the rule, or the key of a hint. */
class Chooser {
  public:
    Chooser(const Sketch &sketch, const Pointing &pointing) : sketch_(sketch), pointing_(pointing) {}

    std::string type, hint;
    std::vector<Item> items;

    void choose() {
        for (const auto &pick : pointing_.picks) {
            const auto shape = shape_of(sketch_, pick.item);
            if (!shape || *shape == Shape::spline)
                return say("dimension.none");
        }
        if (pointing_.origin)
            return pointing_.picks.empty() ? say("dimension.origin") : pointing_.picks.size() == 1 ? from_origin(pointing_.picks[0]) : say("dimension.none");
        if (pointing_.picks.empty())
            return say("dimension.first");
        if (pointing_.picks.size() == 1)
            return one(pointing_.picks[0]);
        if (pointing_.picks.size() == 2)
            return two(pointing_.picks[0], pointing_.picks[1]);
        say("dimension.none");
    }

  private:
    const Entity &entity(const Ref &ref) const { return *sketch_.find(ref.entity); }
    Shape shape(const Ref &ref) const { return *shape_of(sketch_, ref); }
    void say(const char *what) { hint = what; }
    void take(std::string what, std::vector<Item> of) {
        type = std::move(what);
        items = std::move(of);
    }

    void one(const Picked &pick) {
        const auto &it = entity(pick.item);
        if (const auto point = turned(pick))
            return pointing_.want == "station" ? take("vertical_distance", {{*point}, {{pointing_.turning, Spot::start}}}) : take("turning_diameter", {{*point}, {{pointing_.turning}}});
        switch (shape(pick.item)) {
        case Shape::point:
            return say("dimension.second");
        case Shape::line:
            if (pointing_.want == "angle")
                return take("angle", {{pick.item}});
            return take(straight_type(start_of(it), end_of(it), pointing_.at, "length"), {{pick.item}});
        case Shape::arc:
            if (pointing_.want == "arc_length")
                return take("arc_length", {{pick.item}});
            return take(pointing_.other ? "diameter" : "radius", {{pick.item}});
        case Shape::circle:
            return take(pointing_.other ? "radius" : "diameter", {{pick.item}});
        case Shape::ellipse: {
            const auto way = unit(Vec{it.numbers[2], it.numbers[3]} - middle_of(it)), away = pointing_.at - middle_of(it);
            return take(std::abs(dot(away, way)) > std::abs(cross(way, away)) ? "minor_diameter" : "major_diameter", {{pick.item}});
        }
        case Shape::spline:
            break;
        }
        say("dimension.none");
    }

    /** In a turning sketch, the point that has a diameter: the one picked, or the nearer end of a line along the centre line. */
    std::optional<Ref> turned(const Picked &pick) const {
        if (pointing_.turning.empty() || pick.item.entity == pointing_.turning)
            return {};
        if (shape(pick.item) == Shape::point)
            return pick.item;
        const auto &line = entity(pick.item), &axis = *sketch_.find(pointing_.turning);
        if (shape(pick.item) != Shape::line || std::abs(cross(unit(end_of(line) - start_of(line)), unit(end_of(axis) - start_of(axis)))) >= PARALLEL)
            return {};
        return Ref{line.id, length(pointing_.at - start_of(line)) <= length(pointing_.at - end_of(line)) ? Spot::start : Spot::end};
    }

    /** From the sketch's origin to a point, a centre or a line (R-SKT-056 C6). */
    void from_origin(const Picked &pick) {
        const auto item = meant(pick);
        Sketch with = sketch_;
        const auto refs = with_middles(with, {item});
        if (!refs)
            return say("dimension.none");
        const auto to = position(with, (*refs)[0]);
        take(to ? straight_type(vec(origin_of(sketch_)), vec(*to), pointing_.at, "distance") : "distance", {item});
    }

    /** What a pick means beside another one, or beside the origin: the centre of something round, or the centre line of a slot. */
    Item meant(const Picked &pick, const std::optional<Picked> &beside = {}) const {
        const auto is = shape(pick.item);
        if (is == Shape::point)
            return {pick.item};
        if (!pick.edge && (is == Shape::line || is == Shape::arc))
            if (const auto slot = slot_of(sketch_, pick.item.entity, pointing_.face); slot && (!beside || (!is_part(*slot, beside->item.entity) && fits(*slot, beside->item))))
                return {{slot->sides[0]}, true};
        return is == Shape::line ? Item{pick.item} : Item{{pick.item.entity, Spot::center}};
    }
    /** Whether something is an edge of a slot, whose own sizes are between its edges. */
    static bool is_part(const Slot &slot, const std::string &entity) {
        return entity == slot.sides[0] || entity == slot.sides[1] || entity == slot.ends[0].entity || entity == slot.ends[1].entity;
    }
    /** Whether something has a distance from the centre line of a slot: not a line that runs another way. */
    bool fits(const Slot &slot, const Ref &beside) const {
        return shape(beside) != Shape::line ||
               std::abs(cross(unit(slot.to - slot.from), unit(end_of(entity(beside)) - start_of(entity(beside))))) < PARALLEL;
    }

    void two(const Picked &first, const Picked &second) {
        if (first.item == second.item)
            return one(first);
        for (const auto &[pick, other] : {std::pair{&first, &second}, std::pair{&second, &first}})
            if (!pointing_.turning.empty() && other->item == Ref{pointing_.turning} && turned(*pick))
                return one(*pick);
        auto a = meant(first, second), b = meant(second, first);
        Sketch with = sketch_;
        const auto refs = with_middles(with, {a, b});
        if (!refs)
            return say("dimension.none");
        const bool point_a = shape_of(with, (*refs)[0]) == Shape::point, point_b = shape_of(with, (*refs)[1]) == Shape::point;
        if (point_a && point_b) {
            const auto from = vec(*position(with, (*refs)[0])), to = vec(*position(with, (*refs)[1]));
            return take(straight_type(from, to, pointing_.at, "distance"), {a, b});
        }
        if (point_a != point_b)
            return take("distance", {a, b});
        const auto &one = *with.find((*refs)[0].entity), &other = *with.find((*refs)[1].entity);
        if (std::abs(cross(unit(end_of(one) - start_of(one)), unit(end_of(other) - start_of(other)))) >= PARALLEL)
            return take("angle", {a, b});
        // Between parallel lines: from the end of the second that is nearest to the pointer.
        b.ref.spot = length(pointing_.at - start_of(other)) <= length(pointing_.at - end_of(other)) ? Spot::start : Spot::end;
        take("distance", {b, a});
    }

    const Sketch &sketch_;
    const Pointing &pointing_;
};

} // namespace

Vec Measure::place(const std::array<double, 2> &label) const {
    if (form != Form::straight)
        return middle + vec(label);
    return base() + way * label[0] + left(way) * label[1];
}

std::array<double, 2> Measure::label(Vec place) const {
    const auto away = place - base();
    if (form != Form::straight)
        return {away.x, away.y};
    return {dot(away, way), dot(away, left(way))};
}

std::optional<Measure> measure_of(const Sketch &sketch, const Constraint &rule) {
    if (!rule.value || problem(sketch, rule))
        return {};
    const auto entity = [&](std::size_t i) -> const Entity & { return *sketch.find(rule.refs[i].entity); };
    const auto is_point = [&](std::size_t i) { return shape_of(sketch, rule.refs[i]) == Shape::point; };
    const auto at = [&](std::size_t i) { return vec(*position(sketch, rule.refs[i])); };
    const auto &type = rule.type;
    if (type == "angle")
        return angle(sketch, rule);
    if (type == "radius" || type == "diameter")
        return round(entity(0), type == "radius" ? Measure::Form::radius : Measure::Form::diameter);
    if (type == "arc_length")
        return round(entity(0), Measure::Form::arc);
    if (type == "overall_length") {
        const auto a = middle_of(entity(0)), b = middle_of(entity(1)), way = unit(b - a);
        return straight(a - way * entity(0).numbers[2], b + way * entity(1).numbers[2], way);
    }
    if (type == "major_diameter" || type == "minor_diameter") {
        const auto &oval = entity(0);
        const auto focus = Vec{oval.numbers[2], oval.numbers[3]} - middle_of(oval);
        const auto way = type == "major_diameter" ? unit(focus) : left(unit(focus));
        const double half = type == "major_diameter" ? std::hypot(length(focus), oval.numbers[4]) : oval.numbers[4];
        return straight(middle_of(oval) - way * half, middle_of(oval) + way * half, way);
    }
    if (type == "turning_diameter") {
        const auto ends = *span(sketch, rule);
        return straight(ends.first, ends.second, ends.second - ends.first);
    }
    if (type == "offset") {
        const auto &a = entity(0), &b = entity(1);
        if (a.kind == Kind::line) {
            const auto from = (start_of(a) + end_of(a)) * 0.5, to = foot(b, from);
            return straight(from, to, left(unit(end_of(a) - start_of(a))));
        }
        if (a.kind != Kind::circle && a.kind != Kind::arc)
            return {};
        const auto way = along(a.kind == Kind::arc ? (a.numbers[3] + a.numbers[4]) / 2 : PI / 4);
        return straight(middle_of(a) + way * a.numbers[2], middle_of(b) + way * b.numbers[2], way);
    }
    Vec from, to;
    if (rule.refs.size() == 2) {
        const bool both = is_point(0) && is_point(1);
        const std::size_t point = is_point(0) ? 0 : 1;
        to = at(both ? 1 : point);
        from = both ? at(0) : foot(entity(1 - point), to);
    } else if (is_from_origin(sketch, rule)) {
        from = vec(base_of(rule));
        to = is_point(0) ? at(0) : foot(entity(0), from);
    } else {
        from = start_of(entity(0));
        to = end_of(entity(0));
    }
    return straight(from, to, type == "horizontal_distance" ? Vec{1, 0} : type == "vertical_distance" ? Vec{0, 1} : to - from);
}

std::vector<Constraint> angles(const Sketch &sketch, const Ref &first, const Ref &second) {
    const auto &a = *sketch.find(first.entity), &b = *sketch.find(second.entity);
    const auto corner = corner_of(a, b);
    if (!corner)
        return {};
    // Each line counts from the corner to where it lies; one that crosses the other, as it was drawn.
    const auto turned = [&](const Entity &line) {
        const auto drawn = side_of(line, false, *corner).drawn;
        const double least = 1e-6 * (drawn.second - drawn.first);
        return drawn.first < -least && drawn.second <= least;
    };
    struct Way {
        const Ref *line;
        bool turned;
        double angle;
    };
    const auto way = [&](const Ref &ref, const Entity &line, bool back) { return Way{&ref, back, angle_of(side_of(line, back, *corner).way)}; };
    auto one = way(first, a, turned(a)), other = way(second, b, turned(b));
    if (open_angle(other.angle - one.angle) > PI)
        std::swap(one, other);
    const auto back = [](Way way) { return Way{way.line, !way.turned, way.angle + PI}; };
    const auto rule = [](const Way &from, const Way &to) {
        Constraint out{{}, "angle", {*from.line, *to.line}, open_angle(to.angle - from.angle), {}, true};
        out.turned = (from.turned ? 1 : 0) + (to.turned ? 2 : 0);
        return out;
    };
    return {rule(one, other), rule(other, back(one)), rule(other, one), rule(back(other), one)};
}

std::vector<Constraint> other_angles(const Sketch &sketch, const Constraint &rule) {
    std::vector<Constraint> out;
    if (rule.type != "angle" || rule.refs.size() != 2 || !rule.value || shape_of(sketch, rule.refs[0]) != Shape::line)
        return out;
    const auto same = [](double a, double b) { return std::abs(a - b) < 1e-6; };
    for (auto &one : angles(sketch, rule.refs[0], rule.refs[1]))
        if (!same(*one.value, open_angle(*rule.value)) && std::none_of(out.begin(), out.end(), [&](const Constraint &had) { return same(*had.value, *one.value); }))
            out.push_back(std::move(one));
    return out;
}

const Constraint *sized_already(const Sketch &sketch, const Constraint &rule) {
    const auto round = [](const std::string &type) { return type == "radius" || type == "diameter"; };
    const bool isAngle = rule.type == "angle";
    // What a rule is on, in an order of its own; of an angle only its lines, as each of the four is between them.
    const auto on = [&](const Constraint &one) {
        std::vector<std::pair<std::string, int>> all;
        for (const auto &ref : one.refs)
            all.emplace_back(ref.entity, isAngle ? 0 : static_cast<int>(ref.spot));
        std::sort(all.begin(), all.end());
        return all;
    };
    const auto items = on(rule);
    const auto found = std::find_if(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &one) {
        const bool isKind = one.type == rule.type || (round(one.type) && round(rule.type));
        return one.value && isKind && on(one) == items && base_of(one) == base_of(rule);
    });
    return found == sketch.constraints.end() ? nullptr : &*found;
}

std::variant<Offer, std::string> offered(const Sketch &sketch, const Pointing &pointing) {
    Chooser chosen(sketch, pointing);
    chosen.choose();
    if (!chosen.hint.empty())
        return chosen.hint;
    Offer out;
    out.sketch = sketch;
    out.items = chosen.items;
    const auto refs = with_middles(out.sketch, out.items);
    if (!refs)
        return std::string("dimension.none");
    for (std::size_t i = 0; i < out.items.size(); ++i)
        if (out.items[i].centre)
            out.middles.push_back((*refs)[i].entity);
    out.rule = {{}, chosen.type, *refs, 1.0, {}, true};
    count_from_origin(sketch, out.rule);
    if (chosen.type == "angle" && refs->size() == 2) {
        out.turns = angles(out.sketch, (*refs)[0], (*refs)[1]);
        if (out.turns.empty())
            return std::string("dimension.none");
        const auto first = *measure_of(out.sketch, out.turns[0]);
        const double at = open_angle(angle_of(pointing.at - first.middle) - first.start), least = first.sweep;
        const std::size_t under = at < least ? 0 : at < PI ? 1 : at < PI + least ? 2 : 3;
        // The places of the four are on one circle through the pointer, each in the middle of its corner.
        const double bounds[] = {0, least, PI, PI + least, full_turn}, away = length(pointing.at - first.middle);
        for (std::size_t i = 0; i < out.turns.size(); ++i) {
            const auto place = along(first.start + (bounds[i] + bounds[i + 1]) / 2) * away;
            out.turns[i].label = {place.x, place.y};
        }
        out.rule = out.turns[under];
        if (out.rule.refs[0] != (*refs)[0])
            std::swap(out.items[0], out.items[1]);
    } else if (chosen.type == "angle") {
        const auto &line = *out.sketch.find((*refs)[0].entity);
        out.rule.turned = dot(upright(end_of(line) - start_of(line)), end_of(line) - start_of(line)) < 0 ? 1 : 0;
    }
    if (problem(out.sketch, out.rule))
        return std::string("dimension.none");
    const auto value = measured(out.sketch, out.rule);
    if (!value)
        return std::string("dimension.none");
    if (chosen.type != "angle" && std::abs(*value) < 1e-6)
        return std::string("dimension.same");
    out.rule.value = value;
    out.rule.label = measure_of(out.sketch, out.rule)->label(pointing.at);
    return out;
}

std::optional<Slot> slot_of(const Sketch &sketch, const std::string &entity, Vec face) {
    const auto *part = sketch.find(entity);
    if (!part || (part->kind != Kind::line && part->kind != Kind::arc))
        return {};
    if (auto round = round_slot(sketch, *part))
        return round;
    if (part->kind != Kind::line || (face.x <= 0 && face.y <= 0))
        return {};
    const auto one = rectangle_of(sketch, *part);
    if (!one)
        return {};
    constexpr double NEAR = 1e-3;
    const auto reaches = [&](const Entity *low, const Entity *high, double size, double Vec::*along) {
        return size > 0 && std::max(start_of(*low).*along, end_of(*low).*along) <= NEAR - size / 2 &&
               std::min(start_of(*high).*along, end_of(*high).*along) >= size / 2 - NEAR;
    };
    const bool up = reaches(one->bottom, one->top, face.y, &Vec::y), across = reaches(one->left, one->right, face.x, &Vec::x);
    if (up == across) // neither, or the whole face
        return {};
    return square_slot(*one, up);
}

std::string add_middle(Sketch &sketch, const std::string &side) {
    const auto *part = sketch.find(side);
    if (!part || part->kind != Kind::line)
        return {};
    auto slot = round_slot(sketch, *part);
    if (!slot)
        if (const auto one = rectangle_of(sketch, *part))
            slot = square_slot(*one, part == one->left || part == one->right);
    if (!slot)
        return {};
    if (auto known = middle_in(sketch, *slot); !known.empty())
        return known;
    const auto id = new_entity(sketch, Kind::line);
    sketch.entities.push_back({id, Kind::line, {slot->from.x, slot->from.y, slot->to.x, slot->to.y}, true});
    for (const auto &[spot, end] : {std::pair{Spot::start, slot->ends[0]}, std::pair{Spot::end, slot->ends[1]}})
        sketch.constraints.push_back({new_rule(sketch), end.spot == Spot::whole ? "midpoint" : "coincident", {{id, spot}, end}, {}, {}, true});
    return id;
}

std::optional<std::vector<Ref>> with_middles(Sketch &sketch, const std::vector<Item> &items) {
    std::vector<Ref> refs;
    for (const auto &item : items) {
        refs.push_back(item.ref);
        if (!item.centre)
            continue;
        refs.back().entity = add_middle(sketch, item.ref.entity);
        if (refs.back().entity.empty())
            return {};
    }
    return refs;
}

} // namespace sketch
