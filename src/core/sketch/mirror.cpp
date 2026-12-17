// Copies on the other side of a line that stay its mirror image (R-SKT-014 C1).
#include "core/sketch/edit.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace sketch {
namespace {

constexpr double SAME = 1e-6; // mm

struct Mirror {
    Vec on, way;
    Vec operator()(Vec point) const {
        const auto from = point - on;
        return on + way * (2 * dot(from, way)) - from;
    }
};

Entity image(const Entity &of, const Mirror &mirror) {
    Entity out{{}, of.kind, of.numbers, of.construction && !of.reference};
    auto &n = out.numbers;
    const auto turn = [&](std::size_t i) {
        const auto at = mirror({n[i], n[i + 1]});
        n[i] = at.x;
        n[i + 1] = at.y;
    };
    if (of.kind != Kind::spline)
        turn(0);
    if (of.kind == Kind::line || of.kind == Kind::ellipse)
        turn(2);
    if (of.kind == Kind::arc) { // it still runs counter-clockwise
        const double twice = 2 * std::atan2(mirror.way.y, mirror.way.x);
        const double start = std::remainder(twice - of.numbers[4], 2 * std::numbers::pi);
        n[4] = start + of.numbers[4] - of.numbers[3];
        n[3] = start;
    }
    return out;
}

/** Whether a mirror image lies on what it was made from. */
bool same(const Entity &a, const Entity &b) {
    const auto nearby = [&](std::size_t i, std::size_t j) {
        return std::hypot(a.numbers[i] - b.numbers[j], a.numbers[i + 1] - b.numbers[j + 1]) <= SAME;
    };
    switch (a.kind) {
    case Kind::line:
        return (nearby(0, 0) && nearby(2, 2)) || (nearby(0, 2) && nearby(2, 0));
    case Kind::ellipse: // the other focus is as good
        return nearby(0, 0) && (nearby(2, 2) || std::hypot(a.numbers[2] + b.numbers[2] - 2 * a.numbers[0], a.numbers[3] + b.numbers[3] - 2 * a.numbers[1]) <= SAME);
    case Kind::arc:
        return nearby(0, 0) && std::abs(std::remainder(a.numbers[3] - b.numbers[3], 2 * std::numbers::pi)) * a.numbers[2] <= SAME;
    case Kind::spline:
        return false;
    default:
        return nearby(0, 0);
    }
}

} // namespace

Edit mirror(const Sketch &sketch, const Ask &ask) {
    if (ask.entities.empty() || sketch.find(ask.entities[0])->kind != Kind::line)
        return Refused{"Click the line to mirror across"};
    const auto &axis = *sketch.find(ask.entities[0]);
    const auto along = curve_of(axis);
    if (!(length(along.along) > SAME))
        return Refused{"This line has no direction to mirror across"};
    const Mirror across{along.middle, unit(along.along)};
    std::vector<std::string> wanted; // in the order of the sketch, so that the same choice gives the same IDs
    for (const auto &entity : sketch.entities) {
        const auto asked = [&](const std::string &id) { return std::find(ask.entities.begin() + 1, ask.entities.end(), id) != ask.entities.end(); };
        const bool of_spline = std::any_of(sketch.entities.begin(), sketch.entities.end(), [&](const Entity &other) {
            return asked(other.id) && std::find(other.through.begin(), other.through.end(), entity.id) != other.through.end();
        });
        if (entity.id != axis.id && (asked(entity.id) || of_spline) && (of_spline || entity.kind == Kind::spline || !same(entity, image(entity, across))))
            wanted.push_back(entity.id);
    }
    if (wanted.empty())
        return Refused{ask.entities.size() < 2 ? "Select what to mirror first" : "What is selected is its own mirror image here"};

    Edited out{sketch};
    auto &made = out.sketch;
    std::map<std::string, std::string> copies;
    for (const auto &id : wanted) {
        auto copy = image(*sketch.find(id), across);
        copy.id = copies[id] = new_entity(made, copy.kind);
        out.entities.push_back(copy.id);
        made.entities.push_back(std::move(copy));
    }
    for (auto &entity : made.entities)
        if (entity.kind == Kind::spline && std::find(out.entities.begin(), out.entities.end(), entity.id) != out.entities.end())
            for (const auto &[from, to] : copies)
                if (to == entity.id)
                    for (const auto &point : sketch.find(from)->through)
                        entity.through.push_back(copies.at(point));
    const auto rule = [&](const char *type, std::vector<Ref> refs) {
        made.constraints.push_back({new_rule(made), type, std::move(refs), {}, {}, true});
    };
    const Ref line{axis.id, Spot::whole};
    const auto copy_of = [&](const Ref &ref) { // an arc's image begins where the arc ends
        const bool turned = sketch.find(ref.entity)->kind == Kind::arc;
        return Ref{copies.at(ref.entity), turned && ref.spot == Spot::start ? Spot::end : turned && ref.spot == Spot::end ? Spot::start : ref.spot};
    };
    std::vector<Ref> points;
    std::vector<Ref> placed; ///< Points whose copies have their place.
    for (const auto &id : wanted) {
        const auto kind = sketch.find(id)->kind;
        if (kind == Kind::point) {
            points.push_back({id, Spot::whole});
        } else if (kind == Kind::line) {
            points.push_back({id, Spot::start});
            points.push_back({id, Spot::end});
        } else if (kind != Kind::spline) {
            rule("symmetric", {{id, Spot::whole}, {copies[id], Spot::whole}, line});
            for (const auto spot : {Spot::center, Spot::start, Spot::end})
                if (shape_of(sketch, {id, spot}))
                    placed.push_back({id, spot});
        }
    }
    // Points that are joined have one image; the other copies are joined with it, as theirs are.
    for (const auto &point : points) {
        const auto joined = joined_with(sketch, point);
        const auto before = std::find_if(placed.begin(), placed.end(), [&](const Ref &other) { return std::find(joined.begin(), joined.end(), other) != joined.end(); });
        const auto copy = copy_of(point);
        if (before == placed.end())
            rule("symmetric", {point, copy, line});
        else
            rule("coincident", {copy, copy_of(*before)});
        placed.push_back(point);
    }
    for (const auto &one : sketch.constraints)
        if (one.type == "tangent" && one.driving)
            for (const std::size_t k : {0U, 1U})
                if (sketch.find(one.refs[k].entity)->kind == Kind::spline && copies.contains(one.refs[k].entity)) {
                    if (!copies.contains(one.refs[1 - k].entity))
                        return Refused{"Select also the line or arc that the spline goes on from"};
                    rule("tangent", {{copies[one.refs[k].entity], Spot::whole}, {copies[one.refs[1 - k].entity], Spot::whole}});
                }
    if (!settle(out, out.entities) || out.removed > 0)
        return Refused{"The rules of this sketch don't allow a mirror image here"};
    return out;
}

} // namespace sketch
