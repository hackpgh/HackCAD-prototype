/**
 * @file
 * What of the scene is under a pixel of a view, or in a rectangle of it.
 */
#include "scene_inside.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace render {

using namespace scene_inner;

namespace {

/** Whether a triangle and a rectangle on the screen have a point in common. */
bool overlap(const std::array<Vec2, 3> &triangle, const Rectangle &area) {
    const auto [left, right] = std::minmax({triangle[0].x, triangle[1].x, triangle[2].x});
    const auto [top, bottom] = std::minmax({triangle[0].y, triangle[1].y, triangle[2].y});
    if (left > area.to.x || right < area.from.x || top > area.to.y || bottom < area.from.y)
        return false;
    const std::array<Vec2, 4> corners{area.from, {area.to.x, area.from.y}, area.to, {area.from.x, area.to.y}};
    for (std::size_t i = 0; i < 3; ++i) {
        // A side of the triangle with the whole rectangle on its outer side keeps the two apart.
        const Vec2 a = triangle[i], side = triangle[(i + 1) % 3] - a, third = triangle[(i + 2) % 3] - a;
        const double inner = side.x * third.y - side.y * third.x;
        const auto outside = [&](const Vec2 &p) { return (side.x * (p.y - a.y) - side.y * (p.x - a.x)) * inner < 0; };
        if (inner != 0 && std::all_of(corners.begin(), corners.end(), outside))
            return false;
    }
    return true;
}

/** Whether something of a body can be seen within `reach` of a pixel: false saves looking at each of its points. */
bool can_reach(const Placed &body, const Camera &camera, const Size &size, const Vec2 &at, double reach) {
    Vec2 low{ENDLESS, ENDLESS}, high{-ENDLESS, -ENDLESS};
    for (int i = 0; i < 8; ++i) {
        const Projected seen = camera.project(body.at.point(corner_of_box(body->bounds, i)), size);
        if (camera.perspective && seen.depth <= 0)
            return true;
        low = {std::min(low.x, seen.at.x), std::min(low.y, seen.at.y)};
        high = {std::max(high.x, seen.at.x), std::max(high.y, seen.at.y)};
    }
    return at.x >= low.x - reach && at.x <= high.x + reach && at.y >= low.y - reach && at.y <= high.y + reach;
}

/**
 * Calls `visit` with every body that has something within reach of a pixel, and with a test of whether the cut hides a point:
 * what the searches for vertices and for edges near the pointer have in common.
 */
template <typename Visit>
void each_within_reach(const std::map<std::string, Placed> &bodies, const Slice *slice, const Camera &camera, const Size &size,
                       const Vec2 &at, double reach, const Visit &visit) {
    const auto hides = [slice](const Vec3 &point) { return slice && slice->cut.hides(point); };
    for (const auto &[id, body] : bodies)
        if (can_reach(body, camera, size, at, reach))
            visit(id, body, hides);
}

} // namespace

/** A vertex or an edge that is within reach of the pointer. */
struct Scene::Candidate {
    double distance, depth;
    const std::string *body;
    std::uint32_t number;
    Vec3 point;
    bool operator<(const Candidate &other) const {
        // Edges that end under the pointer are equally near but for rounding; then the nearer to the eye counts.
        return std::abs(distance - other.distance) > 0.01 ? distance < other.distance : depth < other.depth;
    }
};

std::vector<Scene::Candidate> Scene::corners_near(const Camera &camera, const Size &size, const Vec2 &at, double reach) const {
    std::vector<Candidate> candidates;
    each_within_reach(bodies_, slice(), camera, size, at, reach, [&](const std::string &id, const Placed &body, const auto &hides) {
        for (std::uint32_t i = 0; i < body->corners.size(); ++i) {
            const Vec3 corner = body.at.point(body->corners[i]);
            if (hides(corner))
                continue;
            const Projected p = camera.project(corner, size);
            if (camera.perspective && p.depth <= 0)
                continue;
            if (const double distance = length(p.at - at); distance <= reach)
                candidates.push_back({distance, p.depth, &id, i + 1, corner});
        }
    });
    return candidates;
}

std::vector<Scene::Candidate> Scene::edges_near(const Camera &camera, const Size &size, const Vec2 &at, double reach) const {
    const Slice *const slice = this->slice();
    std::vector<Candidate> candidates;
    each_within_reach(bodies_, slice, camera, size, at, reach, [&](const std::string &id, const Placed &body, const auto &hides) {
        for (std::uint32_t edge = 1; edge < body->edges.size(); ++edge) {
            Candidate nearest_piece{ENDLESS, 0, &id, edge, {}};
            for (std::uint32_t i = body->edges[edge].first; i < body->edges[edge].first + body->edges[edge].count; ++i) {
                Vec3 a = body.at.point(vec(body->segments[i].from)), b = body.at.point(vec(body->segments[i].to));
                if (hides(a) && hides(b))
                    continue;
                if (hides(a) || hides(b)) { // only the part behind the cut
                    const double before = slice->cut.ahead(a), after = slice->cut.ahead(b);
                    (before > 0 ? a : b) = a + (b - a) * (before / (before - after));
                }
                Projected from = camera.project(a, size), to = camera.project(b, size);
                if (camera.perspective) { // only the part in front of the eye
                    const double closest = camera.height * 1e-6;
                    if (from.depth < closest && to.depth < closest)
                        continue;
                    if (from.depth < closest || to.depth < closest) {
                        const Vec3 cut = a + (b - a) * ((closest - from.depth) / (to.depth - from.depth));
                        (from.depth < closest ? a : b) = cut;
                        (from.depth < closest ? from : to) = camera.project(cut, size);
                    }
                }
                const Vec2 along = to.at - from.at;
                const double squared = dot(along, along);
                const double s = squared > 0 ? std::clamp(dot(at - from.at, along) / squared, 0.0, 1.0) : 0;
                const double distance = length(from.at + along * s - at);
                if (distance > reach || distance >= nearest_piece.distance)
                    continue;
                // Halfway on the screen is not halfway in space when one end is farther away.
                const double t = camera.perspective ? s * from.depth / (s * from.depth + (1 - s) * to.depth) : s;
                nearest_piece = {distance, from.depth + (to.depth - from.depth) * t, &id, edge, a + (b - a) * t};
            }
            if (nearest_piece.distance <= reach)
                candidates.push_back(nearest_piece);
        }
    });
    return candidates;
}

std::optional<Hit> Scene::pick_seen(const Camera &camera, const Size &size, const Vec2 &at, double reach,
                                    const std::set<std::string> &without) const {
    // Whether nothing is in front of a point, but for what is within a pixel and a half of it.
    const auto seen = [&](const Candidate &c) {
        const Ray ray = camera.ray(camera.project(c.point, size).at, size);
        const double distance = dot(c.point - ray.from, ray.direction) - 1.5 * camera.pixel(c.point, size);
        return !nearest(ray, distance, without).body;
    };
    const auto first_seen = [&](std::vector<Candidate> candidates) -> std::optional<Candidate> {
        std::erase_if(candidates, [&](const Candidate &c) { return without.contains(*c.body); });
        std::sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b) {
            return std::pair(a.distance, a.depth) < std::pair(b.distance, b.depth);
        });
        std::optional<Candidate> best;
        for (const Candidate &c : candidates) {
            if (best && c.distance > best->distance + 0.01)
                break;
            if ((!best || c < *best) && seen(c))
                best = c;
        }
        return best;
    };
    const Ray ray = camera.ray(at, size);
    const Found face = nearest(ray, ENDLESS, without);
    const auto edges = edges_near(camera, size, at, reach);
    // On a narrow face the edges and corners get at most a third of it from each side: the middle third is the face, else nothing could find it.
    const auto room = [&]() -> double {
        const auto first = face.body && !face.is_cut ? first_seen(edges) : std::nullopt;
        if (!first || first->distance < 0.01) // exactly on it
            return reach;
        const Vec2 to_first = camera.project(first->point, size).at - at;
        auto others = edges_near(camera, size, at, 3 * reach);
        std::erase_if(others, [&](const Candidate &c) {
            const Vec2 to_other = camera.project(c.point, size).at - at;
            return dot(to_first, to_other) >= -0.7 * length(to_first) * length(to_other); // not on the other side
        });
        const auto second = first_seen(std::move(others));
        return second ? std::min(reach, (first->distance + second->distance) / 3) : reach;
    }();
    if (const auto best = first_seen(corners_near(camera, size, at, room)))
        return Hit{{*best->body, Kind::vertex, best->number}, best->point};
    if (const auto best = first_seen(edges); best && best->distance <= room)
        return Hit{{*best->body, Kind::edge, best->number}, best->point};
    if (!face.body || face.is_cut)
        return std::nullopt;
    return Hit{{*face.body, Kind::face, face.face}, ray.from + ray.direction * face.distance};
}

std::optional<Hit> Scene::pick(const Camera &camera, const Size &size, const Vec2 &at, double reach) const {
    if (through_.all) {
        auto hits = pick_all(camera, size, at, reach);
        return hits.empty() ? std::nullopt : std::optional(std::move(hits.front()));
    }
    if (!through_.faint.empty())
        if (auto behind = pick_seen(camera, size, at, reach, through_.faint); behind && through_.behind.contains(behind->item.body))
            return behind;
    return pick_seen(camera, size, at, reach, {});
}

std::vector<Hit> Scene::pick_all(const Camera &camera, const Size &size, const Vec2 &at, double reach) const {
    std::vector<Hit> hits;
    const auto add = [&hits](std::vector<Candidate> candidates, Kind kind) {
        std::stable_sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b) {
            return std::pair(std::round(a.distance * 10), a.depth) < std::pair(std::round(b.distance * 10), b.depth);
        });
        for (const Candidate &c : candidates)
            hits.push_back({{*c.body, kind, c.number}, c.point});
    };
    add(corners_near(camera, size, at, reach), Kind::vertex);
    add(edges_near(camera, size, at, reach), Kind::edge);

    const Slice *const slice = this->slice();
    const Ray whole = camera.ray(at, size);
    struct Crossing {
        double distance;
        const std::string *body;
        std::uint32_t face;
        bool looks_away;
    };
    std::vector<Crossing> crossings;
    for (const auto &[id, placed] : bodies_) {
        const Body &body = *placed;
        const Ray ray{placed.at.back(whole.from), placed.at.unturned(whole.direction)}; // as the mesh has it, at the same distances
        const BoxAim to_box(ray);
        const auto &boxes = body.tree().nodes;
        if (boxes.empty() || to_box.enter(boxes[0].low, boxes[0].high, 0, ENDLESS) == ENDLESS)
            continue; // most bodies of a large assembly end here
        const TriangleAim to_triangle(ray);
        body.walk(
            [&](const Bounds &box) {
                const double low[]{box.low.x, box.low.y, box.low.z}, high[]{box.high.x, box.high.y, box.high.z};
                return to_box.enter(low, high, 0, ENDLESS) != ENDLESS;
            },
            [&](std::uint32_t triangle) {
                const auto corner = [&](std::uint32_t k) -> const Body::Vertex & { return body.vertices[body.triangles[triangle + k]]; };
                const double distance = to_triangle.meet(corner(0).position, corner(1).position, corner(2).position);
                if (distance == ENDLESS || (slice && slice->cut.hides(whole.from + whole.direction * distance)))
                    return false;
                const Vec3 outwards = vec(corner(0).normal) + vec(corner(1).normal) + vec(corner(2).normal);
                crossings.push_back({distance, &id, face_at(body, triangle), dot(outwards, ray.direction) > 0});
                return false;
            });
    }
    std::ranges::stable_sort(crossings, {}, &Crossing::distance);
    std::set<const std::string *> entered;
    for (const Crossing &c : crossings) {
        if (!c.looks_away)
            entered.insert(c.body);
        else if (entered.contains(c.body))
            continue; // the back of what is in front, as if from inside
        const Item item{*c.body, Kind::face, c.face};
        if (std::ranges::none_of(hits, [&](const Hit &hit) { return hit.item == item; })) // a round face may be met twice
            hits.push_back({item, whole.from + whole.direction * c.distance});
    }
    return hits;
}

namespace {

/** What a rectangle on the screen holds of a mesh, or of what a cut leaves of it. */
struct Held {
    bool any = false;        ///< A part of it is in the rectangle; looked for only with `crossed`.
    bool all = true;         ///< No part of it is outside.
    bool has_points = false; ///< The cut leaves something.
};

void hold(Held &held, const Placed &placed, const Camera &camera, const Size &size, const Rectangle &area, const Cut *cut, bool crossed) {
    const Body &body = *placed;
    std::vector<std::optional<Vec2>> points; // nothing for those behind the eye
    std::vector<Vec3> places;
    const auto on_screen = [&](const Vec3 &at) {
        const Projected p = camera.project(at, size);
        return camera.perspective && p.depth <= 0 ? std::nullopt : std::optional(p.at);
    };
    for (const auto &vertex : body.vertices) {
        const Vec3 at = places.emplace_back(placed.at.point(vec(vertex.position)));
        const auto p = points.emplace_back(on_screen(at));
        if (cut && cut->hides(at))
            continue;
        held.has_points = true;
        held.all = held.all && p && p->x >= area.from.x && p->x <= area.to.x && p->y >= area.from.y && p->y <= area.to.y;
    }
    for (std::size_t i = 0; crossed && !held.any && i < body.triangles.size(); i += 3) {
        const std::array corner{places[body.triangles[i]], places[body.triangles[i + 1]], places[body.triangles[i + 2]]};
        std::vector<std::optional<Vec2>> left; // of the triangle: up to four corners
        for (std::size_t k = 0; k < 3; ++k) {
            const std::size_t next = (k + 1) % 3;
            if (!cut || !cut->hides(corner[k]))
                left.push_back(points[body.triangles[i + k]]);
            if (cut && cut->hides(corner[k]) != cut->hides(corner[next])) {
                const double before = cut->ahead(corner[k]), after = cut->ahead(corner[next]);
                left.push_back(on_screen(corner[k] + (corner[next] - corner[k]) * (before / (before - after))));
            }
        }
        for (std::size_t k = 1; k + 1 < left.size(); ++k)
            held.any = held.any || (left[0] && left[k] && left[k + 1] && overlap({*left[0], *left[k], *left[k + 1]}, area));
    }
}

} // namespace

std::vector<Item> Scene::inside(const Camera &camera, const Size &size, const Rectangle &area, bool crossed) const {
    std::vector<Item> found;
    const Slice *const slice = this->slice();
    for (const auto &[id, body] : bodies_) {
        Held held;
        hold(held, body, camera, size, area, slice ? &slice->cut : nullptr, crossed);
        if (slice)
            if (const auto face = slice->caps.find(id); face != slice->caps.end())
                hold(held, face->second, camera, size, area, nullptr, crossed);
        if (held.has_points && (held.all || held.any))
            found.push_back({id, Kind::body, 0});
    }
    return found;
}

} // namespace render
