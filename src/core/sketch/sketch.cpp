#include "core/sketch/sketch.h"

#include "core/naming/reference.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <initializer_list>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace sketch {

bool Source::same(const Source &other) const {
    const bool are_pieces = seen && other.seen && seen->twins > 1 && other.seen->twins > 1;
    return feature == other.feature && path == other.path && !(are_pieces && seen->neighbours != other.seen->neighbours);
}

std::size_t size_of(Kind kind) {
    switch (kind) {
    case Kind::point:
        return 2;
    case Kind::line:
        return 4;
    case Kind::circle:
        return 3;
    case Kind::arc:
    case Kind::ellipse:
        return 5;
    case Kind::spline:
        break;
    }
    return 0;
}

const char *name_of(Kind kind) {
    switch (kind) {
    case Kind::point:
        return "point";
    case Kind::line:
        return "line";
    case Kind::circle:
        return "circle";
    case Kind::arc:
        return "arc";
    case Kind::ellipse:
        return "ellipse";
    case Kind::spline:
        return "spline";
    }
    return "";
}

const Entity *Sketch::find(std::string_view id) const {
    const auto found = std::find_if(entities.begin(), entities.end(), [&](const Entity &e) { return e.id == id; });
    return found == entities.end() ? nullptr : &*found;
}

const Text *text_at(const Sketch &sketch, std::string_view line) {
    const auto found = std::find_if(sketch.texts.begin(), sketch.texts.end(), [&](const Text &one) { return one.line == line; });
    return found == sketch.texts.end() ? nullptr : &*found;
}

const char *name_of(Spot spot) {
    switch (spot) {
    case Spot::start:
        return "start";
    case Spot::end:
        return "end";
    case Spot::center:
        return "center";
    case Spot::whole:
        break;
    }
    return "";
}

namespace {

/** The letter of a shape in a signature: A arc, C circle, E ellipse, L line, P point, S spline. */
char letter_of(Shape shape) {
    switch (shape) {
    case Shape::point:
        return 'P';
    case Shape::line:
        return 'L';
    case Shape::circle:
        return 'C';
    case Shape::arc:
        return 'A';
    case Shape::ellipse:
        return 'E';
    case Shape::spline:
        return 'S';
    }
    return '?';
}

/** The number at the end of an ID. */
long number_of(const std::string &id) {
    const auto dash = id.rfind('-');
    return dash == std::string::npos ? 0 : std::strtol(id.c_str() + dash + 1, nullptr, 10);
}

enum class Value { none, any, positive, non_negative };

/** A constraint type: what it needs, and the letters of the shapes it takes, sorted. */
struct Type {
    std::string_view name;
    std::string_view needs;
    std::vector<std::string_view> takes;
    Value value = Value::none;
};

const std::vector<Type> &types() {
    static const std::vector<Type> all{
        {"coincident", "two points", {"PP"}},
        {"horizontal", "a line or two points", {"L", "PP"}},
        {"vertical", "a line or two points", {"L", "PP"}},
        {"parallel", "two lines", {"LL"}},
        {"perpendicular", "two lines", {"LL"}},
        {"tangent", "a line and a circle, arc or ellipse, two circles or arcs, or a spline and a line or arc", {"CL", "AL", "EL", "CC", "AC", "AA", "LS", "AS"}},
        {"equal", "two lines, or two circles or arcs", {"LL", "CC", "AC", "AA"}},
        {"symmetric", "two points and a line or a third point, or two circles, arcs or ellipses and a line", {"LPP", "PPP", "CCL", "AAL", "EEL"}},
        {"midpoint", "a point and a line", {"LP"}},
        {"concentric", "arcs or circles", {"CC", "AC", "AA"}},
        {"collinear", "two lines", {"LL"}},
        {"on", "a point and a line, circle, arc or ellipse", {"LP", "CP", "AP", "EP"}},
        {"lock", "one entity or point", {}},
        {"length", "a line", {"L"}, Value::positive},
        {"horizontal_distance", "one or two points, or a line", {"P", "PP", "L"}, Value::any},
        {"vertical_distance", "one or two points, or a line", {"P", "PP", "L"}, Value::any},
        {"distance", "one or two points, a line, or a point and a line, circle or arc", {"P", "L", "PP", "LP", "CP", "AP"}, Value::non_negative},
        {"radius", "a circle or arc", {"C", "A"}, Value::positive},
        {"diameter", "a circle or arc", {"C", "A"}, Value::positive},
        {"angle", "one or two lines, two points or an ellipse", {"LL", "L", "PP", "E"}, Value::any},
        {"arc_length", "an arc", {"A"}, Value::positive},
        {"overall_length", "two arcs", {"AA"}, Value::positive},
        {"major_diameter", "an ellipse", {"E"}, Value::positive},
        {"minor_diameter", "an ellipse", {"E"}, Value::positive},
        {"turning_diameter", "a point and the centre line of a turned part", {"LP"}, Value::positive},
        {"offset", "lines, circles or arcs, each with its copy", {}, Value::any},
    };
    return all;
}

std::optional<std::string> problem_of(const Entity &e) {
    if (e.numbers.size() != size_of(e.kind))
        return e.id + ": a " + name_of(e.kind) + " has " + std::to_string(size_of(e.kind)) + " numbers, not " +
               std::to_string(e.numbers.size());
    if (!std::all_of(e.numbers.begin(), e.numbers.end(), [](double v) { return std::isfinite(v); }))
        return e.id + ": a number is not finite";
    if ((e.kind == Kind::circle || e.kind == Kind::arc) && !(e.numbers[2] > 0))
        return e.id + ": the radius must be above 0";
    if (e.kind == Kind::arc && !(e.numbers[4] > e.numbers[3] && e.numbers[4] - e.numbers[3] < 2 * std::numbers::pi))
        return e.id + ": an arc goes counter-clockwise to an end angle above its start angle, less than a turn on";
    if (e.kind == Kind::ellipse && !(e.numbers[4] > 0))
        return e.id + ": the minor radius must be above 0";
    if (e.kind == Kind::ellipse && e.numbers[0] == e.numbers[2] && e.numbers[1] == e.numbers[3])
        return e.id + ": the focus must not be the centre";
    if (e.kind != Kind::spline && !e.through.empty())
        return e.id + ": only a spline goes through points";
    return {};
}

/** The end of a line or arc that an end of a spline is joined to. */
std::optional<Ref> joined_end(const Sketch &sketch, const Entity &spline, bool at_start, const std::string &to) {
    if (spline.through.empty())
        return {};
    const auto same = joined_with(sketch, {at_start ? spline.through.front() : spline.through.back(), Spot::whole});
    for (const auto spot : {Spot::start, Spot::end})
        if (std::find(same.begin(), same.end(), Ref{to, spot}) != same.end())
            return Ref{to, spot};
    return {};
}

/** What is wrong with the points of a spline. */
std::optional<std::string> through_problem(const Sketch &sketch, const Entity &spline) {
    const auto &points = spline.through;
    if (points.size() < 2)
        return spline.id + ": a spline needs two points";
    for (const auto &id : points)
        if (const auto *point = sketch.find(id); !point || point->kind != Kind::point)
            return spline.id + ": no point " + id;
    const bool closed = points.front() == points.back();
    if (closed && points.size() < 4)
        return spline.id + ": a closed spline needs three points";
    if (std::set<std::string_view>(points.begin(), points.end()).size() != points.size() - (closed ? 1 : 0))
        return spline.id + ": goes through a point twice";
    return {};
}

/** What is wrong with the references of an `offset`: each has to be followed by its copy, or an end by the copy's end. */
std::optional<std::string> pairs_problem(const std::vector<Ref> &refs, const std::vector<Shape> &shapes) {
    bool fits = !shapes.empty() && shapes.size() % 2 == 0, whole = false;
    for (std::size_t i = 0; fits && i < shapes.size(); i += 2) {
        const bool end = refs[i].spot == Spot::start || refs[i].spot == Spot::end;
        whole = whole || !end;
        fits = shapes[i] == shapes[i + 1] && refs[i].spot == refs[i + 1].spot &&
               (end || shapes[i] == Shape::line || shapes[i] == Shape::circle || shapes[i] == Shape::arc);
    }
    return fits && whole ? std::nullopt : std::optional<std::string>("offset: needs lines, circles or arcs, each with its copy");
}

} // namespace

std::vector<std::string_view> rule_types() {
    std::vector<std::string_view> names;
    for (const auto &type : types())
        names.push_back(type.name);
    return names;
}

std::array<double, 2> origin_of(const Sketch &sketch) { return sketch.origin.value_or(std::array{0.0, 0.0}); }

std::array<double, 2> base_of(const Constraint &rule) { return rule.from.value_or(std::array{0.0, 0.0}); }

bool is_from_origin(const Sketch &sketch, const Constraint &rule) {
    if (rule.refs.size() != 1)
        return false;
    return rule.type == "distance" || ((rule.type == "horizontal_distance" || rule.type == "vertical_distance") && shape_of(sketch, rule.refs[0]) == Shape::point);
}

void count_from_origin(const Sketch &sketch, Constraint &rule) {
    if (is_from_origin(sketch, rule))
        rule.from = sketch.origin;
}

std::string new_entity(Sketch &sketch, Kind kind) {
    for (const auto &entity : sketch.entities)
        sketch.last_entity = std::max(sketch.last_entity, number_of(entity.id));
    return std::string(name_of(kind)) + "-" + std::to_string(++sketch.last_entity);
}

std::string new_rule(Sketch &sketch) {
    for (const auto &rule : sketch.constraints)
        sketch.last_rule = std::max(sketch.last_rule, number_of(rule.id));
    return "c-" + std::to_string(++sketch.last_rule);
}

void drop_repeated_joins(Sketch &sketch, const std::function<bool(const Constraint &)> &concerned) {
    std::vector<Constraint> kept;
    for (auto &rule : sketch.constraints) {
        const bool joins = rule.type == "coincident" && rule.refs.size() == 2 && concerned(rule);
        const bool again = joins && std::any_of(kept.begin(), kept.end(), [&](const Constraint &other) {
            return other.type == "coincident" && (other.refs == rule.refs || (other.refs[0] == rule.refs[1] && other.refs[1] == rule.refs[0]));
        });
        if (!joins || (rule.refs[0] != rule.refs[1] && !again))
            kept.push_back(std::move(rule));
    }
    sketch.constraints = std::move(kept);
}

std::optional<Shape> shape_of(const Sketch &sketch, const Ref &ref) {
    const auto *e = sketch.find(ref.entity);
    if (!e)
        return {};
    switch (ref.spot) {
    case Spot::whole:
        return static_cast<Shape>(e->kind);
    case Spot::start:
    case Spot::end:
        if (e->kind == Kind::line || e->kind == Kind::arc)
            return Shape::point;
        return {};
    case Spot::center:
        if (e->kind == Kind::circle || e->kind == Kind::arc || e->kind == Kind::ellipse)
            return Shape::point;
        return {};
    }
    return {};
}

std::optional<std::array<double, 2>> position(const Sketch &sketch, const Ref &ref) {
    if (shape_of(sketch, ref) != Shape::point)
        return {};
    const auto &n = sketch.find(ref.entity)->numbers;
    if (n.size() < 2)
        return {};
    const auto kind = sketch.find(ref.entity)->kind;
    if (kind == Kind::line && ref.spot == Spot::end)
        return std::array{n[2], n[3]};
    if (kind == Kind::arc && ref.spot != Spot::center) {
        const double a = ref.spot == Spot::start ? n[3] : n[4];
        return std::array{n[0] + n[2] * std::cos(a), n[1] + n[2] * std::sin(a)};
    }
    return std::array{n[0], n[1]};
}

std::optional<std::vector<double>> lockable(const Sketch &sketch, const Ref &ref) {
    if (!shape_of(sketch, ref))
        return {};
    if (ref.spot == Spot::whole)
        return sketch.find(ref.entity)->numbers;
    const auto at = position(sketch, ref);
    if (!at)
        return {};
    return std::vector<double>{(*at)[0], (*at)[1]};
}

std::vector<Ref> joined_with(const Sketch &sketch, const Ref &point) {
    std::vector<Ref> same{point};
    for (std::size_t i = 0; i < same.size(); ++i)
        for (const auto &c : sketch.constraints)
            if (c.type == "coincident" && c.driving && c.refs.size() == 2)
                for (const std::size_t k : {0U, 1U})
                    if (c.refs[k] == same[i] && std::find(same.begin(), same.end(), c.refs[1 - k]) == same.end())
                        same.push_back(c.refs[1 - k]);
    return same;
}

std::optional<std::pair<Spot, Spot>> joint(const Sketch &sketch, const std::string &first, const std::string &second) {
    for (const auto from : {Spot::start, Spot::end}) {
        if (!shape_of(sketch, {first, from}))
            continue;
        const auto same = joined_with(sketch, {first, from});
        for (const auto to : {Spot::start, Spot::end})
            if (std::find(same.begin(), same.end(), Ref{second, to}) != same.end())
                return std::pair{from, to};
    }
    return {};
}

std::optional<Ref> tangent_end(const Sketch &sketch, const Entity &spline, bool at_start) {
    for (const auto &c : sketch.constraints)
        if (c.type == "tangent" && c.driving && c.refs.size() == 2)
            for (const std::size_t k : {0U, 1U})
                if (c.refs[k].entity == spline.id)
                    if (auto end = joined_end(sketch, spline, at_start, c.refs[1 - k].entity))
                        return end;
    return {};
}

Constraint lock(const Sketch &sketch, std::string id, const Ref &ref) {
    return {std::move(id), "lock", {ref}, {}, lockable(sketch, ref).value_or(std::vector<double>{})};
}

std::optional<std::string> problem(const Sketch &sketch, const Constraint &c) {
    const auto type = std::find_if(types().begin(), types().end(), [&](const Type &t) { return t.name == c.type; });
    if (type == types().end())
        return "unknown constraint type: " + c.type;
    std::string letters, got;
    std::vector<Shape> shapes;
    for (const auto &ref : c.refs) {
        const auto *e = sketch.find(ref.entity);
        if (!e)
            return c.type + ": no entity " + ref.entity;
        const auto shape = shape_of(sketch, ref);
        if (!shape)
            return c.type + ": a " + name_of(e->kind) + " has no " + name_of(ref.spot);
        shapes.push_back(*shape);
        letters += letter_of(*shape);
        got += std::string(got.empty() ? "" : ", ") + name_of(e->kind) +
               (ref.spot == Spot::whole ? "" : std::string(" ") + name_of(ref.spot));
    }
    std::sort(letters.begin(), letters.end());
    const bool pairs = type->name == "offset";
    if (pairs)
        if (auto found = pairs_problem(c.refs, shapes))
            return found;
    const bool fits = pairs                  ? true
                      : type->name == "lock" ? c.refs.size() == 1
                                           : std::find(type->takes.begin(), type->takes.end(), letters) != type->takes.end();
    if (!fits)
        return c.type + ": needs " + std::string(type->needs) + ", got " + (got.empty() ? "nothing" : got);
    for (std::size_t i = 0; i < c.refs.size(); ++i)
        for (std::size_t j = i + 1; j < c.refs.size(); ++j)
            if (c.refs[i] == c.refs[j] && !pairs)
                return c.type + ": names " + c.refs[i].entity + " twice";
    if (type->value == Value::none) {
        if (c.value)
            return c.type + ": takes no value";
    } else if (!c.value)
        return c.type + ": needs a value";
    else if (!std::isfinite(*c.value))
        return c.type + ": the value is not a number";
    else if (type->value == Value::positive && !(*c.value > 0))
        return c.type + ": needs a value above 0";
    else if (type->value == Value::non_negative && !(*c.value >= 0))
        return c.type + ": needs a value of 0 or more";
    if (pairs && *c.value == 0)
        return std::string("offset: needs a distance");
    if (type->name == "lock") {
        if (shapes[0] == Shape::spline)
            return std::string("lock: a spline is held by its points; lock those");
        const auto held = lockable(sketch, c.refs[0]);
        if (c.locked.size() != held->size() ||
            !std::all_of(c.locked.begin(), c.locked.end(), [](double v) { return std::isfinite(v); }))
            return "lock: needs the " + std::to_string(held->size()) + " numbers of what it holds";
    } else if (!c.locked.empty())
        return c.type + ": holds no numbers";
    if (c.turned < 0 || c.turned > 3 || (c.turned && (c.type != "angle" || shapes[0] != Shape::line || (c.turned > 1 && shapes.size() == 1))))
        return c.type + ": has no line to turn round";
    if (c.label && (!c.value || !std::isfinite((*c.label)[0]) || !std::isfinite((*c.label)[1])))
        return c.type + ": has no such label";
    if (c.from && (!std::isfinite((*c.from)[0]) || !std::isfinite((*c.from)[1]) || (c.type != "lock" && !is_from_origin(sketch, c))))
        return c.type + ": does not count from a place";
    if (c.type == "tangent" && c.driving)
        for (const std::size_t k : {0U, 1U})
            if (const auto &e = *sketch.find(c.refs[k].entity); e.kind == Kind::spline)
                if (const auto &to = c.refs[1 - k].entity; !joined_end(sketch, e, true, to) && !joined_end(sketch, e, false, to))
                    return std::string("tangent: a spline is tangent to what one of its ends is joined to");
    return {};
}

std::optional<std::string> problem(const Sketch &sketch) {
    std::set<std::string_view> ids;
    for (const auto &e : sketch.entities) {
        if (e.id.empty())
            return std::string("an entity has no ID");
        if (!ids.insert(e.id).second)
            return "two entities are called " + e.id;
        if (auto found = problem_of(e))
            return found;
        if (e.kind == Kind::spline)
            if (auto found = through_problem(sketch, e))
                return found;
    }
    std::set<std::string_view> rules;
    for (const auto &c : sketch.constraints) {
        if (c.id.empty())
            return "a " + c.type + " constraint has no ID";
        if (!rules.insert(c.id).second)
            return "two constraints are called " + c.id;
        if (auto found = problem(sketch, c))
            return found;
    }
    if (sketch.origin && (!std::isfinite((*sketch.origin)[0]) || !std::isfinite((*sketch.origin)[1])))
        return std::string("the origin: a number is not finite");
    return {};
}

} // namespace sketch
