#include "core/sketch/shapes.h"

#include "core/sketch/dimensions.h"
#include "core/sketch/spline.h"
#include "core/sketch/suggest.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

constexpr double PI = std::numbers::pi;
/** Nothing is shorter, narrower or rounder than this, in mm. */
constexpr double LEAST = 1e-6;

/** The reason that a shape cannot be drawn. */
struct Cannot {
    std::string why;
};

Ref whole(const std::string &id) { return {id, Spot::whole}; }
Ref start_of(const std::string &id) { return {id, Spot::start}; }
Ref end_of(const std::string &id) { return {id, Spot::end}; }
Ref centre_of(const std::string &id) { return {id, Spot::center}; }

double angle_of(Vec way) { return std::atan2(way.y, way.x); }

/** An arc entity's numbers: counter-clockwise from one way to the other. */
std::vector<double> arc_numbers(Vec middle, double radius, Vec from, Vec to) {
    const double first = angle_of(from);
    double last = angle_of(to);
    while (last <= first)
        last += 2 * PI;
    return {middle.x, middle.y, radius, first, last};
}

/** A shape while it is being made. */
class Draft {
  public:
    Draft(const Sketch &sketch, const Request &request) : asked_(request), points_(request.points) {
        drawn_.sketch = sketch;
    }

    Drawn make() {
        if (asked_.from)
            points_[0] = vec(*position(drawn_.sketch, *asked_.from));
        if (asked_.automatic)
            snap();
        static const std::map<std::string, void (Draft::*)()> shapes{{"line", &Draft::line},
                                                                     {"arc", &Draft::arc},
                                                                     {"centred_arc", &Draft::centred_arc},
                                                                     {"tangent_arc", &Draft::tangent_arc},
                                                                     {"circle", &Draft::circle},
                                                                     {"rectangle", &Draft::rectangle},
                                                                     {"centred_rectangle", &Draft::centred_rectangle},
                                                                     {"slot", &Draft::slot},
                                                                     {"polygon", &Draft::polygon},
                                                                     {"ellipse", &Draft::ellipse},
                                                                     {"spline", &Draft::spline}};
        (this->*shapes.at(asked_.shape))();
        join();
        drop_unused();
        return std::move(drawn_);
    }

  private:
    /** A typed size, which has to be above 0. */
    std::optional<double> typed(std::size_t i) const {
        return i < asked_.values.size() ? asked_.values[i] : std::nullopt;
    }
    bool any_typed() const {
        return std::any_of(asked_.values.begin(), asked_.values.end(), [](const auto &value) { return value; });
    }
    static void need(bool holds, const char *why) {
        if (!holds)
            throw Cannot{why};
    }

    std::string entity(Kind kind, std::vector<double> numbers, bool construction = false) {
        auto id = new_entity(drawn_.sketch, kind);
        drawn_.sketch.entities.push_back({id, kind, std::move(numbers), construction});
        drawn_.entities.push_back(id);
        return id;
    }
    std::string segment(Vec a, Vec b, bool construction = false) {
        return entity(Kind::line, {a.x, a.y, b.x, b.y}, construction);
    }
    void rule(const char *type, std::vector<Ref> refs, std::optional<double> value = {}) {
        drawn_.sketch.constraints.push_back({new_rule(drawn_.sketch), type, std::move(refs), value, {}, true});
    }
    /** The size, and the dimension for it when it was typed. */
    void size(std::size_t i, double measured, const char *type, Ref of) {
        drawn_.sizes.push_back(measured);
        if (typed(i))
            rule(type, {std::move(of)}, measured);
        drawn_.dimensions.push_back(typed(i) ? drawn_.sketch.constraints.back().id : std::string());
    }

    /** Puts the points on what is near them. A size that was typed says more than what is near the last point. */
    void snap() {
        targets_.resize(points_.size());
        for (std::size_t i = asked_.from ? 1 : 0; i < points_.size(); ++i) {
            if (i > 0 && any_typed())
                break;
            const bool side = (asked_.shape == "slot" || asked_.shape == "ellipse") && i == 2;
            if (side || (asked_.shape == "ellipse" && i == 1))
                continue; // no point of the shape is there
            targets_[i] = target(drawn_.sketch, points_[i], asked_.reach);
            catch_outline(i);
            if (targets_[i])
                points_[i] = targets_[i]->at;
        }
    }

    /** How good a place is: a point before the middle of a line before any place on a curve; the origin is a point too. */
    static int rank(const Target &target) { return target.rule == "on" ? 2 : target.rule == "midpoint" ? 1 : 0; }

    /** Puts a point on the face that the sketch lies on when that is a better place than what is drawn has there. */
    void catch_outline(std::size_t i) {
        if (asked_.outline.empty())
            return;
        Sketch face;
        face.entities = asked_.outline;
        auto to = target(face, points_[i], asked_.reach);
        if (!to || to->rule == "lock" || (targets_[i] && rank(*targets_[i]) <= rank(*to)))
            return;
        const auto &edge = *face.find(to->ref.entity);
        auto &entities = drawn_.sketch.entities;
        const auto there = std::find_if(entities.begin(), entities.end(), [&](const Entity &one) { return one.source && one.source->same(*edge.source); });
        if (there != entities.end()) {
            to->ref.entity = there->id;
        } else {
            to->ref.entity = new_entity(drawn_.sketch, edge.kind);
            entities.push_back(edge);
            entities.back().id = to->ref.entity;
            caught_.push_back(to->ref.entity);
        }
        targets_[i] = std::move(to);
    }

    /** Takes the edges of the face away again that no rule needs. */
    void drop_unused() {
        for (const auto &id : caught_) {
            const auto names = [&](const Constraint &rule) {
                return std::any_of(rule.refs.begin(), rule.refs.end(), [&](const Ref &ref) { return ref.entity == id; });
            };
            if (std::none_of(drawn_.sketch.constraints.begin(), drawn_.sketch.constraints.end(), names))
                std::erase_if(drawn_.sketch.entities, [&](const Entity &one) { return one.id == id; });
        }
    }

    /** What stands for the point of the request with this number. */
    void stands(std::size_t i, Ref ref) { stands_.emplace_back(i, std::move(ref)); }

    /** Joins the shape to what is there, and adds the rules that are meant. */
    void join() {
        double across = 0;
        for (const auto &id : drawn_.entities)
            if (const auto &made = *drawn_.sketch.find(id); made.kind != Kind::point) {
                for (const auto &curve : curves_of(drawn_.sketch, made))
                    across = std::max({across, length(curve.along), length(curve.across)});
            }
        Suggest suggest(drawn_, stands_.front().second, across, asked_.reach);
        if (asked_.from) {
            rule("coincident", {*asked_.from, stands_.front().second});
            drawn_.rules.push_back({drawn_.sketch.constraints.back(), points_[0]});
        }
        if (smooth_ && asked_.automatic) {
            rule("tangent", {whole(asked_.from->entity), whole(drawn_.entities.back())});
            drawn_.rules.push_back({drawn_.sketch.constraints.back(), points_[0]});
        }
        need(suggest.settle(), "This doesn't fit the rules of what it is joined to");
        if (!asked_.automatic)
            return;
        for (const auto &[i, ref] : stands_) {
            const auto &to = targets_[i];
            if (!to)
                continue;
            if (to->rule == "lock")
                suggest.keep(ref, to->at);
            else if (ref.spot == Spot::whole && drawn_.sketch.find(ref.entity)->kind != Kind::point) {
                if (to->rule == "coincident") // an existing point on the new curve
                    suggest.add("on", {to->ref, ref}, to->at);
            } else
                suggest.add(to->rule, {ref, to->ref}, to->at);
        }
        for (const auto &id : straight_)
            suggest.straighten(id);
        if (arc_start_)
            suggest.smooth(arc_start_->entity, *arc_start_);
        if (drawn_.sketch.find(drawn_.entities.back())->kind == Kind::spline)
            suggest.smooth_spline(drawn_.entities.back());
    }

    void line() {
        auto way = points_[1] - points_[0];
        const double long_ = typed(0).value_or(length(way));
        need(long_ > LEAST, "A line needs a length");
        if (typed(0))
            way = unit(way) * long_;
        const auto id = segment(points_[0], points_[0] + way);
        stands(0, start_of(id));
        stands(1, end_of(id));
        drawn_.end = end_of(id);
        straight_ = {id};
        size(0, long_, "length", whole(id));
    }

    /** Adds an arc from a to b, which the entity runs through the other way round when it is clockwise. */
    std::string arc_between(Vec middle, double radius, Vec a, Vec b, bool clockwise) {
        const auto id = clockwise ? entity(Kind::arc, arc_numbers(middle, radius, b - middle, a - middle))
                                  : entity(Kind::arc, arc_numbers(middle, radius, a - middle, b - middle));
        arc_start_ = clockwise ? end_of(id) : start_of(id);
        drawn_.end = far_end(id);
        size(0, radius, "radius", whole(id));
        return id;
    }
    Ref far_end(const std::string &arc) const { return arc_start_->spot == Spot::start ? end_of(arc) : start_of(arc); }

    void arc() {
        const auto a = points_[0], b = points_[1], c = points_[2];
        const double twice = cross(b - a, c - a);
        // The height of the middle point above the chord, which a straight arc does not have.
        need(length(c - a) > LEAST && std::abs(twice) > LEAST * length(c - a) && length(b - c) > LEAST &&
                 length(b - a) > LEAST,
             "An arc needs three points that aren't in one line");
        const auto u = b - a, v = c - a;
        auto middle = a + left(u * dot(v, v) - v * dot(u, u)) * (1 / (2 * twice));
        double radius = length(a - middle);
        if (typed(0)) {
            const auto chord = (a + c) * 0.5;
            need(*typed(0) >= length(v) / 2, "The radius can't be less than half the distance between the ends");
            const double high = std::sqrt(std::max(0.0, *typed(0) * *typed(0) - dot(v, v) / 4));
            const auto up = left(unit(v));
            middle = chord + up * (dot(middle - chord, up) < 0 ? -high : high);
            radius = *typed(0);
        }
        const auto id = arc_between(middle, radius, a, c, twice < 0);
        stands(0, *arc_start_);
        if (!typed(0))
            stands(1, whole(id));
        stands(2, far_end(id));
    }

    void centred_arc() {
        const auto middle = points_[0];
        const double radius = typed(0).value_or(length(points_[1] - middle));
        need(radius > LEAST, "An arc needs a radius");
        const auto from = unit(points_[1] - middle), to = unit(points_[2] - middle);
        need(length(points_[2] - middle) > LEAST && length(from - to) > LEAST, "An arc needs two ends");
        const auto id = arc_between(middle, radius, middle + from * radius, middle + to * radius, asked_.clockwise);
        stands(0, centre_of(id));
        stands(1, *arc_start_);
        stands(2, far_end(id));
    }

    void tangent_arc() {
        need(asked_.from.has_value(), "This arc has to start at the end of a line or an arc");
        const auto a = points_[0], way = points_[1] - a, side = left(onward(drawn_.sketch, *asked_.from));
        const double away = dot(way, side);
        need(length(way) > LEAST && std::abs(away) > LEAST, "Drag to one side to bend the arc");
        double radius = dot(way, way) / (2 * away); // below 0 on the right
        need(std::abs(radius) < 1e7, "Drag to one side to bend the arc");
        if (typed(0))
            radius = std::copysign(*typed(0), radius);
        need(std::abs(radius) > LEAST, "An arc needs a radius");
        const auto middle = a + side * radius;
        const auto b = middle + unit(points_[1] - middle) * std::abs(radius);
        const auto id = arc_between(middle, std::abs(radius), a, b, radius < 0);
        stands(0, *arc_start_);
        stands(1, far_end(id));
        smooth_ = true;
        arc_start_.reset(); // it is tangent already
    }

    void circle() {
        const double radius = typed(0) ? *typed(0) / 2 : length(points_[1] - points_[0]);
        need(radius > LEAST, "A circle needs a radius");
        const auto id = entity(Kind::circle, {points_[0].x, points_[0].y, radius});
        stands(0, centre_of(id));
        stands(1, whole(id));
        size(0, 2 * radius, "diameter", whole(id));
    }

    /** Four lines from a corner, by a width and a height that may be below 0. */
    void box(Vec corner, double width, double height) {
        need(std::abs(width) > LEAST && std::abs(height) > LEAST, "A rectangle needs a width and a height");
        const auto a = corner, b = a + Vec{width, 0}, c = a + Vec{width, height}, d = a + Vec{0, height};
        const std::string lines[] = {segment(a, b), segment(b, c), segment(c, d), segment(d, a)};
        for (std::size_t i = 0; i < 4; ++i)
            rule("coincident", {end_of(lines[i]), start_of(lines[(i + 1) % 4])});
        for (std::size_t i = 0; i < 4; ++i)
            rule(i % 2 ? "vertical" : "horizontal", {whole(lines[i])});
    }
    /** Four lines as box(), with the sizes that were typed. */
    void sized_box(Vec corner, double width, double height) {
        box(corner, width, height);
        size(0, std::abs(width), "length", whole(drawn_.entities[0]));
        size(1, std::abs(height), "length", whole(drawn_.entities[1]));
    }
    /** A typed size on the side where the point is, or else how far the point is. */
    double towards(std::size_t i, double measured, double times = 1) const {
        return typed(i) ? std::copysign(*typed(i), measured) : times * measured;
    }

    /** The line in the sketch that lies along an edge of the face; empty when there is none. */
    std::string line_along(Vec a, Vec b) const {
        const auto way = unit(b - a);
        for (const auto &one : drawn_.sketch.entities) {
            const auto off = [&](std::size_t i) { return std::abs(cross(way, Vec{one.numbers[i], one.numbers[i + 1]} - a)); };
            if (one.kind == Kind::line && one.source && !one.source->lost && off(0) < 1e-6 && off(2) < 1e-6)
                return one.id;
        }
        return {};
    }

    /** A slot from one edge of the face to the opposite one. */
    void across() {
        need(asked_.face.x > 0 && asked_.face.y > 0, "Only a slot on a face can reach from edge to edge");
        const auto half = asked_.face * 0.5;
        const auto short_of = [&](double at, double edge) { return std::abs(std::abs(at) - edge); };
        const bool upright = short_of(points_[0].y, half.y) + short_of(points_[1].y, half.y) <= short_of(points_[0].x, half.x) + short_of(points_[1].x, half.x);
        // Seen along the slot: `a` and `b` are its long sides, and `end` is where it begins.
        const auto turned = [&](Vec v) { return upright ? v : Vec{v.y, v.x}; };
        const auto first = turned(points_[0]), last = turned(points_[1]), room = turned(half);
        const double width = towards(0, last.x - first.x), end = std::copysign(room.y, first.y);
        need(std::abs(width) > LEAST, "A slot needs a width");
        double middle = first.x + width / 2;
        const double side = middle < 0 ? -room.x : room.x;
        if (typed(1))
            middle = side + std::copysign(*typed(1), -side);
        const auto corner = turned({middle - width / 2, end}), size_ = turned({width, -2 * end});
        box(corner, size_.x, size_.y);
        const auto lines = drawn_.entities;
        stands(0, start_of(lines[0]));
        stands(1, start_of(lines[2]));
        size(0, std::abs(width), "length", whole(lines[upright ? 0 : 1]));
        drawn_.sizes.push_back(std::abs(side - middle));
        drawn_.dimensions.emplace_back();
        if (!typed(1))
            return;
        const auto a = turned({side, -room.y}), b = turned({side, room.y});
        const auto edge = line_along(a, b);
        if (edge.empty()) {
            drawn_.missing = {a, b};
            return;
        }
        drawn_.entities.push_back(add_middle(drawn_.sketch, lines[upright ? 1 : 0]));
        rule("distance", {whole(edge), start_of(drawn_.entities.back())}, drawn_.sizes[1]);
        drawn_.dimensions[1] = drawn_.sketch.constraints.back().id;
    }

    void rectangle() {
        if (asked_.across)
            return across();
        const auto way = points_[1] - points_[0];
        sized_box(points_[0], towards(0, way.x), towards(1, way.y));
        stands(0, start_of(drawn_.entities[0]));
        stands(1, start_of(drawn_.entities[2]));
    }

    void centred_rectangle() {
        const auto way = points_[1] - points_[0];
        const double width = towards(0, way.x, 2), height = towards(1, way.y, 2);
        const auto corner = points_[0] - Vec{width, height} * 0.5;
        sized_box(corner, width, height);
        const auto first = drawn_.entities[0], third = drawn_.entities[2];
        const auto middle = entity(Kind::point, {points_[0].x, points_[0].y});
        rule("symmetric", {start_of(first), start_of(third), whole(middle)});
        stands(0, whole(middle));
        stands(1, start_of(third));
    }

    void slot() {
        const auto a = points_[0];
        auto way = points_[1] - a;
        const auto u = unit(way), n = left(u);
        const double width = typed(1).value_or(2 * std::abs(dot(points_[2] - a, n)));
        need(width > LEAST, "A slot needs a width");
        const double long_ = typed(0).value_or(length(way) + width);
        need(long_ >= width, "A slot can't be shorter than it is wide");
        need(long_ - width > LEAST, "A slot must be longer than it is wide; use Circle for a round hole");
        const auto b = a + u * (long_ - width), r = n * (width / 2);
        const auto right = segment(a - r, b - r);
        const auto distant = entity(Kind::arc, arc_numbers(b, width / 2, r * -1, r));
        const auto over = segment(b + r, a + r);
        const auto nearby = entity(Kind::arc, arc_numbers(a, width / 2, r, r * -1));
        const auto middle = segment(a, b, true);
        const std::string round[] = {right, distant, over, nearby};
        for (std::size_t i = 0; i < 4; ++i)
            rule("coincident", {end_of(round[i]), start_of(round[(i + 1) % 4])});
        for (std::size_t i = 0; i < 4; ++i)
            rule("tangent", {whole(round[i]), whole(round[(i + 1) % 4])});
        rule("parallel", {whole(right), whole(over)});
        rule("coincident", {start_of(middle), centre_of(nearby)});
        rule("coincident", {end_of(middle), centre_of(distant)});
        rule("overall_length", {whole(nearby), whole(distant)}, long_);
        drawn_.dimensions.push_back(drawn_.sketch.constraints.back().id);
        rule("diameter", {whole(nearby)}, width);
        drawn_.dimensions.push_back(drawn_.sketch.constraints.back().id);
        drawn_.sizes = {long_, width};
        stands(0, centre_of(nearby));
        stands(1, centre_of(distant));
        straight_ = {middle};
    }

    void polygon() {
        need(asked_.sides >= 3 && asked_.sides <= 64 && asked_.sides == std::floor(asked_.sides),
             "A polygon needs 3 to 64 sides");
        const auto middle = points_[0], way = points_[1] - middle;
        const double radius = typed(0) ? *typed(0) / 2 : length(way);
        need(radius > LEAST, "A polygon needs a size");
        const int sides = static_cast<int>(asked_.sides);
        const double first = angle_of(way);
        const auto corner = [&](int i) {
            const double angle = first + 2 * PI * (i % sides) / sides;
            return middle + Vec{std::cos(angle), std::sin(angle)} * radius;
        };
        const auto circle = entity(Kind::circle, {middle.x, middle.y, radius}, true);
        std::vector<std::string> lines;
        for (int i = 0; i < sides; ++i)
            lines.push_back(segment(corner(i), corner(i + 1)));
        for (std::size_t i = 0; i < lines.size(); ++i)
            rule("coincident", {end_of(lines[i]), start_of(lines[(i + 1) % lines.size()])});
        for (const auto &line : lines)
            rule("on", {start_of(line), whole(circle)});
        for (std::size_t i = 1; i < lines.size(); ++i)
            rule("equal", {whole(lines[0]), whole(lines[i])});
        stands(0, centre_of(circle));
        stands(1, start_of(lines[0]));
        size(0, 2 * radius, "diameter", whole(circle));
        drawn_.sketch.polygons.push_back({circle, lines}); // keeps its sides (R-SKT-052 C1)
    }

    void ellipse() {
        const auto middle = points_[0], way = points_[1] - middle;
        auto u = unit(way);
        const double first = typed(0).value_or(2 * length(way));
        const double second = typed(1).value_or(2 * std::abs(dot(points_[2] - middle, left(u))));
        need(first > LEAST && second > LEAST, "An ellipse needs two axes");
        need(std::abs(first - second) > LEAST, "Both axes are equal; use Circle for this");
        const bool turned = second > first;
        if (turned)
            u = left(u);
        const double a = std::max(first, second) / 2, b = std::min(first, second) / 2;
        const auto focus = middle + u * std::sqrt(a * a - b * b);
        const auto id = entity(Kind::ellipse, {middle.x, middle.y, focus.x, focus.y, b});
        stands(0, centre_of(id));
        size(0, first, turned ? "minor_diameter" : "major_diameter", whole(id));
        size(1, second, turned ? "major_diameter" : "minor_diameter", whole(id));
    }

    /** The points are entities; the last one is the first again when it is put there, which closes the spline. */
    void spline() {
        const bool closed = points_.size() > 3 && length(asked_.points.back() - asked_.points.front()) <= std::max(asked_.reach, LEAST);
        const std::size_t count = points_.size() - (closed ? 1 : 0);
        std::vector<std::string> through;
        for (std::size_t i = 0; i < count; ++i) {
            need(i == 0 || length(points_[i] - points_[i - 1]) > LEAST, "Two points of a spline are in the same place");
            through.push_back(entity(Kind::point, {points_[i].x, points_[i].y}));
            stands(i, whole(through.back()));
        }
        need(!closed || length(points_[count - 1] - points_[0]) > LEAST, "Two points of a spline are in the same place");
        if (closed)
            through.push_back(through.front());
        entity(Kind::spline, {});
        drawn_.sketch.entities.back().through = std::move(through);
    }

    const Request &asked_;
    std::vector<Vec> points_;
    std::vector<std::string> caught_; ///< The edges of the face that were added for a point.
    std::vector<std::optional<Target>> targets_;
    std::vector<std::pair<std::size_t, Ref>> stands_;
    std::vector<std::string> straight_; ///< Lines that may be meant level, upright and so on.
    std::optional<Ref> arc_start_;      ///< Where an arc begins, whichever way its entity runs.
    bool smooth_ = false;
    Drawn drawn_;
};

} // namespace

std::optional<Takes> takes(const std::string &shape) {
    static const std::map<std::string, Takes> all{
        {"line", {2, 1}},      {"arc", {3, 1}},       {"centred_arc", {3, 1}},       {"tangent_arc", {2, 1}},
        {"circle", {2, 1}},    {"rectangle", {2, 2}}, {"centred_rectangle", {2, 2}}, {"slot", {3, 2}},
        {"polygon", {2, 1}},   {"ellipse", {3, 2}},   {"spline", {2, 0}}};
    const auto found = all.find(shape);
    return found == all.end() ? std::nullopt : std::optional(found->second);
}

std::variant<Drawn, std::string> draw(const Sketch &sketch, const Request &request) {
    const auto takes_ = takes(request.shape);
    if (!takes_)
        return "There is no shape " + request.shape;
    const bool any = request.shape == "spline"; // as many points as it gets, from two
    if ((any ? request.points.size() < takes_->points : request.points.size() != takes_->points) || request.values.size() > takes_->values)
        return "The shape " + request.shape + " takes " + std::to_string(takes_->points) + " points and up to " +
               std::to_string(takes_->values) + " sizes";
    if (request.from && (!position(sketch, *request.from) || request.from->spot == Spot::center ||
                         request.from->spot == Spot::whole))
        return "There is no end " + request.from->entity + " to go on from";
    if (auto found = problem(sketch))
        return *found;
    if (request.across && request.shape != "rectangle")
        return "Only a rectangle can reach across its face";
    for (const auto &value : request.values)
        if (value && !(*value > 0))
            return "A size has to be more than 0";
    try {
        return Draft(sketch, request).make();
    } catch (const Cannot &cannot) {
        return cannot.why;
    }
}

} // namespace sketch
