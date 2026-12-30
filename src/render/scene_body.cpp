/**
 * @file
 * The mesh of a body as the scene keeps it, and the tree of boxes around its triangles.
 */
#include "scene_inside.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <numeric>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace render {

using namespace scene_inner;

namespace {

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

} // namespace

Body::Tree::Tree(const Body &body) : order(body.triangles.size() / 3) {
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

void Body::Tree::build(std::uint32_t first, std::uint32_t count, const std::vector<Vec3> &middles, const std::vector<Bounds> &boxes) {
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

} // namespace render
