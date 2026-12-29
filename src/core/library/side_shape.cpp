#include "core/library/side_shape.h"

#include "core/attach/attachment.h"
#include "core/drawing/lines.h"
#include "core/kernel/hidden_lines.h"
#include "core/kernel/kernel.h"
#include "core/library/build.h"
#include "core/library/outline.h"
#include "core/library/part.h"
#include "core/model.h"
#include "core/refusal.h"
#include "core/sketch/curves.h"
#include "core/sketch/regions.h"
#include "core/sketch/shape_rules.h"
#include "core/sketch/sketch.h"
#include "core/sketch/solver.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace library {
namespace {

using core::Refusal;
using sketch::Kind;
using sketch::Spot;
using sketch::Vec;

/** Geometry of a sketch of the part and the edge that it made are the same within this, in mm. */
constexpr double SAME = 1e-4;
/** A point nearer than this to the middle is in the middle, in mm. */
constexpr double IN_THE_MIDDLE = 1e-6;

/** How a plane is seen square on: turned, and perhaps from behind. */
struct Seen {
    Vec origin, x, y;
    bool mirrored() const { return sketch::cross(x, y) < 0; }
    Vec operator()(double at_x, double at_y) const { return origin + x * at_x + y * at_y; }
};

/** How a side sees a plane; nothing when it is not square to the look. */
std::optional<Seen> seen(const kernel::Plane &plane, const kernel::Look &look) {
    const auto &o = plane.origin, &x = plane.x_axis, &n = plane.normal;
    const kernel::Vec3 y{n.y * x.z - n.z * x.y, n.z * x.x - n.x * x.z, n.x * x.y - n.y * x.x};
    const auto at = [&](const kernel::Vec3 &point) {
        const auto on = core::drawing::seen_at(look, point);
        return Vec{on.x, on.y};
    };
    const Vec origin = at(o);
    const Seen result{.origin = origin, .x = at({o.x + x.x, o.y + x.y, o.z + x.z}) - origin, .y = at({o.x + y.x, o.y + y.y, o.z + y.z}) - origin};
    constexpr double SQUARE = 1e-9;
    if (std::abs(std::abs(sketch::cross(result.x, result.y)) - 1) > SQUARE)
        return std::nullopt;
    return result;
}

/** The numbers of an entity moved, turned and mirrored as its plane is seen. */
std::vector<double> seen(const sketch::Entity &entity, const Seen &how) {
    auto numbers = entity.numbers;
    const auto place = [&](std::size_t i) {
        const auto at = how(numbers[i], numbers[i + 1]);
        numbers[i] = at.x;
        numbers[i + 1] = at.y;
    };
    if (entity.kind != Kind::spline)
        place(0);
    if (entity.kind == Kind::line || entity.kind == Kind::ellipse)
        place(2);
    if (entity.kind == Kind::arc) {
        const double turn = std::atan2(how.x.y, how.x.x);
        if (how.mirrored())
            numbers = {numbers[0], numbers[1], numbers[2], turn - numbers[4], turn - numbers[3]};
        else
            numbers = {numbers[0], numbers[1], numbers[2], turn + numbers[3], turn + numbers[4]};
    }
    return numbers;
}

/** Whether a rule holds a shape to the axes of its sketch or to a place there, so that it may not come along (C6). */
bool holds_in_place(const sketch::Sketch &sketch, const sketch::Constraint &rule) {
    static const std::set<std::string, std::less<>> TYPES{"lock", "horizontal", "vertical", "horizontal_distance", "vertical_distance"};
    if (TYPES.contains(rule.type) || sketch::is_from_origin(sketch, rule))
        return true;
    return rule.type == "angle" && (rule.refs.size() == 1 || rule.refs.front().spot != Spot::whole || sketch.find(rule.refs.front().entity)->kind != Kind::line);
}

/** A sketch of the part as a side sees it, with its rules that do not hold it in place, as numbers. */
sketch::Sketch seen(const sketch::Sketch &sketch, const Seen &how) {
    auto result = sketch;
    result.patterns.clear();
    std::set<std::string> swapped; // arcs, which run the other way when seen from behind
    for (auto &entity : result.entities) {
        entity.numbers = seen(entity, how);
        entity.reference = false;
        entity.source.reset();
        entity.copied.reset(); // a copy in a pattern is a shape like any other here
        if (entity.kind == Kind::arc && how.mirrored())
            swapped.insert(entity.id);
    }
    std::erase_if(result.constraints, [&](const auto &rule) { return !rule.driving || holds_in_place(sketch, rule); });
    for (auto &rule : result.constraints) {
        for (auto &ref : rule.refs)
            if (swapped.contains(ref.entity) && (ref.spot == Spot::start || ref.spot == Spot::end))
                ref.spot = ref.spot == Spot::start ? Spot::end : Spot::start;
        if (rule.value && how.mirrored() && (rule.type == "angle" || (rule.type == "offset" && result.find(rule.refs.front().entity)->kind == Kind::line)))
            rule.value = -*rule.value;
        rule.label.reset();
        rule.from.reset();
        rule.position.clear();
    }
    return result;
}

double apart(const std::vector<sketch::Curve> &one, const std::vector<sketch::Curve> &other) {
    double most = 0;
    constexpr int LOOKS = 8;
    for (const auto &curve : one)
        for (int i = 0; i <= LOOKS; ++i) {
            const auto at = curve.at(curve.from + (curve.to - curve.from) * i / LOOKS);
            double least = std::numeric_limits<double>::max();
            for (const auto &curve_there : other)
                least = std::min(least, sketch::length(curve_there.at(curve_there.nearest(at)) - at));
            most = std::max(most, least);
        }
    return most;
}

/** What is put together for a shape: the strokes that no sketch of the part gave yet, and what its sketches gave. */
class Shape {
  public:
    explicit Shape(std::vector<Stroke> strokes) {
        for (auto &stroke : strokes) {
            sketch::Sketch alone;
            const auto id = add_stroke(alone, stroke);
            open_.push_back({.kind = stroke.kind, .curves = sketch::curves_of(alone, *alone.find(id)), .stroke = std::move(stroke)});
        }
    }

    /** Takes the closed chains of a sketch that are edges here, with their rules and polygons (C4). */
    void take_from(const sketch::Sketch &from) {
        std::map<std::string, std::string> ids; // of the shape by those of the sketch
        std::vector<const sketch::Entity *> chosen;
        std::set<std::string> taken;
        for (const auto &region : sketch::regions(from).list)
            for (const auto &chain : region.pieces) {
                std::vector<std::pair<const sketch::Entity *, std::size_t>> matches;
                for (const auto &piece : chain) {
                    if (taken.contains(piece.entity) || std::any_of(matches.begin(), matches.end(), [&](const auto &match) { return match.first->id == piece.entity; }))
                        continue;
                    const auto *entity = from.find(piece.entity);
                    const auto edge = edge_like(from, *entity);
                    if (!edge) {
                        matches.clear();
                        break;
                    }
                    matches.emplace_back(entity, *edge);
                }
                for (const auto &[entity, edge] : matches) {
                    open_[edge].taken = true;
                    taken.insert(entity->id);
                    chosen.push_back(entity);
                }
            }
        if (chosen.empty())
            return;
        // Help lines and points come along when a rule ties them to what was taken, and so on from there.
        for (std::size_t i = 0; i < chosen.size(); ++i) {
            for (const auto &id : chosen[i]->through)
                take_help(from, id, taken, chosen);
            for (const auto &rule : from.constraints)
                if (std::any_of(rule.refs.begin(), rule.refs.end(), [&](const auto &ref) { return ref.entity == chosen[i]->id; }))
                    for (const auto &ref : rule.refs)
                        if (const auto *other = from.find(ref.entity); other->construction || other->kind == Kind::point)
                            take_help(from, ref.entity, taken, chosen);
        }
        for (const auto *entity : chosen)
            ids[entity->id] = sketch::new_entity(made_, entity->kind);
        for (const auto *entity : chosen) {
            auto copy = *entity;
            copy.id = ids[entity->id];
            for (auto &point : copy.through)
                point = ids[point];
            made_.entities.push_back(std::move(copy));
        }
        for (const auto &rule : from.constraints) {
            if (!std::all_of(rule.refs.begin(), rule.refs.end(), [&](const auto &ref) { return ids.contains(ref.entity); }))
                continue;
            auto copy = rule;
            copy.id = sketch::new_rule(made_);
            for (auto &ref : copy.refs)
                ref.entity = ids[ref.entity];
            made_.constraints.push_back(std::move(copy));
        }
        for (const auto &polygon : from.polygons) {
            if (!ids.contains(polygon.circle) || !std::all_of(polygon.sides.begin(), polygon.sides.end(), [&](const auto &side) { return ids.contains(side); }))
                continue;
            sketch::Polygon copy{.circle = ids[polygon.circle], .sides = {}};
            for (const auto &side : polygon.sides)
                copy.sides.push_back(ids[side]);
            made_.polygons.push_back(std::move(copy));
        }
    }

    /** All of it, the strokes that no sketch gave as they are. */
    sketch::Sketch drawn() const {
        auto result = made_;
        for (const auto &edge : open_)
            if (!edge.taken)
                add_stroke(result, edge.stroke);
        return result;
    }

  private:
    struct Edge {
        Kind kind;
        std::vector<sketch::Curve> curves;
        Stroke stroke;
        bool taken = false;
    };

    /** The edge that an entity made, if nothing took it yet. */
    std::optional<std::size_t> edge_like(const sketch::Sketch &from, const sketch::Entity &entity) const {
        const auto curves = sketch::curves_of(from, entity);
        for (std::size_t i = 0; i < open_.size(); ++i)
            if (!open_[i].taken && open_[i].kind == entity.kind && apart(curves, open_[i].curves) <= SAME && apart(open_[i].curves, curves) <= SAME)
                return i;
        return std::nullopt;
    }

    static void take_help(const sketch::Sketch &from, const std::string &id, std::set<std::string> &taken, std::vector<const sketch::Entity *> &chosen) {
        if (taken.insert(id).second)
            chosen.push_back(from.find(id));
    }

    std::vector<Edge> open_;
    sketch::Sketch made_;
};

/** Every sketch of the part that a side sees square on, as it is seen. */
std::vector<sketch::Sketch> sketches_of(const core::Model &model, const kernel::Look &look, Vec shift) {
    std::vector<sketch::Sketch> result;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (feature->type != "sketch" || feature->suppressed)
                continue;
            auto read = sketch::from_json(feature->params);
            auto *drawn = std::get_if<sketch::Sketch>(&read);
            if (!drawn)
                continue;
            auto how = seen(core::attach::place_of(model, *feature).face.plane, look);
            if (!how)
                continue;
            how->origin = how->origin + shift;
            if (!sketch::unmet(*drawn).empty())
                if (auto solved = sketch::solve_patiently(*drawn); solved.status == sketch::Status::solved)
                    *drawn = std::move(solved.sketch);
            result.push_back(seen(*drawn, *how));
        }
    return result;
}

/** The middle of what strokes reach. */
Vec middle_of(const std::vector<Stroke> &strokes) {
    constexpr double FAR = std::numeric_limits<double>::max();
    Vec low{FAR, FAR}, high{-FAR, -FAR};
    for (const auto &stroke : strokes) {
        sketch::Sketch alone;
        const auto id = add_stroke(alone, stroke);
        for (const auto &curve : sketch::curves_of(alone, *alone.find(id))) {
            std::vector<double> places{curve.from, curve.to};
            if (curve.round())
                for (const double turn : {std::atan2(curve.across.x, curve.along.x), std::atan2(curve.across.y, curve.along.y)}) // where it is widest and highest
                    for (int half = -4; half <= 4; ++half)
                        if (const double t = turn + half * std::numbers::pi; t > curve.from && t < curve.to)
                            places.push_back(t);
            if (curve.cubic) {
                constexpr int LOOKS = 64;
                for (int i = 1; i < LOOKS; ++i)
                    places.push_back(static_cast<double>(i) / LOOKS);
            }
            for (const double t : places) {
                const auto at = curve.at(t);
                low = {std::min(low.x, at.x), std::min(low.y, at.y)};
                high = {std::max(high.x, at.x), std::max(high.y, at.y)};
            }
        }
    }
    return (low + high) * 0.5;
}

/** Everything moved by the same way. */
void move(sketch::Sketch &sketch, Vec by) {
    const Seen moved{.origin = by, .x = {1, 0}, .y = {0, 1}};
    for (auto &entity : sketch.entities)
        entity.numbers = seen(entity, moved);
}

void move(std::vector<Stroke> &strokes, Vec by) {
    const Seen moved{.origin = by, .x = {1, 0}, .y = {0, 1}};
    for (auto &stroke : strokes) {
        stroke.numbers = seen(sketch::Entity{.id = {}, .kind = stroke.kind, .numbers = stroke.numbers}, moved);
        for (auto &point : stroke.through)
            point = point + by;
    }
}

/** A point of the sketch at 0,0 (C8): the centre of a circle or an arc there, or a point; a new one when there is none. */
sketch::Ref point_in_the_middle(sketch::Sketch &sketch) {
    std::set<std::string> bent;
    for (const auto &entity : sketch.entities)
        bent.insert(entity.through.begin(), entity.through.end());
    for (const auto &entity : sketch.entities) {
        const bool round = entity.kind == Kind::circle || entity.kind == Kind::arc;
        if ((round || (entity.kind == Kind::point && !bent.contains(entity.id))) && std::hypot(entity.numbers[0], entity.numbers[1]) <= IN_THE_MIDDLE)
            return {entity.id, round ? Spot::center : Spot::whole};
    }
    auto id = sketch::new_entity(sketch, Kind::point);
    sketch.entities.push_back({.id = id, .kind = Kind::point, .numbers = {0, 0}, .construction = true});
    return {std::move(id), Spot::whole};
}

/** A drawn shape with rules that leave only its place free, its middle at 0,0 exactly. */
std::optional<SideShape> held(sketch::Sketch drawn) {
    const auto middle = point_in_the_middle(drawn);
    auto result = sketch::held_shape(drawn, middle);
    if (!result)
        return std::nullopt;
    const auto at = sketch::position(result->sketch, middle);
    move(result->sketch, sketch::vec(*at) * -1);
    return SideShape{.sketch = std::move(result->sketch), .middle = middle, .held_as_one = result->as_one};
}

} // namespace

const char *name_of(Side side) {
    constexpr std::array NAMES{"top", "front", "side"};
    return NAMES.at(static_cast<std::size_t>(side));
}

std::optional<Side> side_named(std::string_view name) {
    for (const auto side : {Side::top, Side::front, Side::side})
        if (name == name_of(side))
            return side;
    return std::nullopt;
}

std::variant<SidePart, Refusal> side_part(const Part &part, std::string_view size, const Settings &settings) {
    auto model = model_of(part, size, settings);
    if (auto *refusal = std::get_if<Refusal>(&model))
        return std::move(*refusal);
    auto shape = build(part, size, settings);
    if (auto *refusal = std::get_if<Refusal>(&shape))
        return std::move(*refusal);
    return SidePart{.model = std::get<core::Model>(std::move(model)),
                    .shape = std::get<kernel::Shape>(std::move(shape)),
                    .name = part.name + (size.empty() ? "" : " " + std::string(size)),
                    .turned = part.seen_from_below};
}

std::variant<SideShape, Refusal> shape_from(const SidePart &part, Side side, bool inner_edges) {
    const char *view = side == Side::front ? "front" : side == Side::side ? "right" : part.turned ? "bottom" : "top";
    const auto look = *core::drawing::look_of(view);
    const auto edges = kernel::hidden_lines({part.shape}, look, true);
    if (!edges)
        return Refusal{part.name + ": " + edges.failure().reason};
    auto strokes = strokes_of(edges->edges);
    if (!strokes)
        return Refusal{part.name + " has no closed outline from this side."};
    const Vec shift = side == Side::top ? Vec{} : middle_of(strokes->outer) * -1;
    auto all = std::move(strokes->outer);
    if (inner_edges)
        all.insert(all.end(), strokes->inner.begin(), strokes->inner.end());
    move(all, shift);

    Shape shape(all);
    const auto plain = shape.drawn();
    for (const auto &drawn : sketches_of(part.model, look, shift))
        shape.take_from(drawn);
    if (auto made = held(shape.drawn()))
        return std::move(*made);
    if (auto made = held(plain)) // rules of the part that do not hold what is seen of it
        return std::move(*made);
    return Refusal{part.name + " has an outline from this side that no rules hold together."};
}

} // namespace library
