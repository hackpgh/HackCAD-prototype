#include "detail.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace render {
namespace {

/** How many cells across the largest side of a body the grids of its levels have, from the finest to the coarsest. */
constexpr std::array ACROSS{256.0, 181.0, 128.0, 90.5, 64.0, 45.3, 32.0, 22.6, 16.0, 11.3, 8.0, 5.66, 4.0};
/** A level is kept only when it has at most this share of the triangles of the one before. */
constexpr double WORTH_IT = 0.8;

Vec3 point_of(const float *p) { return {p[0], p[1], p[2]}; }

/** The point of a triangle nearest to a point (Ericson, Real-Time Collision Detection, 5.1.5). */
Vec3 nearest_on(const Vec3 &p, const Vec3 &a, const Vec3 &b, const Vec3 &c) {
    const Vec3 ab = b - a, ac = c - a, ap = p - a;
    const double d1 = dot(ab, ap), d2 = dot(ac, ap);
    if (d1 <= 0 && d2 <= 0)
        return a;
    const Vec3 bp = p - b;
    const double d3 = dot(ab, bp), d4 = dot(ac, bp);
    if (d3 >= 0 && d4 <= d3)
        return b;
    const double vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0)
        return a + ab * (d1 / (d1 - d3));
    const Vec3 cp = p - c;
    const double d5 = dot(ab, cp), d6 = dot(ac, cp);
    if (d6 >= 0 && d5 <= d6)
        return c;
    const double vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0)
        return a + ac * (d2 / (d2 - d6));
    const double va = d3 * d6 - d5 * d4;
    if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0)
        return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
    const double whole = 1 / (va + vb + vc);
    return a + ab * (vb * whole) + ac * (vc * whole);
}

/** Lists of numbers by a number, packed into one list. */
struct Lists {
    std::vector<std::uint32_t> starts, items;
    Lists(std::size_t count, const std::vector<std::pair<std::uint32_t, std::uint32_t>> &pairs) : starts(count + 1), items(pairs.size()) {
        for (const auto &[key, item] : pairs)
            ++starts[key + 1];
        for (std::size_t i = 1; i < starts.size(); ++i)
            starts[i] += starts[i - 1];
        std::vector<std::uint32_t> filled(starts.begin(), starts.end() - 1);
        for (const auto &[key, item] : pairs)
            items[filled[key]++] = item;
    }
    template <typename Each> void each(std::uint32_t key, const Each &f) const {
        for (std::uint32_t i = starts[key]; i < starts[key + 1]; ++i)
            f(items[i]);
    }
    bool empty(std::uint32_t key) const { return starts[key] == starts[key + 1]; }
};

/** The points of a body gathered by the cells of a grid; each cell's points move to one of them. */
struct Clusters {
    Vec3 low;
    double cell;
    std::unordered_map<std::uint64_t, std::uint32_t> by_cell;
    std::vector<std::uint32_t> of; ///< By vertex of the body.
    std::vector<Vec3> places;      ///< By cluster.

    Clusters(const Body &body, double size) : low(body.bounds.low), cell(size), of(body.vertices.size()) {
        std::vector<double> counts;
        for (std::size_t v = 0; v < body.vertices.size(); ++v) {
            const Vec3 p = point_of(body.vertices[v].position);
            const auto [found, added] = by_cell.emplace(key(p), static_cast<std::uint32_t>(places.size()));
            if (added) {
                places.push_back({});
                counts.push_back(0);
            }
            of[v] = found->second;
            places[found->second] = places[found->second] + p;
            counts[found->second] += 1;
        }
        // The point of each cell nearest to the middle of its points stands for them: it is on the surface, where their middle is
        // not on a round one.
        std::vector<double> nearest(places.size(), std::numeric_limits<double>::infinity());
        std::vector<Vec3> chosen(places.size());
        for (std::size_t v = 0; v < body.vertices.size(); ++v) {
            const Vec3 p = point_of(body.vertices[v].position);
            const std::uint32_t c = of[v];
            const double away = length(p - places[c] * (1 / counts[c]));
            if (away < nearest[c]) {
                nearest[c] = away;
                chosen[c] = p;
            }
        }
        places = std::move(chosen);
    }
    std::uint64_t key(const Vec3 &p) const {
        const auto index = [&](double v, double from) {
            return static_cast<std::uint64_t>(std::clamp(std::floor((v - from) / cell), 0.0, 2097151.0)); // 21 bits
        };
        return index(p.x, low.x) << 42 | index(p.y, low.y) << 21 | index(p.z, low.z);
    }
    /** Where a point of an edge goes: to the middle of its cell, when that has points of the triangles. */
    Vec3 moved(const Vec3 &p) const {
        const auto found = by_cell.find(key(p));
        return found == by_cell.end() ? p : places[found->second];
    }
};

/** The triangles of a lighter mesh, as hc_mesh wants them. */
struct Mesh {
    std::vector<float> positions, normals;
    std::vector<std::uint32_t> triangles, faces, cluster; ///< cluster: by vertex.
};

Mesh gather(const Body &body, const Clusters &clusters) {
    Mesh mesh;
    std::unordered_map<std::uint64_t, std::uint32_t> made; // by cluster and face; faces keep their own normals
    std::vector<Vec3> normals;
    for (std::uint32_t face = 1; face < body.faces.size(); ++face) {
        const Range range = body.faces[face];
        for (std::uint32_t i = range.first; i < range.first + range.count; i += 3) {
            std::array<std::uint32_t, 3> corners{};
            for (std::uint32_t k = 0; k < 3; ++k)
                corners[k] = clusters.of[body.triangles[i + k]];
            if (corners[0] == corners[1] || corners[1] == corners[2] || corners[0] == corners[2])
                continue; // it shrank to a line or a point
            for (std::uint32_t k = 0; k < 3; ++k) {
                const auto [found, added] = made.emplace(std::uint64_t{corners[k]} << 32 | face, static_cast<std::uint32_t>(normals.size()));
                if (added) {
                    normals.push_back({});
                    mesh.cluster.push_back(corners[k]);
                }
                normals[found->second] = normals[found->second] + point_of(body.vertices[body.triangles[i + k]].normal);
                mesh.triangles.push_back(found->second);
            }
            mesh.faces.push_back(face);
        }
    }
    for (std::size_t v = 0; v < normals.size(); ++v) {
        const Vec3 p = clusters.places[mesh.cluster[v]], n = normalized(normals[v]);
        mesh.positions.insert(mesh.positions.end(), {static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z)});
        mesh.normals.insert(mesh.normals.end(), {static_cast<float>(n.x), static_cast<float>(n.y), static_cast<float>(n.z)});
    }
    return mesh;
}

/** How far the lighter triangles are from the full ones, measured at the points of both. */
double error_of(const Body &full, const Lists &around, const Clusters &clusters, const Body &light, const std::vector<std::uint32_t> &cluster_of_light) {
    const auto corner = [](const Body &b, std::uint32_t t, std::uint32_t k) { return point_of(b.vertices[b.triangles[t * 3 + k]].position); };
    const auto away = [&](const Vec3 &p, const Body &b, std::uint32_t t) {
        return length(p - nearest_on(p, corner(b, t, 0), corner(b, t, 1), corner(b, t, 2)));
    };
    std::vector<std::pair<std::uint32_t, std::uint32_t>> pairs;
    for (std::uint32_t t = 0; t < light.triangles.size() / 3; ++t)
        for (std::uint32_t k = 0; k < 3; ++k)
            pairs.emplace_back(cluster_of_light[light.triangles[t * 3 + k]], t);
    const Lists light_around(clusters.places.size(), pairs);
    pairs.clear();
    for (std::uint32_t t = 0; t < full.triangles.size() / 3; ++t)
        for (std::uint32_t k = 0; k < 3; ++k)
            pairs.emplace_back(clusters.of[full.triangles[t * 3 + k]], t);
    const Lists full_around(clusters.places.size(), pairs);

    double error = 0;
    // Each point of the full mesh from the lighter triangles around where it and its neighbours went.
    std::vector<std::uint32_t> nearby;
    for (std::uint32_t v = 0; v < full.vertices.size(); ++v) {
        nearby.clear();
        around.each(v, [&](std::uint32_t t) {
            for (std::uint32_t k = 0; k < 3; ++k)
                nearby.push_back(clusters.of[full.triangles[t * 3 + k]]);
        });
        std::ranges::sort(nearby);
        nearby.erase(std::unique(nearby.begin(), nearby.end()), nearby.end());
        const Vec3 p = point_of(full.vertices[v].position);
        double nearest = length(p - clusters.places[clusters.of[v]]);
        for (const std::uint32_t c : nearby)
            light_around.each(c, [&](std::uint32_t t) {
                if (nearest > error) // once nearer than the largest so far, it cannot change the error any more
                    nearest = std::min(nearest, away(p, light, t));
            });
        error = std::max(error, nearest);
    }
    // Each point of the lighter mesh from the full triangles that went to it.
    for (std::uint32_t c = 0; c < clusters.places.size(); ++c) {
        if (light_around.empty(c))
            continue;
        double nearest = std::numeric_limits<double>::infinity();
        full_around.each(c, [&](std::uint32_t t) {
            if (nearest > error)
                nearest = std::min(nearest, away(clusters.places[c], full, t));
        });
        error = std::max(error, nearest);
    }
    return error;
}

/** The level of a body on a grid of cells of a size; nothing when it would have no triangles. */
std::optional<Level> level_of(const Body &full, const Lists &around, const Clusters &clusters) {
    const Mesh mesh = gather(full, clusters);
    if (mesh.triangles.empty())
        return std::nullopt;
    const std::uint32_t no_lines = 0;
    const hc_mesh view{mesh.positions.size() / 3, mesh.positions.data(), mesh.normals.data(), mesh.faces.size(), mesh.triangles.data(),
                       mesh.faces.data(), 0, &no_lines, nullptr, nullptr};
    auto light = std::make_shared<Body>(view);
    light->faces.resize(full.faces.size(), Range{static_cast<std::uint32_t>(light->triangles.size()), 0});
    light->face_edges = full.face_edges;
    light->corners = full.corners;
    light->edges.assign(full.edges.size(), Range{});
    double error = error_of(full, around, clusters, *light, mesh.cluster);
    for (std::size_t edge = 0; edge < full.edges.size(); ++edge) {
        light->edges[edge].first = static_cast<std::uint32_t>(light->segments.size());
        double along = 0;
        for (std::uint32_t s = full.edges[edge].first; s < full.edges[edge].first + full.edges[edge].count; ++s) {
            const Vec3 from = point_of(full.segments[s].from), to = point_of(full.segments[s].to);
            const Vec3 new_from = clusters.moved(from), new_to = clusters.moved(to);
            error = std::max({error, length(new_from - from), length(new_to - to)});
            if (new_from == new_to)
                continue;
            light->segments.push_back({{static_cast<float>(new_from.x), static_cast<float>(new_from.y), static_cast<float>(new_from.z)},
                                       {static_cast<float>(new_to.x), static_cast<float>(new_to.y), static_cast<float>(new_to.z)},
                                       static_cast<float>(along)});
            along += length(new_to - new_from);
        }
        light->edges[edge].count = static_cast<std::uint32_t>(light->segments.size()) - light->edges[edge].first;
    }
    return Level{std::move(light), error};
}

std::vector<Level> make_levels(const Body &full) {
    std::vector<Level> levels;
    const Vec3 sides = full.bounds.high - full.bounds.low;
    const double largest = std::max({sides.x, sides.y, sides.z});
    if (!(largest > 0) || full.triangles.empty())
        return levels;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> corners; // the triangles around each point
    for (std::uint32_t i = 0; i < full.triangles.size(); ++i)
        corners.emplace_back(full.triangles[i], i / 3);
    const Lists around(full.vertices.size(), corners);
    std::size_t before = full.triangles.size();
    for (const double across : ACROSS) {
        const Clusters clusters(full, largest / across);
        if (static_cast<double>(clusters.places.size()) > WORTH_IT * static_cast<double>(full.vertices.size()))
            continue; // hardly fewer points
        auto level = level_of(full, around, clusters);
        if (!level || static_cast<double>(level->body->triangles.size()) > WORTH_IT * static_cast<double>(before))
            continue;
        if (!levels.empty())
            level->error = std::max(level->error, levels.back().error); // a lighter level is never said to be nearer
        before = level->body->triangles.size();
        levels.push_back(std::move(*level));
    }
    return levels;
}

/** How a body is seen. */
struct Seen {
    const std::string *id = nullptr;
    const Placed *full = nullptr;
    double pixel = 0;  ///< Millimetres per pixel where the body is nearest to the eye; 0 when the eye is inside its box.
    double across = 0; ///< How many pixels its box is across.
    const Level *level = nullptr;
    std::size_t triangles() const { return (level ? *level->body : **full).triangles.size() / 3; }
};

/** Whether the box of a body can be in view, and how it is seen when it is. */
std::optional<Seen> look_at(const Placed &body, const Camera &camera, const Size &size) {
    const Bounds &b = body->bounds;
    double left = std::numeric_limits<double>::infinity(), top = left, right = -left, bottom = -left, nearest = left;
    std::optional<Vec3> nearest_corner;
    int behind = 0;
    for (int i = 0; i < 8; ++i) {
        const Vec3 corner = body.at.point({(i & 1) ? b.high.x : b.low.x, (i & 2) ? b.high.y : b.low.y, (i & 4) ? b.high.z : b.low.z});
        const Projected seen = camera.project(corner, size);
        if (camera.perspective && seen.depth <= 0) {
            ++behind;
            continue;
        }
        left = std::min(left, seen.at.x);
        right = std::max(right, seen.at.x);
        top = std::min(top, seen.at.y);
        bottom = std::max(bottom, seen.at.y);
        if (seen.depth < nearest) {
            nearest = seen.depth;
            nearest_corner = corner;
        }
    }
    if (behind == 8)
        return std::nullopt;
    Seen out;
    if (behind > 0)
        return out; // the eye is in the box, or beside it: seen whole
    if (right < 0 || left > size.width || bottom < 0 || top > size.height)
        return std::nullopt;
    out.pixel = camera.pixel(*nearest_corner, size);
    out.across = out.pixel > 0 ? length(b.high - b.low) / out.pixel : 0;
    return out;
}

/** Makes the levels of the bodies that have none yet, on all processors: the first frame that needs them waits for them. */
void make_levels_of(const std::vector<Seen> &seen) {
    std::atomic<std::size_t> next = 0;
    const auto work = [&] {
        for (std::size_t i = next++; i < seen.size(); i = next++)
            (*seen[i].full)->levels();
    };
    std::vector<std::thread> helpers(std::min<std::size_t>(std::max(std::thread::hardware_concurrency(), 1U) - 1, seen.size() / 8));
    for (auto &helper : helpers)
        helper = std::thread(work);
    work();
    for (auto &helper : helpers)
        helper.join();
}

} // namespace

const std::vector<Level> &Body::levels() const {
    std::call_once(levels_made_, [this] { levels_ = std::make_shared<const std::vector<Level>>(make_levels(*this)); });
    return *levels_;
}

Lightened lighten(const Scene &scene, const Camera &camera, const Size &size, std::size_t limit) {
    Lightened out;
    for (const auto &[id, body] : scene.bodies())
        out.triangles += body->triangles.size() / 3;
    if (out.triangles <= limit) {
        out.scene = scene;
        return out;
    }
    std::vector<Seen> seen;
    for (const auto &[id, body] : scene.bodies()) {
        if (auto one = look_at(body, camera, size)) {
            one->id = &id;
            one->full = &body;
            seen.push_back(*one);
        }
    }
    const auto count = [&] {
        std::size_t sum = 0;
        for (const auto &one : seen)
            sum += one.triangles();
        return sum;
    };
    if (count() > limit) {
        make_levels_of(seen);
        for (auto &one : seen) {
            if (one.pixel <= 0)
                continue;
            for (const auto &level : (*one.full)->levels())
                if (level.error <= OUTLINE_PIXELS * one.pixel)
                    one.level = &level;
        }
        // Still too many: one level lighter at a time, the bodies smallest on the screen first, until they fit (C2 before C4).
        std::vector<Seen *> smallest;
        for (auto &one : seen)
            smallest.push_back(&one);
        std::ranges::stable_sort(smallest, [](const Seen *a, const Seen *b) { return a->across < b->across; });
        std::size_t sum = count();
        for (bool lighter = true; sum > limit && lighter;) {
            lighter = false;
            for (Seen *one : smallest) {
                if (sum <= limit)
                    break;
                const auto &levels = (*one->full)->levels();
                const std::size_t next = one->level ? static_cast<std::size_t>(one->level - levels.data()) + 1 : 0;
                if (next >= levels.size())
                    continue;
                sum -= one->triangles();
                one->level = &levels[next];
                sum += one->triangles();
                lighter = true;
            }
        }
    }
    out.triangles = 0;
    for (const auto &one : seen) {
        out.scene.set(*one.id, one.level ? Placed{one.level->body, one.full->at} : *one.full);
        out.triangles += one.triangles();
        if (!one.level)
            continue;
        ++out.lighter;
        out.worst = std::max(out.worst, one.pixel > 0 ? one.level->error / one.pixel : std::numeric_limits<double>::infinity());
    }
    out.scene.share_slice(scene); // the cut faces of the full meshes
    return out;
}

} // namespace render
