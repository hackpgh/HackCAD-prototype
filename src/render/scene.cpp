#include "scene.h"

#include "cut.h"
#include "scene_inside.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace render {

using namespace scene_inner;

std::array<Vec3, 8> corners_of(const Placed &placed) {
    std::array<Vec3, 8> corners;
    for (int i = 0; i < 8; ++i)
        corners[i] = placed.at.point(corner_of_box(placed->bounds, i));
    return corners;
}

Bounds box_of(const Placed &placed) {
    if (placed.at.stays())
        return placed->bounds;
    Bounds box = NOTHING;
    for (const Vec3 &corner : corners_of(placed))
        widen(box, corner);
    return box;
}

std::shared_ptr<const Body> moved(const Body &body, const Placement &at) {
    const auto add = [](std::vector<float> &to, const Vec3 &p) {
        for (const double number : {p.x, p.y, p.z})
            to.push_back(static_cast<float>(number));
    };
    std::vector<float> positions, normals, lines;
    positions.reserve(body.vertices.size() * 3);
    normals.reserve(body.vertices.size() * 3);
    for (const auto &vertex : body.vertices) {
        add(positions, at.point(vec(vertex.position)));
        add(normals, at.turned(vec(vertex.normal)));
    }
    std::vector<std::uint32_t> triangle_faces(body.triangles.size() / 3, 1);
    for (std::uint32_t face = 1; face < body.faces.size(); ++face)
        std::fill_n(triangle_faces.begin() + body.faces[face].first / 3, body.faces[face].count / 3, face);
    std::vector<std::uint32_t> starts{0}, edges;
    for (std::uint32_t edge = 1; edge < body.edges.size(); ++edge) {
        const Range &pieces = body.edges[edge];
        if (pieces.count == 0)
            continue;
        add(lines, at.point(vec(body.segments[pieces.first].from)));
        for (std::uint32_t i = pieces.first; i < pieces.first + pieces.count; ++i)
            add(lines, at.point(vec(body.segments[i].to)));
        starts.push_back(static_cast<std::uint32_t>(lines.size() / 3));
        edges.push_back(edge);
    }
    return std::make_shared<const Body>(hc_mesh{body.vertices.size(), positions.data(), normals.data(), triangle_faces.size(),
                                                body.triangles.data(), triangle_faces.data(), edges.size(), starts.data(), edges.data(),
                                                lines.data()});
}

std::optional<Vec3> Scene::nearest_point(std::string_view id, const Camera &camera, const Size &size, const Vec2 &at, double reach) const {
    const auto entry = bodies_.find(std::string(id));
    if (entry == bodies_.end())
        return std::nullopt;
    const Placed &body = entry->second;
    const Slice *const slice = this->slice();
    const auto hides = [slice](const Vec3 &point) { return slice && slice->cut.hides(point); };
    constexpr double SAME = 1e-6; // of a pixel, squared
    std::optional<Vec3> found;
    double nearest = reach * reach, depth = 0;
    for (const auto &vertex : body->vertices) {
        const Vec3 point = body.at.point(vec(vertex.position));
        if (hides(point))
            continue;
        const auto seen = camera.project(point, size);
        if (camera.perspective && seen.depth <= 0)
            continue; // behind the eye
        const double x = seen.at.x - at.x, y = seen.at.y - at.y, away = x * x + y * y;
        if (away > nearest + SAME || (found && away > nearest - SAME && seen.depth >= depth))
            continue;
        found = point;
        nearest = std::min(nearest, away);
        depth = seen.depth;
    }
    return found;
}

const Body *Scene::find(std::string_view id) const {
    const auto found = bodies_.find(std::string(id));
    return found == bodies_.end() ? nullptr : found->second.body.get();
}

bool Scene::has(const Item &item) const {
    const Body *body = find(item.body);
    if (!body)
        return false;
    switch (item.kind) {
    case Kind::face:
        return item.number < body->faces.size() && body->faces[item.number].count > 0;
    case Kind::edge:
        return item.number < body->edges.size() && body->edges[item.number].count > 0;
    case Kind::vertex:
        return item.number >= 1 && item.number <= body->corners.size();
    case Kind::body:
        return true;
    }
    return false;
}

std::optional<Bounds> Scene::bounds() const {
    if (bodies_.empty())
        return std::nullopt;
    Bounds all = NOTHING;
    for (const auto &[id, body] : bodies_) {
        const Bounds box = box_of(body);
        widen(all, box.low);
        widen(all, box.high);
    }
    return all;
}

void Scene::set_cut(const std::optional<Cut> &cut) {
    if (cut == cut_)
        return;
    cut_ = cut;
    slice_.reset();
}

const Slice *Scene::slice() const {
    if (slice_)
        return slice_->get();
    slice_.emplace();
    if (!cut_)
        return nullptr;
    // Which sides of the plane the corners of the box around a body are on: the first one behind it, the second one in front.
    const auto sides = [&](const Placed &body) {
        std::pair on{false, false};
        for (int i = 0; i < 8; ++i)
            (cut_->hides(body.at.point(corner_of_box(body->bounds, i))) ? on.second : on.first) = true;
        return on;
    };
    // A body that ends in the plane is not cut: Cut::through() has its face a thousandth of a millimetre in front.
    constexpr double IN_PLANE = 2e-3;
    bool behind = false, ahead = false;
    for (const auto &[id, body] : bodies_) {
        const Cut plane = body.at.back(*cut_);
        for (const auto &vertex : body->vertices) {
            const double at = plane.ahead(vec(vertex.position));
            behind = behind || at < -IN_PLANE;
            ahead = ahead || at > IN_PLANE;
            if (behind && ahead)
                break;
        }
    }
    if (!behind || !ahead)
        return nullptr;
    auto made = std::make_shared<Slice>(Slice{*cut_, {}});
    for (const auto &[id, body] : bodies_)
        if (sides(body) == std::pair(true, true))
            if (auto face = cap(*body, body.at.back(*cut_)))
                made->caps.emplace(id, Placed{std::move(face), body.at});
    slice_ = std::move(made);
    return slice_->get();
}

void Scene::share_slice(const Scene &full) {
    full.slice();
    cut_ = full.cut_;
    slice_ = full.slice_;
}

/** Looks for the nearest face along a ray that is nearer than `limit`. */
Scene::Found Scene::nearest(const Ray &whole, double limit, const std::set<std::string> &without) const {
    Found found;
    found.distance = limit;
    struct Open {
        std::uint32_t node;
        double begins;
    };
    std::vector<Open> open; // boxes that the ray meets
    const auto look_in = [&](const std::string &id, const Placed &placed, double begin, bool is_cut) {
        const Body &body = *placed;
        const Ray ray{placed.at.back(whole.from), placed.at.unturned(whole.direction)}; // as the mesh has it, at the same distances
        const BoxAim to_box(ray);
        const auto &tree = body.tree();
        if (tree.nodes.empty())
            return;
        const auto add = [&](const Open &box) {
            if (box.begins != ENDLESS)
                open.push_back(box);
        };
        const auto box = [&](std::uint32_t node) {
            return Open{node, to_box.enter(tree.nodes[node].low, tree.nodes[node].high, begin, found.distance)};
        };
        add(box(0));
        if (open.empty())
            return;
        const TriangleAim to_triangle(ray);
        while (!open.empty()) {
            const auto [at, begins] = open.back();
            open.pop_back();
            if (begins > found.distance)
                continue; // a nearer face has been found since
            const auto &node = tree.nodes[at];
            if (node.count == 0) {
                const Open first = box(at + 1), second = box(node.first);
                const bool second_nearer = second.begins < first.begins;
                add(second_nearer ? first : second); // the nearer one comes first, from the end of the list
                add(second_nearer ? second : first);
                continue;
            }
            for (std::uint32_t i = node.first; i < node.first + node.count; ++i) {
                const std::uint32_t triangle = tree.order[i] * 3;
                const auto corner = [&](std::uint32_t k) { return body.vertices[body.triangles[triangle + k]].position; };
                const double distance = to_triangle.meet(corner(0), corner(1), corner(2));
                if (distance >= found.distance || distance < begin)
                    continue;
                found = {&id, face_at(body, triangle), distance, is_cut};
            }
        }
    };
    const Slice *const slice = this->slice();
    // Only the part of the ray behind the plane of the cut meets the bodies.
    double begin = 0, end = limit;
    if (slice) {
        const double ahead = slice->cut.ahead(whole.from), along = dot(slice->cut.normal, whole.direction);
        if (along < 0)
            begin = std::max(begin, -ahead / along);
        else if (along > 0)
            end = std::min(end, -ahead / along);
        else if (ahead > 0)
            return found;
    }
    found.distance = end;
    if (begin < end)
        for (const auto &[id, body] : bodies_)
            if (!without.contains(id))
                look_in(id, body, begin, false);
    if (!found.body)
        found.distance = limit;
    if (slice)
        for (const auto &[id, face] : slice->caps)
            if (!without.contains(id))
                look_in(id, face, 0, true);
    return found;
}

std::optional<double> Scene::first_along(const Ray &ray, double limit) const {
    const Found found = nearest(ray, limit);
    return found.body ? std::optional(found.distance) : std::nullopt;
}

std::optional<Vec3> Scene::surface(const Camera &camera, const Size &size, const Vec2 &at) const {
    const Ray ray = camera.ray(at, size);
    const Found found = nearest(ray, ENDLESS);
    if (!found.body)
        return std::nullopt;
    return ray.from + ray.direction * found.distance;
}

std::vector<Item> Scene::chain(const Item &edge) const {
    const Body *body = find(edge.body);
    if (!body || edge.kind != Kind::edge || !has(edge))
        return {};
    std::vector<std::uint32_t> chain{edge.number};
    for (std::size_t i = 0; i < chain.size(); ++i) {
        for (const auto &end : body->ends) {
            if (end.edge != chain[i])
                continue;
            for (const auto &other : body->ends) {
                // Going on straight: the other edge leaves the corner the opposite way, within 2 degrees.
                if (other.corner == end.corner && other.edge != end.edge && dot(other.direction, end.direction) < -0.99939 &&
                    std::find(chain.begin(), chain.end(), other.edge) == chain.end())
                    chain.push_back(other.edge);
            }
        }
    }
    std::sort(chain.begin(), chain.end());
    std::vector<Item> items;
    for (const std::uint32_t number : chain)
        items.push_back({edge.body, Kind::edge, number});
    return items;
}

} // namespace render
