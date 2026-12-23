#include "core/exchange/facets.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <unordered_map>
#include <utility>
#include <vector>

namespace core::exchange {
namespace {

using Point = std::array<float, 3>;
using Corners = std::array<std::uint32_t, 3>;
/** A side of a triangle, the way it runs. */
using Side = std::pair<std::uint32_t, std::uint32_t>;
using Cell = std::array<std::int64_t, 3>;

struct CellHash {
    std::size_t operator()(const Cell &cell) const {
        std::uint64_t mixed = 0;
        for (const auto part : cell)
            mixed = (mixed ^ static_cast<std::uint64_t>(part)) * 0x9E3779B97F4A7C15ULL;
        return static_cast<std::size_t>(mixed ^ (mixed >> 32));
    }
};

kernel::Vec3 between(const Point &a, const Point &b) {
    return {static_cast<double>(b[0]) - a[0], static_cast<double>(b[1]) - a[1], static_cast<double>(b[2]) - a[2]};
}

double length(const kernel::Vec3 &v) { return std::hypot(v.x, v.y, v.z); }

kernel::Vec3 cross(const kernel::Vec3 &a, const kernel::Vec3 &b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

/** Gives points that are closer than WELD one number: that of the first of them. */
class Welder {
  public:
    std::uint32_t number_of(const kernel::Vec3 &at) {
        const Point point{static_cast<float>(at.x), static_cast<float>(at.y), static_cast<float>(at.z)};
        const Cell home{cell(point[0]), cell(point[1]), cell(point[2])};
        for (std::int64_t x = -1; x <= 1; ++x)
            for (std::int64_t y = -1; y <= 1; ++y)
                for (std::int64_t z = -1; z <= 1; ++z)
                    if (const auto found = cells_.find({home[0] + x, home[1] + y, home[2] + z}); found != cells_.end())
                        for (const auto known : found->second)
                            if (length(between(points[known], point)) < WELD)
                                return known;
        const auto number = static_cast<std::uint32_t>(points.size());
        points.push_back(point);
        cells_[home].push_back(number);
        return number;
    }
    std::vector<Point> points;

  private:
    static std::int64_t cell(float at) { return static_cast<std::int64_t>(std::floor(static_cast<double>(at) / WELD)); }
    std::unordered_map<Cell, std::vector<std::uint32_t>, CellHash> cells_;
};

/** Takes out pairs of triangles that lie on each other back to back: what welding leaves of a sliver of the body thinner than WELD. */
void take_out_folds(std::vector<Corners> &triangles, std::vector<std::uint32_t> &faces) {
    std::map<Corners, std::vector<std::size_t>> waiting; // by the corners, the smallest first
    std::vector<bool> gone(triangles.size());
    for (std::size_t t = 0; t < triangles.size(); ++t) {
        auto &corners = triangles[t];
        std::rotate(corners.begin(), std::min_element(corners.begin(), corners.end()), corners.end());
        const auto back = waiting.find({corners[0], corners[2], corners[1]});
        if (back == waiting.end() || back->second.empty()) {
            waiting[corners].push_back(t);
        } else {
            gone[t] = gone[back->second.back()] = true;
            back->second.pop_back();
        }
    }
    std::size_t kept = 0;
    for (std::size_t t = 0; t < triangles.size(); ++t)
        if (!gone[t]) {
            faces[kept] = faces[t];
            triangles[kept++] = triangles[t];
        }
    triangles.resize(kept);
    faces.resize(kept);
}

/** Which triangles run along a side this way. */
using Sides = std::map<Side, std::vector<std::size_t>>;

Sides sides_of(const std::vector<Corners> &triangles) {
    Sides sides;
    for (std::size_t t = 0; t < triangles.size(); ++t)
        for (std::size_t k = 0; k < 3; ++k)
            sides[{triangles[t][k], triangles[t][(k + 1) % 3]}].push_back(t);
    return sides;
}

class Flattener {
  public:
    explicit Flattener(Facets &facets) : facets_(facets), sides_(sides_of(facets.triangles)) {}

    /**
     * Takes out the triangles without an area. Their corners lie in one line, so the longest side passes the third corner: with the neighbour
     * across that side it becomes two others, cut the other way.
     */
    void run() {
        for (std::size_t round = 0; round < 8; ++round) {
            bool changed = false;
            for (std::size_t t = 0; t < facets_.triangles.size(); ++t)
                changed = (is_flat(facets_.triangles[t]) && turn(t)) || changed;
            if (!changed)
                return;
        }
    }

  private:
    const Point &at(std::uint32_t number) const { return facets_.points[number]; }

    bool is_flat(const Corners &c) const { return facing(at(c[0]), at(c[1]), at(c[2])) == kernel::Vec3{}; }

    bool turn(std::size_t t) {
        auto corners = facets_.triangles[t];
        while (length(between(at(corners[0]), at(corners[1]))) <
               std::max(length(between(at(corners[1]), at(corners[2]))), length(between(at(corners[2]), at(corners[0])))))
            std::rotate(corners.begin(), corners.begin() + 1, corners.end());
        const auto [a, b, c] = corners;
        const auto there = sides_.find({b, a});
        if (there == sides_.end() || there->second.size() != 1)
            return false;
        const auto other = there->second.front();
        const auto &next = facets_.triangles[other];
        const auto d = *std::find_if(next.begin(), next.end(), [a = a, b = b](std::uint32_t one) { return one != a && one != b; });
        if (d == c || sides_.contains({c, d}) || sides_.contains({d, c}))
            return false;
        leave(t);
        leave(other);
        enter(t, {a, d, c});
        enter(other, {d, b, c});
        return true;
    }

    void leave(std::size_t t) {
        for (std::size_t k = 0; k < 3; ++k) {
            const auto found = sides_.find({facets_.triangles[t][k], facets_.triangles[t][(k + 1) % 3]});
            std::erase(found->second, t);
            if (found->second.empty())
                sides_.erase(found);
        }
    }

    void enter(std::size_t t, const Corners &corners) {
        facets_.triangles[t] = corners;
        for (std::size_t k = 0; k < 3; ++k)
            sides_[{corners[k], corners[(k + 1) % 3]}].push_back(t);
    }

    Facets &facets_;
    Sides sides_;
};

/** Six times the volume inside closed triangles; negative when they face inward. */
double volume(const Facets &facets) {
    double sum = 0;
    for (const auto &[a, b, c] : facets.triangles) {
        const auto from = between(facets.points.front(), facets.points[a]);
        const auto across = cross(between(facets.points.front(), facets.points[b]), between(facets.points.front(), facets.points[c]));
        sum += from.x * across.x + from.y * across.y + from.z * across.z;
    }
    return sum;
}

kernel::Vec3 wide(const Point &p) { return {p[0], p[1], p[2]}; }

/** The sides without exactly one other the other way, each edge once. */
std::vector<OpenEdge> open_edges(const Facets &facets) {
    const auto sides = sides_of(facets.triangles);
    std::vector<OpenEdge> result;
    for (const auto &[side, triangles] : sides) {
        const auto back = sides.find({side.second, side.first});
        const auto others = back == sides.end() ? 0 : back->second.size();
        if (triangles.size() == 1 && others == 1)
            continue;
        if (others == 0 || side.first < side.second)
            result.push_back({wide(facets.points[side.first]), wide(facets.points[side.second])});
    }
    return result;
}

} // namespace

kernel::Vec3 facing(const Point &a, const Point &b, const Point &c) {
    const auto across = cross(between(a, b), between(a, c));
    const double size = length(across), longest = std::max({length(between(a, b)), length(between(b, c)), length(between(c, a))});
    // A height that the numbers of a file cannot tell from none.
    if (!(size > 1e-9 * longest * longest) || !(size > 1e-12))
        return {};
    return {across.x / size, across.y / size, across.z / size};
}

CheckedFacets check_facets(const kernel::Mesh &mesh) {
    Welder welder;
    std::vector<std::uint32_t> numbers;
    numbers.reserve(mesh.points.size());
    for (const auto &point : mesh.points)
        numbers.push_back(welder.number_of(point.position));

    CheckedFacets result;
    for (const auto &triangle : mesh.triangles) {
        const Corners corners{numbers[triangle.points[0]], numbers[triangle.points[1]], numbers[triangle.points[2]]};
        if (corners[0] != corners[1] && corners[1] != corners[2] && corners[2] != corners[0]) {
            result.facets.triangles.push_back(corners);
            result.facets.faces.push_back(triangle.face);
        }
    }
    result.facets.points = std::move(welder.points);
    take_out_folds(result.facets.triangles, result.facets.faces);
    Flattener(result.facets).run();
    result.open = open_edges(result.facets);
    // One that could not be taken out is as bad as a hole: its sides are reported.
    for (const auto &[a, b, c] : result.facets.triangles) {
        const auto &points = result.facets.points;
        if (facing(points[a], points[b], points[c]) == kernel::Vec3{})
            result.open.push_back({wide(points[a]), wide(points[b])});
    }
    if (result.open.empty() && volume(result.facets) < 0)
        for (auto &corners : result.facets.triangles)
            std::swap(corners[1], corners[2]);
    return result;
}

kernel::Mesh to_draw(const Facets &facets) {
    kernel::Mesh mesh;
    mesh.points.reserve(3 * facets.triangles.size());
    for (const auto &corners : facets.triangles) {
        const auto normal = facing(facets.points[corners[0]], facets.points[corners[1]], facets.points[corners[2]]);
        const auto first = static_cast<std::uint32_t>(mesh.points.size());
        for (std::size_t k = 0; k < 3; ++k) {
            mesh.points.push_back({wide(facets.points[corners[k]]), normal});
            if (const auto next = corners[(k + 1) % 3]; corners[k] < next)
                mesh.edges.push_back({{wide(facets.points[corners[k]]), wide(facets.points[next])}, 1});
        }
        mesh.triangles.push_back({{first, first + 1, first + 2}, 1});
    }
    return mesh;
}

} // namespace core::exchange
