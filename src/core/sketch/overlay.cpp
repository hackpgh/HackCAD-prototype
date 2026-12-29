#include "core/sketch/overlay.h"

#include "core/sketch/curves.h"
#include "core/sketch/edit.h"
#include "core/sketch/measure.h"
#include "core/sketch/pattern.h"
#include "core/sketch/placed.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

using Pair = std::array<double, 2>;

constexpr double SAME = 1e-9;  // mm: what has moved less than this has not moved
constexpr double FLAT = 1e-6;  // of an area: a plane that is seen so narrow is seen from its edge
constexpr int ARC_POINTS = 17; // of the curve that shows an arc seen at an angle

/** Where a way points after a map, without its shift. */
Pair turned(const Affine &map, const Pair &way) { return {map.xx * way[0] + map.xy * way[1], map.yx * way[0] + map.yy * way[1]}; }

double direction(const Affine &map, double angle) {
    const auto way = turned(map, {std::cos(angle), std::sin(angle)});
    return std::atan2(way[1], way[0]);
}

/** The ellipse, or circle, whose centre has two half axes `p` and `q` that need not be square to each other. */
void put_ellipse(Entity &entity, const Pair &centre, const Pair &p, const Pair &q) {
    const double at = std::atan2(2 * (p[0] * q[0] + p[1] * q[1]), p[0] * p[0] + p[1] * p[1] - q[0] * q[0] - q[1] * q[1]) / 2;
    const Pair big{p[0] * std::cos(at) + q[0] * std::sin(at), p[1] * std::cos(at) + q[1] * std::sin(at)};
    const Pair across{q[0] * std::cos(at) - p[0] * std::sin(at), q[1] * std::cos(at) - p[1] * std::sin(at)};
    const double major = std::hypot(big[0], big[1]), minor = std::hypot(across[0], across[1]);
    if (major - minor < SAME) {
        entity.kind = Kind::circle;
        entity.numbers = {centre[0], centre[1], major};
        return;
    }
    const double focus = std::sqrt(major * major - minor * minor) / major;
    entity.kind = Kind::ellipse;
    entity.numbers = {centre[0], centre[1], centre[0] + big[0] * focus, centre[1] + big[1] * focus, minor};
}

/** The two half axes of a circle or an ellipse. */
std::pair<Pair, Pair> axes_of(const Entity &entity) {
    const auto &n = entity.numbers;
    if (entity.kind == Kind::circle)
        return {{n[2], 0}, {0, n[2]}};
    const double x = n[2] - n[0], y = n[3] - n[1], focus = std::hypot(x, y);
    const Pair way = focus > 0 ? Pair{x / focus, y / focus} : Pair{1, 0};
    const double major = std::hypot(focus, n[4]);
    return {{way[0] * major, way[1] * major}, {-way[1] * n[4], way[0] * n[4]}};
}

/** Points on a shape, close enough together to find how far it reaches. */
std::vector<Pair> along(const Sketch &source, const Entity &entity) {
    if (entity.kind == Kind::point)
        return {{entity.numbers[0], entity.numbers[1]}};
    std::vector<Pair> all;
    for (const auto &curve : curves_of(source, entity))
        for (const auto &corner : curve.corners(curve.from, curve.to))
            all.push_back({corner.x, corner.y});
    return all;
}

/** A shape of a sketch that is seen from its edge: a line as long as it reaches, or a point. */
Entity flat_shape(const Sketch &source, Entity entity, const Affine &map) {
    std::optional<Pair> low, high;
    for (const auto &point : along(source, entity)) {
        const auto at = map(point);
        if (!low || at < *low)
            low = at;
        if (!high || at > *high)
            high = at;
    }
    entity.through.clear();
    if (!low || std::hypot((*high)[0] - (*low)[0], (*high)[1] - (*low)[1]) < FLAT) {
        entity.kind = Kind::point;
        entity.numbers = low ? std::vector{(*low)[0], (*low)[1]} : std::vector{map.shift[0], map.shift[1]};
    } else {
        entity.kind = Kind::line;
        entity.numbers = {(*low)[0], (*low)[1], (*high)[0], (*high)[1]};
    }
    return entity;
}

/** A shape after any map, with the points that it needs before it. */
std::vector<Entity> seen_shape(const Entity &entity, const Affine &map) {
    if (map.keeps_sizes() || entity.kind == Kind::spline || entity.kind == Kind::point || entity.kind == Kind::line)
        return {moved_shape(entity, map)};
    auto out = entity;
    const auto &n = entity.numbers;
    if (entity.kind == Kind::circle || entity.kind == Kind::ellipse) {
        const auto [p, q] = axes_of(entity);
        put_ellipse(out, map({n[0], n[1]}), turned(map, p), turned(map, q));
        return {out};
    }
    std::vector<Entity> all;
    out.kind = Kind::spline;
    out.numbers.clear();
    for (int i = 0; i < ARC_POINTS; ++i) {
        const double angle = n[3] + (n[4] - n[3]) * i / (ARC_POINTS - 1);
        const auto at = map({n[0] + n[2] * std::cos(angle), n[1] + n[2] * std::sin(angle)});
        all.push_back({entity.id + "." + std::to_string(i + 1), Kind::point, {at[0], at[1]}, entity.construction});
        out.through.push_back(all.back().id);
    }
    all.push_back(std::move(out));
    return all;
}

/** The shapes of a sketch after a map; what it shows as a reference is left out. */
std::vector<Entity> carried(const Sketch &source, const Affine &map) {
    const bool flat = std::abs(map.xx * map.yy - map.xy * map.yx) < FLAT;
    std::vector<Entity> all;
    for (const auto &entity : source.entities) {
        if (entity.overlay)
            continue;
        auto shapes = flat ? std::vector{flat_shape(source, entity, map)} : seen_shape(entity, map);
        for (auto &shape : shapes) {
            shape.reference = false;
            shape.source.reset();
            all.push_back(std::move(shape));
        }
    }
    return all;
}

/** Gives an arc the whole turns that its numbers had, so that nothing seems to move. */
void keep_turns(Entity &now, const Entity &was) {
    if (now.kind != Kind::arc)
        return;
    const double turns = std::round((was.numbers[3] - now.numbers[3]) / full_turn) * full_turn;
    now.numbers[3] += turns;
    now.numbers[4] += turns;
}

/** The ends of the arcs of an overlay change places in the rules on them. */
void swap_ends(Sketch &sketch, const std::string &overlay) {
    for (auto &rule : sketch.constraints)
        for (auto &ref : rule.refs)
            if (const auto *entity = sketch.find(ref.entity); entity && entity->overlay && entity->overlay->overlay == overlay && entity->kind == Kind::arc)
                ref.spot = ref.spot == Spot::start ? Spot::end : ref.spot == Spot::end ? Spot::start : ref.spot;
}

bool has_rule(const Sketch &sketch, const std::string &id) {
    return std::any_of(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &rule) {
        return std::any_of(rule.refs.begin(), rule.refs.end(), [&](const Ref &ref) { return ref.entity == id; });
    });
}

/** Leaves out or marks what an overlay shows no more; whether anything changed. */
bool drop_gone(Sketch &sketch, const std::vector<std::string> &gone) {
    if (gone.empty())
        return false;
    std::set<std::string> kept;
    for (const auto &id : gone) {
        const auto *entity = sketch.find(id);
        if (!has_rule(sketch, id) && std::none_of(entity->through.begin(), entity->through.end(), [&](const std::string &point) { return has_rule(sketch, point); }))
            continue;
        kept.insert(id);
        kept.insert(entity->through.begin(), entity->through.end());
    }
    bool changed = false;
    for (auto &entity : sketch.entities)
        if (kept.count(entity.id) && entity.overlay && !entity.overlay->lost && std::find(gone.begin(), gone.end(), entity.id) != gone.end())
            entity.overlay->lost = changed = true;
    return std::erase_if(sketch.entities, [&](const Entity &entity) {
               return !kept.count(entity.id) && std::find(gone.begin(), gone.end(), entity.id) != gone.end();
           }) > 0 || changed;
}

Overlay &overlay_in(Sketch &sketch, const std::string &id) {
    return *std::find_if(sketch.overlays.begin(), sketch.overlays.end(), [&](const Overlay &one) { return one.id == id; });
}

} // namespace

Entity moved_shape(Entity entity, const Affine &map) {
    auto &n = entity.numbers;
    const auto point = [&](std::size_t i) {
        const auto at = map({n[i], n[i + 1]});
        n[i] = at[0];
        n[i + 1] = at[1];
    };
    if (entity.kind == Kind::spline)
        return entity;
    point(0);
    if (entity.kind == Kind::line || entity.kind == Kind::ellipse)
        point(2);
    if (entity.kind == Kind::arc) { // it still runs anticlockwise, so a mirror makes its end the start
        const double sweep = n[4] - n[3];
        n[3] = direction(map, map.mirrors() ? n[4] : n[3]);
        n[4] = n[3] + sweep;
    }
    return entity;
}

Pair Affine::operator()(const Pair &p) const {
    const auto way = turned(*this, p);
    return {way[0] + shift[0], way[1] + shift[1]};
}

bool Affine::keeps_sizes() const {
    return std::abs(xx * xx + yx * yx - 1) < SAME && std::abs(xy * xy + yy * yy - 1) < SAME && std::abs(xx * xy + yx * yy) < SAME;
}

Affine then(const Affine &first, const Affine &second) {
    return {second.xx * first.xx + second.xy * first.yx, second.xx * first.xy + second.xy * first.yy,
            second.yx * first.xx + second.yy * first.yx, second.yx * first.xy + second.yy * first.yy, second(first.shift)};
}

const Overlay *overlay_of(const Sketch &sketch, const std::string &id) {
    const auto found = std::find_if(sketch.overlays.begin(), sketch.overlays.end(), [&](const Overlay &one) { return one.id == id; });
    return found == sketch.overlays.end() ? nullptr : &*found;
}

bool is_hidden(const Sketch &sketch, const Entity &entity) {
    const auto *overlay = entity.overlay ? overlay_of(sketch, entity.overlay->overlay) : nullptr;
    return overlay && overlay->hidden;
}

Shown shown(const Sketch &source, const Affine &seen, const Overlay &overlay) {
    Sketch there;
    there.entities = carried(source, seen);
    const auto centre = overlay.part ? Pair{0, 0} : outline_centre(there);
    const auto move = rigid_of({centre, {centre[0] + overlay.shift[0], centre[1] + overlay.shift[1]}, overlay.turns, overlay.mirrored});
    const auto whole = then(seen, Affine{double(move.xx), double(move.xy), double(move.yx), double(move.yy), move.shift});
    Shown out{carried(source, whole), whole.mirrors()};
    std::set<std::string> held; // the points of a curve that is still shown stay with it
    const auto is_taken = [&](const Entity &entity) { return std::find(overlay.taken.begin(), overlay.taken.end(), entity.id) != overlay.taken.end(); };
    for (const auto &shape : out.shapes)
        if (!is_taken(shape))
            held.insert(shape.through.begin(), shape.through.end());
    std::erase_if(out.shapes, [&](const Entity &shape) { return is_taken(shape) && !held.count(shape.id); });
    return out;
}

Shown placed_again(const Sketch &sketch, const Overlay &was, const Overlay &now) {
    const auto back = inverse(rigid_of({{0, 0}, was.shift, was.turns, was.mirrored}));
    Sketch shape; // as the overlay shows it, with its own IDs
    for (const auto &entity : sketch.entities) {
        if (!entity.overlay || entity.overlay->overlay != was.id || entity.overlay->lost)
            continue;
        auto one = entity;
        one.id = entity.overlay->entity;
        one.construction = entity.overlay->construction;
        one.overlay.reset();
        for (auto &point : one.through)
            point = sketch.find(point)->overlay->entity;
        shape.entities.push_back(std::move(one));
    }
    Sketch upright;
    upright.entities = carried(shape, Affine{double(back.xx), double(back.xy), double(back.yx), double(back.yy), back.shift});
    return shown(upright, {}, now);
}

Put put(Sketch &sketch, const std::string &overlay, const Shown &now, Follow follow) {
    bool changed = false, moved = false;
    auto &placed = overlay_in(sketch, overlay);
    if (placed.flipped != now.flipped) {
        swap_ends(sketch, overlay);
        placed.flipped = now.flipped;
        changed = true;
    }
    const auto was = sketch;
    std::map<std::string, std::string> ids; // by the ID in the other sketch
    std::set<std::string> used;
    for (const auto &shape : now.shapes)
        for (const bool lost : {false, true}) {
            if (ids.count(shape.id))
                break;
            for (auto &entity : sketch.entities) {
                if (!entity.overlay || entity.overlay->overlay != overlay || entity.overlay->entity != shape.id || entity.overlay->lost != lost ||
                    entity.kind != shape.kind)
                    continue;
                auto next = shape;
                keep_turns(next, entity);
                if (!std::equal(entity.numbers.begin(), entity.numbers.end(), next.numbers.begin(), [](double a, double b) { return std::abs(a - b) < SAME; })) {
                    entity.numbers = next.numbers;
                    moved = true;
                }
                changed = changed || lost || entity.overlay->construction != shape.construction;
                entity.overlay->lost = false;
                entity.overlay->construction = shape.construction;
                ids.emplace(shape.id, entity.id);
                used.insert(entity.id);
                break;
            }
        }
    bool apart = false;
    if (moved && std::any_of(used.begin(), used.end(), [&](const std::string &id) { return has_rule(sketch, id); })) {
        if (auto followed = follow(was, sketch))
            sketch = std::move(*followed);
        else
            apart = true;
    }
    std::vector<std::string> gone;
    for (const auto &entity : sketch.entities)
        if (entity.overlay && entity.overlay->overlay == overlay && !used.count(entity.id))
            gone.push_back(entity.id);
    for (const auto &shape : now.shapes) {
        if (ids.count(shape.id))
            continue;
        const auto id = new_entity(sketch, shape.kind);
        sketch.entities.push_back({id, shape.kind, shape.numbers, true, true, {}, {}, Overlaid{overlay, shape.id, shape.construction, false}});
        ids.emplace(shape.id, id);
        changed = true;
    }
    for (const auto &shape : now.shapes) {
        std::vector<std::string> through;
        for (const auto &point : shape.through)
            if (const auto found = ids.find(point); found != ids.end())
                through.push_back(found->second);
        auto &entity = *std::find_if(sketch.entities.begin(), sketch.entities.end(), [&](const Entity &one) { return one.id == ids.at(shape.id); });
        if (entity.through != through) {
            entity.through = std::move(through);
            changed = true;
        }
    }
    changed = drop_gone(sketch, gone) || changed;
    if (moved)
        measure(sketch);
    return apart ? Put::apart : moved || changed ? Put::changed : Put::same;
}

void take_out(Sketch &sketch, const std::string &overlay) {
    std::vector<std::string> ids;
    for (const auto &entity : sketch.entities)
        if (entity.overlay && entity.overlay->overlay == overlay)
            ids.push_back(entity.id);
    Edited edited{std::move(sketch)};
    drop(edited, ids);
    sketch = std::move(edited.sketch);
    std::erase_if(sketch.overlays, [&](const Overlay &one) { return one.id == overlay; });
}

Sketch without_overlays(const Sketch &sketch) {
    auto made = sketch;
    for (const auto &overlay : sketch.overlays)
        take_out(made, overlay.id);
    made.last_overlay = 0;
    return made;
}

std::variant<Sketch, std::string> copy_in(const Sketch &sketch, const std::string &overlay, const std::vector<std::string> &entities) {
    const auto is_its = [&](const Entity &entity) { return entity.overlay && entity.overlay->overlay == overlay; };
    std::vector<std::string> ids;
    const auto take = [&](const std::string &id) {
        if (std::find(ids.begin(), ids.end(), id) == ids.end())
            ids.push_back(id);
    };
    for (const auto &named : entities) {
        const auto *entity = sketch.find(named);
        if (!entity || !is_its(*entity))
            return "This line does not belong to the reference";
        for (const auto &curve : sketch.entities) // a point of a curve stands for all of it
            if (std::find(curve.through.begin(), curve.through.end(), named) != curve.through.end())
                entity = &curve;
        for (const auto &point : entity->through)
            take(point);
        take(entity->id);
    }
    if (entities.empty())
        for (const auto &entity : sketch.entities)
            if (is_its(entity))
                take(entity.id);
    auto made = sketch;
    for (const auto &id : ids) {
        auto &entity = *std::find_if(made.entities.begin(), made.entities.end(), [&](const Entity &one) { return one.id == id; });
        overlay_in(made, overlay).taken.push_back(entity.overlay->entity);
        entity.reference = false;
        entity.construction = entity.overlay->construction;
        entity.overlay.reset();
        if (entity.kind == Kind::spline)
            continue; // its points hold it
        auto name = new_rule(made);
        made.constraints.push_back(lock(made, std::move(name), {id, Spot::whole}));
    }
    if (std::none_of(made.entities.begin(), made.entities.end(), is_its))
        std::erase_if(made.overlays, [&](const Overlay &one) { return one.id == overlay; });
    return made;
}

Joined joined(const Sketch &sketch, const Sketch &other) {
    Joined out{sketch, {}, {}};
    auto &made = out.sketch;
    std::map<std::string, std::string> ids;
    for (const auto &entity : other.entities) {
        ids.emplace(entity.id, new_entity(made, entity.kind));
        auto copy = entity;
        copy.id = ids.at(entity.id);
        out.added.push_back(copy.id);
        made.entities.push_back(std::move(copy));
    }
    const auto renamed = [](const std::map<std::string, std::string> &names, std::string &id) {
        if (const auto found = names.find(id); found != names.end())
            id = found->second;
    };
    for (auto &entity : made.entities)
        if (std::find(out.added.begin(), out.added.end(), entity.id) != out.added.end())
            for (auto &point : entity.through)
                renamed(ids, point);
    for (const auto &rule : other.constraints)
        out.rules.emplace(rule.id, new_rule(made));
    for (auto rule : other.constraints) {
        renamed(out.rules, rule.id);
        renamed(out.rules, rule.position);
        for (auto &ref : rule.refs)
            renamed(ids, ref.entity);
        made.constraints.push_back(std::move(rule));
    }
    for (auto shape : other.corners) {
        for (auto &corner : shape.corners)
            for (auto *id : {&corner.point, &corner.in.entity, &corner.out.entity, &corner.piece, &corner.help})
                renamed(ids, *id);
        for (auto &group : shape.groups)
            renamed(out.rules, group.rule);
        made.corners.push_back(std::move(shape));
    }
    for (auto polygon : other.polygons) {
        renamed(ids, polygon.circle);
        for (auto &side : polygon.sides)
            renamed(ids, side);
        made.polygons.push_back(std::move(polygon));
    }
    for (auto text : other.texts) {
        renamed(ids, text.line);
        made.texts.push_back(std::move(text));
    }
    std::map<std::string, std::string> patterns;
    for (auto pattern : other.patterns) {
        const auto was = pattern.id;
        pattern.id = patterns.emplace(was, "pattern-" + std::to_string(++made.last_pattern)).first->second;
        for (const auto field : FIELDS)
            out.rules.emplace(key_of(was, field), key_of(pattern.id, field));
        for (auto &original : pattern.originals)
            renamed(ids, original);
        for (auto *id : {&pattern.first.line, &pattern.second.line, &pattern.centre.entity})
            renamed(ids, *id);
        made.patterns.push_back(std::move(pattern));
    }
    for (auto &entity : made.entities)
        if (entity.copied && std::find(out.added.begin(), out.added.end(), entity.id) != out.added.end()) {
            renamed(patterns, entity.copied->pattern);
            renamed(ids, entity.copied->of);
        }
    return out;
}

} // namespace sketch
