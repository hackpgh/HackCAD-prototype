#include "core/attach/projection.h"

#include "core/bodies.h"
#include "core/sketch/commands.h"
#include "core/sketch/curves.h"
#include "core/sketch/measure.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::attach {
namespace {

using kernel::Shadow;
using sketch::Entity;
using sketch::Kind;
using sketch::Vec;

constexpr double SAME = 1e-5; // mm: two projected edges that are nearer than this lie on each other

const char *const GONE = "This edge is not there any longer";

Kind kind_of(Shadow::Form form) {
    switch (form) {
    case Shadow::Form::line: return Kind::line;
    case Shadow::Form::circle: return Kind::circle;
    case Shadow::Form::arc: return Kind::arc;
    case Shadow::Form::ellipse: return Kind::ellipse;
    case Shadow::Form::curve: return Kind::spline;
    case Shadow::Form::point: break;
    }
    return Kind::point;
}

Vec at(const std::vector<double> &numbers, std::size_t i) { return {numbers[2 * i], numbers[2 * i + 1]}; }

/** The numbers of an entity as a Shadow has them: of a spline, its points. */
std::vector<double> numbers_of(const sketch::Sketch &sketch, const Entity &entity) {
    if (entity.kind != Kind::spline)
        return entity.numbers;
    std::vector<double> all;
    for (const auto &id : entity.through)
        if (const auto *point = sketch.find(id))
            all.insert(all.end(), point->numbers.begin(), point->numbers.end());
    return all;
}

bool is_closed(const Entity &entity) { return entity.through.size() > 1 && entity.through.front() == entity.through.back(); }

bool fits(const Entity &entity, const Shadow &shadow) {
    return entity.kind == kind_of(shadow.form) &&
           (entity.kind != Kind::spline || (is_closed(entity) == shadow.closed && entity.through.size() * 2 == shadow.numbers.size()));
}

void turn_round(std::vector<double> &points) {
    for (std::size_t i = 0, k = points.size() / 2 - 1; i < k; ++i, --k) {
        std::swap(points[2 * i], points[2 * k]);
        std::swap(points[2 * i + 1], points[2 * k + 1]);
    }
}

/** How well the points of two curves run the same way, wherever they are. */
double agreement(const std::vector<double> &a, const std::vector<double> &b) {
    Vec middle_a, middle_b;
    const std::size_t count = a.size() / 2;
    for (std::size_t i = 0; i < count; ++i) {
        middle_a = middle_a + at(a, i) * (1.0 / static_cast<double>(count));
        middle_b = middle_b + at(b, i) * (1.0 / static_cast<double>(count));
    }
    double sum = 0;
    for (std::size_t i = 0; i < count; ++i)
        sum += dot(at(a, i) - middle_a, at(b, i) - middle_b);
    return sum;
}

/** Turns a shadow so that it starts where the entity did: the kernel may make the same edge the other way round. */
void agree(Shadow &shadow, const std::vector<double> &was) {
    auto &is = shadow.numbers;
    if (shadow.form == Shadow::Form::line || shadow.form == Shadow::Form::curve) {
        auto turned = is;
        turn_round(turned);
        if (agreement(was, turned) > agreement(was, is) + 1e-9)
            is = std::move(turned);
    } else if (shadow.form == Shadow::Form::ellipse) {
        const Vec middle = at(is, 0), focus = at(is, 1) - middle;
        if (dot(focus, at(was, 1) - at(was, 0)) < 0) {
            is[2] = middle.x - focus.x;
            is[3] = middle.y - focus.y;
        }
    } else if (shadow.form == Shadow::Form::arc) {
        const double turns = std::round((was[3] - is[3]) / sketch::full_turn) * sketch::full_turn;
        is[3] += turns;
        is[4] += turns;
    }
}

Entity &entity_of(sketch::Sketch &sketch, const std::string &id) {
    return *std::find_if(sketch.entities.begin(), sketch.entities.end(), [&](const Entity &one) { return one.id == id; });
}

/** Moves an entity to a shadow that fits it; false when it is there already. */
bool place(sketch::Sketch &sketch, const std::string &id, Shadow shadow) {
    const auto was = numbers_of(sketch, entity_of(sketch, id));
    agree(shadow, was);
    if (std::equal(was.begin(), was.end(), shadow.numbers.begin(), [](double a, double b) { return std::abs(a - b) < 1e-9; }))
        return false;
    if (shadow.form != Shadow::Form::curve) {
        entity_of(sketch, id).numbers = std::move(shadow.numbers);
        return true;
    }
    const auto through = entity_of(sketch, id).through;
    for (std::size_t i = 0; i < through.size(); ++i)
        entity_of(sketch, through[i]).numbers = {shadow.numbers[2 * i], shadow.numbers[2 * i + 1]};
    return true;
}

std::string add(sketch::Sketch &sketch, const Shadow &shadow, sketch::Source source) {
    const auto kind = kind_of(shadow.form);
    Entity made{{}, kind, shadow.numbers, false, true};
    if (kind == Kind::spline) {
        made.numbers.clear();
        const std::size_t count = shadow.numbers.size() / 2 - (shadow.closed ? 1 : 0);
        for (std::size_t i = 0; i < count; ++i) {
            made.through.push_back(sketch::new_entity(sketch, Kind::point));
            sketch.entities.push_back({made.through.back(), Kind::point, {shadow.numbers[2 * i], shadow.numbers[2 * i + 1]}, false, true});
        }
        if (shadow.closed)
            made.through.push_back(made.through.front());
    }
    made.id = sketch::new_entity(sketch, kind);
    made.source = std::move(source);
    sketch.entities.push_back(std::move(made));
    return sketch.entities.back().id;
}

/** Whether something projected lies where a shadow would; a point also at an end of it. */
bool is_covered(const sketch::Sketch &sketch, const Shadow &shadow) {
    return std::any_of(sketch.entities.begin(), sketch.entities.end(), [&](const Entity &entity) {
        if (!entity.source || entity.source->lost)
            return false;
        if (shadow.form == Shadow::Form::point)
            for (const auto spot : {sketch::Spot::whole, sketch::Spot::start, sketch::Spot::end})
                if (const auto end = sketch::position(sketch, {entity.id, spot}); end && length(sketch::vec(*end) - at(shadow.numbers, 0)) <= SAME)
                    return true;
        if (!fits(entity, shadow))
            return false;
        auto turned = shadow;
        const auto there = numbers_of(sketch, entity);
        agree(turned, there);
        return std::equal(there.begin(), there.end(), turned.numbers.begin(), [](double a, double b) { return std::abs(a - b) <= SAME; });
    });
}

/** A source with the name of an edge. */
sketch::Source source_of(const Edge &edge) {
    sketch::Source source;
    source.feature = edge.feature;
    source.path = edge.path;
    source.seen = edge.seen;
    return source;
}

Edge edge_of(const sketch::Source &source) { return {source.feature, source.path, source.seen}; }

/** What a source looks like in its body now; what is known of it when it is not there. */
std::shared_ptr<const naming::Fingerprint> looks_of(const Body &body, const sketch::Source &source) {
    const auto number = body.edge(edge_of(source));
    auto seen = number ? body.looks(kernel::Part::edge, {*number}, source.path) : nullptr;
    return !seen || (source.seen && *source.seen == *seen) ? source.seen : seen;
}

/** An edge on the plane, or why it cannot be there. */
std::variant<Shadow, std::string> shadow_of(const Body *body, const Edge &edge, const kernel::Plane &plane) {
    const auto number = body ? body->edge(edge) : std::nullopt;
    if (!number)
        return GONE;
    auto made = kernel::project(body->shape(), {*number}, plane);
    if (!made)
        return made.failure().reason;
    return made->front();
}

/** Whether the rules name something that is projected, so that they may have to move what is drawn. */
bool has_rules_on_projected(const sketch::Sketch &sketch) {
    std::set<std::string> projected;
    for (const auto &entity : sketch.entities)
        if (entity.reference)
            projected.insert(entity.id);
    return std::any_of(sketch.constraints.begin(), sketch.constraints.end(), [&](const sketch::Constraint &rule) {
        return std::any_of(rule.refs.begin(), rule.refs.end(), [&](const sketch::Ref &ref) { return projected.count(ref.entity) > 0; });
    });
}

/** How far the projected geometry may go at once without drawn shapes changing the side they are on. */
double longest_step(const sketch::Sketch &sketch) {
    double least = 1e9;
    for (const auto &rule : sketch.constraints) {
        if (rule.driving && rule.value && rule.type.find("distance") != std::string::npos && std::abs(*rule.value) > SAME)
            least = std::min(least, std::abs(*rule.value));
        for (const auto &ref : rule.refs)
            if (const auto *entity = sketch.find(ref.entity); entity && (entity->kind == Kind::circle || entity->kind == Kind::arc))
                least = std::min(least, entity->numbers[2]);
    }
    return least / 2;
}

/**
 * Lets what is drawn follow the projected geometry from where it was to where it is in `now`; nothing when the rules cannot.
 * A distance to a line has no side of its own, so the way there is gone in steps that are shorter than the distances: 5 mm
 * outside an edge stay outside it.
 */
std::optional<sketch::Sketch> follow(const sketch::Sketch &was, const sketch::Sketch &now) {
    double distant = 0;
    std::vector<std::size_t> moving; // places in both lists, which have the same entities
    for (std::size_t i = 0; i < now.entities.size(); ++i) {
        const auto &from = was.entities[i].numbers, &to = now.entities[i].numbers;
        if (from == to)
            continue;
        moving.push_back(i);
        for (std::size_t k = 0; k < to.size(); ++k)
            distant = std::max(distant, std::abs(to[k] - from[k]));
    }
    const int steps = static_cast<int>(std::clamp(std::ceil(distant / longest_step(was)), 1.0, 32.0));
    auto sketch = now;
    for (const auto i : moving)
        sketch.entities[i].numbers = was.entities[i].numbers;
    for (int step = 1; step < steps; ++step) {
        const double share = static_cast<double>(step) / steps;
        for (const auto i : moving)
            for (std::size_t k = 0; k < sketch.entities[i].numbers.size(); ++k)
                sketch.entities[i].numbers[k] = was.entities[i].numbers[k] * (1 - share) + now.entities[i].numbers[k] * share;
        auto solved = sketch::solve_quick(sketch);
        if (solved.status != sketch::Status::solved)
            break; // the last step is tried from as far as this came
        sketch = std::move(solved.sketch);
    }
    for (const auto i : moving)
        sketch.entities[i].numbers = now.entities[i].numbers;
    auto solved = sketch::solve(sketch);
    if (solved.status != sketch::Status::solved && steps > 1)
        solved = sketch::solve(now);
    return solved.status == sketch::Status::solved ? std::optional(std::move(solved.sketch)) : std::nullopt;
}

/** Whether a value has a text in it, at any depth. */
bool mentions(const json::Value &value, const std::string &text) {
    if (const auto *is = value.as<std::string>())
        return *is == text;
    if (const auto *list = value.as<json::Array>())
        return std::any_of(list->begin(), list->end(), [&](const json::Value &one) { return mentions(one, text); });
    if (const auto *object = value.as<json::Object>())
        return std::any_of(object->begin(), object->end(), [&](const auto &one) { return mentions(one.second, text); });
    return false;
}

/** The features that the sources of a sketch name, without reading the sketch. */
std::set<std::string> sources_in(const Feature &sketch) {
    std::set<std::string> all;
    const auto found = sketch.params.find("entities");
    const auto *entities = found == sketch.params.end() ? nullptr : found->second.as<json::Array>();
    if (entities)
        for (const auto &entity : *entities)
            if (const auto *source = entity.member("source"))
                if (const auto *feature = source->member("feature"); feature && feature->as<std::string>())
                    all.insert(*feature->as<std::string>());
    return all;
}

/** Puts the sketch feature at place `i` of a part, with another drawing, in the place of the old one. */
void put_drawing(std::shared_ptr<const Part> &part, std::size_t i, const sketch::Sketch &drawing) {
    auto copy = *part;
    copy.features[i] = std::make_shared<const Feature>(sketch_commands::with_drawing(*part->features[i], drawing));
    part = std::make_shared<const Part>(std::move(copy));
}

} // namespace

std::variant<Projected, std::string> project(const sketch::Sketch &sketch, const kernel::Plane &plane, const std::vector<Edge> &edges, const Bodies &bodies) {
    if (edges.empty())
        return "Pick an edge or a face to project";
    std::vector<std::pair<Shadow, sketch::Source>> shadows;
    for (const auto &edge : edges) {
        auto source = source_of(edge);
        const auto knows = [&](const Entity &entity) { return entity.source && entity.source->same(source); };
        if (std::any_of(sketch.entities.begin(), sketch.entities.end(), knows) ||
            std::any_of(shadows.begin(), shadows.end(), [&](const auto &one) { return one.second.same(source); }))
            continue;
        const auto body = bodies(edge.feature);
        auto shadow = shadow_of(body.get(), edge, plane);
        if (auto *why = std::get_if<std::string>(&shadow))
            return std::move(*why);
        auto &is = std::get<Shadow>(shadow);
        source.hole = is.hole;
        source.part = body->part;
        source.seen = looks_of(*body, source);
        shadows.emplace_back(std::move(is), std::move(source));
    }
    if (edges.size() > 1) // the points last, as lines may end in them
        std::stable_partition(shadows.begin(), shadows.end(), [](const auto &one) { return one.first.form != Shadow::Form::point; });
    Projected out{sketch, {}};
    for (auto &[shadow, source] : shadows)
        if (edges.size() == 1 || !is_covered(out.sketch, shadow))
            out.added.push_back(add(out.sketch, shadow, std::move(source)));
    if (out.added.empty())
        return edges.size() == 1 ? "This edge is projected already" : "These edges are projected already";
    return out;
}

std::variant<sketch::Sketch, std::string> project_side(const Model &model, const std::string &feature, const sketch::Sketch &sketch,
                                                       const std::array<sketch::Vec, 2> &side) {
    constexpr const char *NONE = "The distance can't be measured, because the edge of this face has no name. Draw the slot without it";
    const auto settings = feature_of(model, feature);
    if (!settings)
        return NONE;
    const auto attachment = settings->params.find("attachment");
    const auto *face = attachment == settings->params.end() ? nullptr : attachment->second.member("face");
    const auto *owner = face ? face->member("feature") : nullptr;
    if (!owner)
        return NONE;
    const auto bodies = bodies_of(model);
    const auto &body = *owner->as<std::string>();
    const auto shape = bodies(body);
    if (!shape)
        return NONE;
    const auto plane = place_of(model, *settings).face.plane;
    const auto way = sketch::unit(side[1] - side[0]);
    std::uint32_t best = 0;
    double longest = 0;
    std::vector<std::uint32_t> edges;
    for (std::uint32_t i = 1; i <= shape->index.count(kernel::Part::edge); ++i)
        if (!shape->index.is_seam(i))
            edges.push_back(i);
    const auto shadows = kernel::project(shape->shape(), edges, plane);
    for (std::size_t i = 0; shadows && i < edges.size(); ++i) {
        const auto &line = (*shadows)[i];
        if (line.form != Shadow::Form::line)
            continue;
        const auto a = at(line.numbers, 0), b = at(line.numbers, 1);
        const auto is_beside = [&](Vec point) { return std::abs(sketch::cross(way, point - side[0])) > 1e-6; };
        if (is_beside(a) || is_beside(b) || sketch::length(b - a) <= longest + 1e-9 || !shape->name_of(kernel::Part::edge, edges[i], body))
            continue;
        longest = sketch::length(b - a);
        best = edges[i];
    }
    const auto edge = best == 0 ? std::nullopt : shape->name_of(kernel::Part::edge, best, body);
    if (!edge)
        return NONE;
    auto made = project(sketch, plane, {*edge}, bodies);
    if (auto *why = std::get_if<std::string>(&made))
        return std::move(*why);
    return std::move(std::get<Projected>(made).sketch);
}

bool refresh(sketch::Sketch &sketch, const kernel::Plane &plane, const Bodies &bodies, const std::function<bool(const std::string &)> &stale) {
    const auto was = sketch;
    std::map<std::string, std::vector<std::string>> by_feature;
    for (const auto &entity : sketch.entities)
        if (entity.source && stale(entity.source->feature))
            by_feature[entity.source->feature].push_back(entity.id);
    bool changed = false, moved = false;
    for (const auto &[feature, ids] : by_feature) {
        const auto body = bodies(feature);
        std::vector<std::string> found;
        std::vector<std::uint32_t> numbers;
        const auto is_lost = [&](const std::string &id, bool lost) {
            auto &source = *entity_of(sketch, id).source;
            changed = changed || source.lost != lost;
            source.lost = lost;
        };
        for (const auto &id : ids)
            if (const auto number = body ? body->edge(edge_of(*entity_of(sketch, id).source)) : std::nullopt) {
                found.push_back(id);
                numbers.push_back(*number);
            } else {
                is_lost(id, true);
            }
        if (found.empty())
            continue;
        const auto shadows = kernel::project(body->shape(), numbers, plane);
        for (std::size_t i = 0; i < found.size(); ++i) {
            const bool is_there = shadows && fits(entity_of(sketch, found[i]), (*shadows)[i]);
            is_lost(found[i], !is_there);
            if (!is_there)
                continue;
            auto &source = *entity_of(sketch, found[i]).source;
            source.part = body->part;
            changed = changed || source.hole != (*shadows)[i].hole;
            source.hole = (*shadows)[i].hole;
            const auto seen = body->looks(kernel::Part::edge, {numbers[i]}, source.path);
            if (seen && (!source.seen || *source.seen != *seen)) {
                source.seen = seen;
                changed = true;
            }
            moved = place(sketch, found[i], (*shadows)[i]) || moved;
        }
    }
    if (moved && has_rules_on_projected(sketch))
        if (auto followed = follow(was, sketch))
            sketch = std::move(*followed);
    if (moved)
        sketch::measure(sketch);
    return changed || moved;
}

std::variant<sketch::Sketch, std::string> relink(const sketch::Sketch &sketch, const kernel::Plane &plane, const std::string &id, const Edge &edge, const Bodies &bodies) {
    const auto *entity = sketch.find(id);
    if (!entity || !entity->source)
        return "Only a projected edge can get a new source";
    auto source = source_of(edge);
    if (std::any_of(sketch.entities.begin(), sketch.entities.end(),
                    [&](const Entity &other) { return other.source && other.source->same(source) && !(other.id == id && other.source->lost); }))
        return "This edge is projected already";
    const auto body = bodies(edge.feature);
    auto shadow = shadow_of(body.get(), edge, plane);
    if (auto *why = std::get_if<std::string>(&shadow))
        return std::move(*why);
    const auto &is = std::get<Shadow>(shadow);
    if (!fits(*entity, is)) {
        const auto called = [](Kind kind) -> std::string {
            switch (kind) {
            case Kind::line: return "a straight line";
            case Kind::circle: return "a whole circle";
            case Kind::arc: return "a part of a circle";
            case Kind::ellipse: return "an ellipse";
            case Kind::spline: return "a curve";
            case Kind::point: break;
            }
            return "a point";
        };
        const auto old = called(entity->kind), now = called(kind_of(is.form));
        return old == now ? std::string("The lost edge has another form than this one. Pick an edge of the same form")
                          : "The lost edge was " + old + " and this one is " + now + " here. Pick " + (old == "a curve" ? "another curve" : old);
    }
    auto made = sketch;
    source.hole = is.hole;
    source.part = body->part;
    source.seen = looks_of(*body, source);
    entity_of(made, id).source = std::move(source);
    if (place(made, id, is)) {
        auto followed = follow(sketch, made);
        if (!followed)
            return "The rules and sizes on the lost edge cannot hold on this one. Pick another edge, or break the link";
        made = std::move(*followed);
    }
    return made;
}

std::variant<sketch::Sketch, std::string> break_link(const sketch::Sketch &sketch, const std::vector<std::string> &entities) {
    auto made = sketch;
    bool any = false;
    for (auto id : entities) {
        const auto *named = made.find(id);
        if (!named)
            return "There is no " + id + " in this sketch";
        if (named->kind == Kind::point && !named->source)
            for (const auto &spline : made.entities)
                if (spline.source && std::find(spline.through.begin(), spline.through.end(), id) != spline.through.end())
                    id = spline.id;
        const auto entity = *made.find(id); // a copy: the list grows
        if (!entity.reference)
            continue; // it is an ordinary one already, or was named twice
        any = true;
        auto pieces = entity.kind == Kind::spline ? entity.through : std::vector{id};
        if (entity.kind == Kind::spline && is_closed(entity))
            pieces.pop_back();
        for (const auto &piece : pieces) {
            entity_of(made, piece).reference = false;
            auto name = sketch::new_rule(made);
            made.constraints.push_back(sketch::lock(made, std::move(name), {piece, sketch::Spot::whole}));
        }
        entity_of(made, id).reference = false;
        entity_of(made, id).source.reset();
    }
    if (!any)
        return "Only a projected edge has a link";
    return made;
}

void follow_sources(const Model &before, Model &after) {
    std::optional<Bodies> bodies;
    for (auto &part : after.parts)
        for (std::size_t i = 0; i < part->features.size(); ++i) {
            const auto feature = part->features[i];
            if (feature->type != "sketch")
                continue;
            const auto sources = sources_in(*feature);
            const auto was = sources.empty() ? nullptr : feature_of(before, feature->id);
            if (!was)
                continue;
            const bool plane_moved = may_have_moved(before, *was, after, *feature);
            const auto stale = [&](const std::string &id) { return plane_moved || has_changed(before, after, id); };
            if (std::none_of(sources.begin(), sources.end(), stale))
                continue;
            auto read = sketch::from_json(feature->params);
            auto *sketch = std::get_if<sketch::Sketch>(&read);
            if (!sketch)
                continue;
            std::optional<Bodies> old;
            for (auto &entity : sketch->entities) { // what goes away now is in the model before
                if (!entity.source || entity.source->lost)
                    continue;
                if (const auto *owner = part_of(before, entity.source->feature))
                    entity.source->part = owner->name;
                if (entity.source->seen || !stale(entity.source->feature))
                    continue;
                if (!old)
                    old = bodies_of(before);
                if (const auto body = (*old)(entity.source->feature))
                    entity.source->seen = looks_of(*body, *entity.source);
            }
            if (!bodies)
                bodies = bodies_of(after);
            if (!refresh(*sketch, place_of(after, *feature).face.plane, *bodies, stale))
                continue;
            put_drawing(part, i, *sketch);
        }
}

void mark_lost_sources(Model &model) {
    std::optional<Bodies> bodies;
    for (auto &part : model.parts)
        for (std::size_t i = 0; i < part->features.size(); ++i) {
            const auto feature = part->features[i];
            if (feature->type != "sketch" || sources_in(*feature).empty())
                continue;
            auto read = sketch::from_json(feature->params);
            auto *sketch = std::get_if<sketch::Sketch>(&read);
            if (!sketch)
                continue;
            if (!bodies)
                bodies = bodies_of(model);
            bool changed = false;
            for (auto &entity : sketch->entities) {
                if (!entity.source || entity.source->lost)
                    continue;
                const auto body = (*bodies)(entity.source->feature);
                if (body && body->edge(edge_of(*entity.source)))
                    continue;
                entity.source->lost = changed = true;
            }
            if (!changed)
                continue;
            put_drawing(part, i, *sketch);
        }
}

bool uses(const Feature &feature, const std::string &other) {
    return std::any_of(feature.params.begin(), feature.params.end(),
                       [&](const auto &one) { return one.first != "copiedFrom" && mentions(one.second, other); });
}

bool depends_on(const Model &model, const std::string &feature, const std::string &other) {
    std::set<std::string> seen;
    std::vector<std::string> open{feature};
    while (!open.empty()) {
        const auto id = std::move(open.back());
        open.pop_back();
        if (id == other)
            return true;
        const auto found = feature_of(model, id);
        if (!found || !seen.insert(id).second)
            continue;
        for (const auto &part : model.parts)
            for (const auto &one : part->features)
                if (uses(*found, one->id))
                    open.push_back(one->id);
    }
    return false;
}

void name_parts(const Model &model, sketch::Sketch &sketch) {
    for (auto &entity : sketch.entities)
        if (entity.source && !entity.source->lost)
            if (const auto *owner = part_of(model, entity.source->feature))
                entity.source->part = owner->name;
}

} // namespace core::attach
