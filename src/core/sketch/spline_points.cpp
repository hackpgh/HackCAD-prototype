// Points of a spline that are added and taken away (R-SKT-012 C4).
#include "core/sketch/edit.h"
#include "core/sketch/pattern.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

namespace sketch {
namespace {

Vec place_of(const Sketch &sketch, const std::string &point) { return vec(*position(sketch, {point, Spot::whole})); }

} // namespace

Edit add_point(const Sketch &sketch, const Ask &ask) {
    if (ask.entities.size() != 1 || ask.points.size() != 1 || sketch.find(ask.entities[0])->kind != Kind::spline)
        return Refused{"Point at a spline to add a point to it"};
    const auto &spline = *sketch.find(ask.entities[0]);
    if (spline.copied)
        return Refused{COPY_STAYS};
    const auto curves = curves_of(sketch, spline);
    std::size_t best = 0;
    double least = INFINITY;
    Vec at;
    for (std::size_t i = 0; i < curves.size(); ++i) {
        const auto nearby = curves[i].at(curves[i].nearest(ask.points[0]));
        if (const double away = length(nearby - ask.points[0]); away < least) {
            least = away;
            best = i;
            at = nearby;
        }
    }
    for (const auto &id : spline.through)
        if (length(place_of(sketch, id) - at) <= 1e-6)
            return Refused{"The spline has a point here already"};
    if (curves.empty())
        return Refused{"This spline has no length"};
    // The piece runs between two of the points; points that lie on each other have none.
    std::size_t after = 0;
    while (after + 2 < spline.through.size() && length(place_of(sketch, spline.through[after]) - curves[best].middle) > 1e-9)
        ++after;
    Edited out{sketch};
    const auto point = new_entity(out.sketch, Kind::point);
    out.sketch.entities.push_back({point, Kind::point, {at.x, at.y}});
    for (auto &entity : out.sketch.entities)
        if (entity.id == spline.id)
            entity.through.insert(entity.through.begin() + static_cast<std::ptrdiff_t>(after + 1), point);
    out.entities = {point, spline.id};
    return out;
}

Edit remove_point(const Sketch &sketch, const Ask &ask) {
    const auto spline = std::find_if(sketch.entities.begin(), sketch.entities.end(), [&](const Entity &entity) {
        return ask.entities.size() == 1 && std::find(entity.through.begin(), entity.through.end(), ask.entities[0]) != entity.through.end();
    });
    if (spline == sketch.entities.end())
        return Refused{"Select a point of a spline to take it away"};
    if (spline->copied)
        return Refused{COPY_STAYS};
    auto left = spline->through;
    const bool closed = left.front() == left.back();
    if (closed)
        left.pop_back();
    if (left.size() <= (closed ? 3U : 2U))
        return Refused{closed ? "A closed spline needs at least three points" : "A spline needs at least two points"};
    std::erase(left, ask.entities[0]);
    if (closed)
        left.push_back(left.front());
    Edited out{sketch};
    for (auto &entity : out.sketch.entities)
        if (entity.id == spline->id)
            entity.through = left;
    out.entities = {spline->id};
    drop(out, ask.entities);
    if (!settle(out, {spline->id}))
        return Refused{"The rules of this sketch need this point"};
    return out;
}

} // namespace sketch
