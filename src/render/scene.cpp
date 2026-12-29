#include "scene.h"

#include "cut.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace render {
namespace {

constexpr double ENDLESS = std::numeric_limits<double>::infinity();

Vec3 vec(const float *p) { return {p[0], p[1], p[2]}; }

/** The exact place of a point of a mesh. Points of an edge have the same numbers as those of the faces beside it. */
struct Place {
    std::uint32_t x, y, z;
    explicit Place(const float *p)
        : x(std::bit_cast<std::uint32_t>(p[0] + 0.0F)), y(std::bit_cast<std::uint32_t>(p[1] + 0.0F)),
          z(std::bit_cast<std::uint32_t>(p[2] + 0.0F)) {} // + 0 makes -0 the same as 0
    bool operator==(const Place &) const = default;
};

struct PlaceHash {
    std::size_t operator()(const Place &p) const {
        std::uint64_t h = p.x * 0x9E3779B97F4A7C15ULL;
        h = (h ^ (h >> 32) ^ p.y) * 0xC2B2AE3D27D4EB4FULL;
        h = (h ^ (h >> 29) ^ p.z) * 0x165667B19E3779F9ULL;
        return static_cast<std::size_t>(h ^ (h >> 32));
    }
};

/**
 * The direction in which a line of points leaves its first one. For an arc, the first piece turns away from the true
 * direction by the angle in which the next two points see each other.
 */
Vec3 leaving(const Vec3 &first, const Vec3 &second, const std::optional<Vec3> &third) {
    const Vec3 piece = normalized(second - first);
    if (!third)
        return piece;
    const Vec3 to_first = normalized(first - *third), to_second = normalized(second - *third);
    const Vec3 side = normalized(piece - to_first * dot(piece, to_first)); // in the plane of the three, away from the chord
    const double sine = length(cross(to_first, to_second)), cosine = dot(to_first, to_second);
    const Vec3 across = normalized(side - piece * dot(side, piece));
    return normalized(piece * cosine + across * sine);
}

double part(const Vec3 &v, int axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }

void widen(Bounds &bounds, const Vec3 &p) {
    bounds.low = {std::min(bounds.low.x, p.x), std::min(bounds.low.y, p.y), std::min(bounds.low.z, p.z)};
    bounds.high = {std::max(bounds.high.x, p.x), std::max(bounds.high.y, p.y), std::max(bounds.high.z, p.z)};
}

constexpr Bounds NOTHING{{ENDLESS, ENDLESS, ENDLESS}, {-ENDLESS, -ENDLESS, -ENDLESS}};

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

} // namespace

/** Boxes in boxes around the triangles, so that a ray has to look at few of them. */
struct Body::Tree {
    /** A box; the triangles in it, or the two boxes it consists of. */
    struct Node {
        float low[3], high[3];
        std::uint32_t first = 0, count = 0; ///< Without a count: the second box; the first one follows this node.
    };
    static constexpr std::uint32_t FEW = 6;

    std::vector<Node> nodes;
    std::vector<std::uint32_t> order; // of the triangles

    explicit Tree(const Body &body) : order(body.triangles.size() / 3) {
        std::iota(order.begin(), order.end(), 0U);
        std::vector<Vec3> middles(order.size());
        std::vector<Bounds> boxes(order.size(), NOTHING);
        for (std::size_t t = 0; t < order.size(); ++t) {
            for (std::size_t k = 0; k < 3; ++k)
                widen(boxes[t], vec(body.vertices[body.triangles[t * 3 + k]].position));
            middles[t] = (boxes[t].low + boxes[t].high) * 0.5;
        }
        nodes.reserve(order.size());
        if (!order.empty())
            build(0, static_cast<std::uint32_t>(order.size()), middles, boxes);
    }

    void build(std::uint32_t first, std::uint32_t count, const std::vector<Vec3> &middles, const std::vector<Bounds> &boxes) {
        Bounds box = NOTHING, spread = NOTHING;
        for (std::uint32_t i = first; i < first + count; ++i) {
            widen(box, boxes[order[i]].low);
            widen(box, boxes[order[i]].high);
            widen(spread, middles[order[i]]);
        }
        const std::size_t here = nodes.size();
        Node node{};
        for (int axis = 0; axis < 3; ++axis) {
            node.low[axis] = static_cast<float>(part(box.low, axis)); // exact: they were floats
            node.high[axis] = static_cast<float>(part(box.high, axis));
        }
        node.first = first;
        node.count = count;
        nodes.push_back(node);
        if (count <= FEW)
            return;
        const Vec3 sides = spread.high - spread.low;
        const int axis = sides.x >= sides.y && sides.x >= sides.z ? 0 : sides.y >= sides.z ? 1 : 2;
        const double cut = (part(spread.low, axis) + part(spread.high, axis)) / 2;
        const auto begin = order.begin() + first, end = begin + count;
        auto middle = std::partition(begin, end, [&](std::uint32_t t) { return part(middles[t], axis) < cut; });
        // When nearly all are on one side, halves keep the tree flat.
        if (std::min(middle - begin, end - middle) < static_cast<std::ptrdiff_t>(count / 16)) {
            middle = begin + count / 2;
            std::nth_element(begin, middle, end, [&](std::uint32_t a, std::uint32_t b) {
                return part(middles[a], axis) < part(middles[b], axis);
            });
        }
        const auto left = static_cast<std::uint32_t>(middle - begin);
        nodes[here].count = 0;
        build(first, left, middles, boxes);
        nodes[here].first = static_cast<std::uint32_t>(nodes.size());
        build(first + left, count - left, middles, boxes);
    }
};

namespace {

/** How far along a ray, from `begin` on, a box begins, or infinity when the ray misses it or reaches it after `limit`. */
double enter(const float *low, const float *high, const Vec3 &from, const Vec3 &inverse, double begin, double limit) {
    double end = limit;
    for (int axis = 0; axis < 3; ++axis) {
        const double a = (low[axis] - part(from, axis)) * part(inverse, axis);
        const double b = (high[axis] - part(from, axis)) * part(inverse, axis);
        begin = std::fmax(begin, std::fmin(a, b)); // fmin and fmax leave out the NaN of a ray along the side of a box
        end = std::fmin(end, std::fmax(a, b));
    }
    return begin <= end ? begin : ENDLESS;
}

} // namespace

Body::Body(const hc_mesh &mesh) : bounds(NOTHING) {
    vertices.resize(mesh.point_count);
    for (std::size_t i = 0; i < mesh.point_count; ++i) {
        std::copy_n(mesh.positions + i * 3, 3, vertices[i].position);
        std::copy_n(mesh.normals + i * 3, 3, vertices[i].normal);
        widen(bounds, vec(vertices[i].position));
    }

    // Triangles by face, with a counting sort.
    std::uint32_t last_face = 0, last_edge = 0;
    for (std::size_t t = 0; t < mesh.triangle_count; ++t)
        last_face = std::max(last_face, mesh.triangle_faces[t]);
    for (std::size_t l = 0; l < mesh.line_count; ++l)
        last_edge = std::max(last_edge, mesh.line_edges[l]);
    faces.resize(last_face + std::size_t{1});
    for (std::size_t t = 0; t < mesh.triangle_count; ++t)
        faces[mesh.triangle_faces[t]].count += 3;
    for (std::size_t f = 1; f < faces.size(); ++f)
        faces[f].first = faces[f - 1].first + faces[f - 1].count;
    triangles.resize(mesh.triangle_count * 3);
    std::vector<std::uint32_t> filled(faces.size());
    for (std::size_t t = 0; t < mesh.triangle_count; ++t) {
        const std::uint32_t face = mesh.triangle_faces[t];
        std::copy_n(mesh.triangles + t * 3, 3, triangles.begin() + faces[face].first + filled[face]);
        filled[face] += 3;
    }

    // Which faces are beside an edge: a piece of the edge is a side of one of their triangles.
    std::unordered_map<Place, std::uint32_t, PlaceHash> on_edges;
    const std::size_t line_points = mesh.line_count ? mesh.line_starts[mesh.line_count] : 0;
    on_edges.reserve(line_points);
    for (std::size_t i = 0; i < line_points; ++i)
        on_edges.emplace(Place(mesh.line_positions + i * 3), static_cast<std::uint32_t>(on_edges.size() + 1));
    const auto place_of = [&](const float *point) {
        const auto found = on_edges.find(Place(point));
        return found == on_edges.end() ? 0U : found->second;
    };
    std::vector<std::uint32_t> places(vertices.size());
    if (!on_edges.empty())
        std::transform(vertices.begin(), vertices.end(), places.begin(), [&](const Vertex &v) { return place_of(v.position); });
    const auto side = [](std::uint32_t a, std::uint32_t b) { return std::uint64_t{std::min(a, b)} << 32 | std::max(a, b); };
    std::unordered_multimap<std::uint64_t, std::uint32_t> sides;
    for (std::uint32_t face = 1; face < faces.size(); ++face) {
        for (std::uint32_t i = faces[face].first; i < faces[face].first + faces[face].count; i += 3) {
            for (std::uint32_t k = 0; k < 3; ++k) {
                const std::uint32_t a = places[triangles[i + k]], b = places[triangles[i + (k + 1) % 3]];
                if (a && b)
                    sides.emplace(side(a, b), face);
            }
        }
    }

    face_edges.resize(faces.size());
    edges.resize(last_edge + std::size_t{1});
    std::vector<std::size_t> line_of(edges.size(), mesh.line_count);
    for (std::size_t l = 0; l < mesh.line_count; ++l)
        line_of[mesh.line_edges[l]] = l;
    std::unordered_map<Place, std::uint32_t, PlaceHash> corner_of;
    for (std::uint32_t edge = 1; edge < edges.size(); ++edge) {
        edges[edge].first = static_cast<std::uint32_t>(segments.size());
        if (line_of[edge] == mesh.line_count)
            continue;
        const std::size_t first = mesh.line_starts[line_of[edge]], end = mesh.line_starts[line_of[edge] + 1];
        if (end < first + 2)
            continue;
        const auto at = [&](std::size_t i) { return mesh.line_positions + i * 3; };
        std::vector<std::uint32_t> beside;
        const auto [from, to] = sides.equal_range(side(place_of(at(first)), place_of(at(first + 1))));
        for (auto it = from; it != to; ++it)
            beside.push_back(it->second);
        if (beside.size() == 2 && beside[0] == beside[1])
            continue; // the seam where a round face closes on itself
        for (const std::uint32_t face : beside)
            face_edges[face].push_back(edge);

        // From the end that comes first in space, so that the dashes of edges which lie behind one another fall together.
        const bool isTurned = std::lexicographical_compare(at(end - 1), at(end - 1) + 3, at(first), at(first) + 3);
        const auto nth = [&](std::size_t i) { return at(isTurned ? end - 1 - i : first + i); };
        double along = 0;
        for (std::size_t i = 0; first + i + 1 < end; ++i) {
            Segment segment{};
            segment.start = static_cast<float>(along);
            along += length(vec(nth(i + 1)) - vec(nth(i)));
            std::copy_n(nth(i), 3, segment.from);
            std::copy_n(nth(i + 1), 3, segment.to);
            segments.push_back(segment);
            widen(bounds, vec(segment.from));
            widen(bounds, vec(segment.to));
        }
        edges[edge].count = static_cast<std::uint32_t>(segments.size()) - edges[edge].first;
        if (Place(at(first)) == Place(at(end - 1)))
            continue; // a closed edge has no ends
        for (const auto &[start, step] : {std::pair{first, std::ptrdiff_t{1}}, {end - 1, std::ptrdiff_t{-1}}}) {
            const auto point = [&](std::ptrdiff_t n) { return vec(at(static_cast<std::size_t>(static_cast<std::ptrdiff_t>(start) + n * step))); };
            const auto [corner, is_new] = corner_of.emplace(Place(at(start)), static_cast<std::uint32_t>(corners.size()));
            if (is_new)
                corners.push_back(point(0));
            ends.push_back({edge, corner->second, leaving(point(0), point(1), end - first > 2 ? std::optional(point(2)) : std::nullopt)});
        }
    }
    for (auto &around : face_edges) {
        std::sort(around.begin(), around.end());
        around.erase(std::unique(around.begin(), around.end()), around.end());
    }
    if (vertices.empty() && segments.empty())
        bounds = {};
}

Body::~Body() = default;

const Body::Tree &Body::tree() const {
    std::call_once(tree_made_, [this] { tree_ = std::make_unique<Tree>(*this); });
    return *tree_;
}

namespace {

/** One of the eight corners of a box. */
Vec3 corner_of_box(const Bounds &b, int i) {
    return {(i & 1) ? b.high.x : b.low.x, (i & 2) ? b.high.y : b.low.y, (i & 4) ? b.high.z : b.low.z};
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

} // namespace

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

bool Body::walk(const std::function<bool(const Bounds &)> &enters, const std::function<bool(std::uint32_t)> &take) const {
    const Tree &boxes = tree();
    std::vector<std::uint32_t> open;
    if (!boxes.nodes.empty())
        open.push_back(0);
    while (!open.empty()) {
        const std::uint32_t at = open.back();
        open.pop_back();
        const auto &node = boxes.nodes[at];
        if (!enters({vec(node.low), vec(node.high)}))
            continue;
        if (node.count == 0) {
            open.push_back(node.first);
            open.push_back(at + 1);
            continue;
        }
        for (std::uint32_t i = node.first; i < node.first + node.count; ++i)
            if (take(boxes.order[i] * 3))
                return true;
    }
    return false;
}

/** The nearest face along a ray. */
struct Scene::Found {
    const std::string *body = nullptr;
    std::uint32_t face = 0;
    double distance = ENDLESS;
    bool is_cut = false; ///< It is the cut face of the body.
};

namespace {

/** The face that a triangle belongs to, by its place in the list. */
std::uint32_t face_at(const Body &body, std::uint32_t triangle) {
    const auto face = std::upper_bound(body.faces.begin(), body.faces.end(), triangle,
                                       [](std::uint32_t t, const Range &r) { return t < r.first + r.count; });
    return static_cast<std::uint32_t>(face - body.faces.begin());
}

/** How far along a ray a triangle is; infinity when the ray misses it. */
double meet(const Ray &ray, const Vec3 &a, const Vec3 &b, const Vec3 &c) {
    const Vec3 ab = b - a, ac = c - a, p = cross(ray.direction, ac);
    const double determinant = dot(ab, p);
    if (determinant == 0)
        return ENDLESS;
    const Vec3 from = ray.from - a, q = cross(from, ab);
    const double u = dot(from, p) / determinant, v = dot(ray.direction, q) / determinant;
    constexpr double EDGE = -1e-9; // so that a ray does not slip through between two triangles
    if (u < EDGE || v < EDGE || u + v > 1 - EDGE)
        return ENDLESS;
    const double distance = dot(ac, q) / determinant;
    return distance > 0 ? distance : ENDLESS;
}

} // namespace

/** Looks for the nearest face along a ray that is nearer than `limit`. */
Scene::Found Scene::nearest(const Ray &whole, double limit, const std::set<std::string> &without) const {
    Found found;
    found.distance = limit;
    std::vector<std::uint32_t> open;
    const auto look_in = [&](const std::string &id, const Placed &placed, double begin, bool is_cut) {
        const Body &body = *placed;
        const Ray ray{placed.at.back(whole.from), placed.at.unturned(whole.direction)}; // as the mesh has it, at the same distances
        const Vec3 inverse{1 / ray.direction.x, 1 / ray.direction.y, 1 / ray.direction.z};
        const auto &tree = body.tree();
        if (tree.nodes.empty())
            return;
        open.assign(1, 0);
        while (!open.empty()) {
            const std::uint32_t at = open.back();
            open.pop_back();
            const auto &node = tree.nodes[at];
            if (enter(node.low, node.high, ray.from, inverse, begin, found.distance) == ENDLESS)
                continue;
            if (node.count == 0) {
                const std::uint32_t first = at + 1, second = node.first;
                const auto &a = tree.nodes[first], &b = tree.nodes[second];
                const bool second_nearer = enter(b.low, b.high, ray.from, inverse, begin, found.distance) <
                                           enter(a.low, a.high, ray.from, inverse, begin, found.distance);
                open.push_back(second_nearer ? first : second); // the nearer one comes first, from the end of the list
                open.push_back(second_nearer ? second : first);
                continue;
            }
            for (std::uint32_t i = node.first; i < node.first + node.count; ++i) {
                const std::uint32_t triangle = tree.order[i] * 3;
                const auto corner = [&](std::uint32_t k) { return vec(body.vertices[body.triangles[triangle + k]].position); };
                const double distance = meet(ray, corner(0), corner(1), corner(2));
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
    const Slice *const slice = this->slice();
    const auto hides = [slice](const Vec3 &point) { return slice && slice->cut.hides(point); };
    std::vector<Candidate> candidates;
    for (const auto &[id, body] : bodies_) {
        if (!can_reach(body, camera, size, at, reach))
            continue;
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
    }
    return candidates;
}

std::vector<Scene::Candidate> Scene::edges_near(const Camera &camera, const Size &size, const Vec2 &at, double reach) const {
    const Slice *const slice = this->slice();
    const auto hides = [slice](const Vec3 &point) { return slice && slice->cut.hides(point); };
    std::vector<Candidate> candidates;
    for (const auto &[id, body] : bodies_) {
        if (!can_reach(body, camera, size, at, reach))
            continue;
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
    }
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
    if (const auto best = first_seen(corners_near(camera, size, at, reach)))
        return Hit{{*best->body, Kind::vertex, best->number}, best->point};
    if (const auto best = first_seen(edges_near(camera, size, at, reach)))
        return Hit{{*best->body, Kind::edge, best->number}, best->point};
    const Ray ray = camera.ray(at, size);
    const Found face = nearest(ray, ENDLESS, without);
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
        const Vec3 inverse{1 / ray.direction.x, 1 / ray.direction.y, 1 / ray.direction.z};
        body.walk(
            [&](const Bounds &box) {
                const float low[]{static_cast<float>(box.low.x), static_cast<float>(box.low.y), static_cast<float>(box.low.z)};
                const float high[]{static_cast<float>(box.high.x), static_cast<float>(box.high.y), static_cast<float>(box.high.z)};
                return enter(low, high, ray.from, inverse, 0, ENDLESS) != ENDLESS;
            },
            [&](std::uint32_t triangle) {
                const auto corner = [&](std::uint32_t k) -> const Body::Vertex & { return body.vertices[body.triangles[triangle + k]]; };
                const double distance = meet(ray, vec(corner(0).position), vec(corner(1).position), vec(corner(2).position));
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
