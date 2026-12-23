#include "core/print/orient.h"

#include "core/print/hull.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace core::print {
namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double ON_BED = 0.05;            // mm: a downward surface this close to the bed rests on it (R-PRT-007 C2)
constexpr double SAME_PLANE = 0.01;        // mm
constexpr double SAME_DIRECTION = 0.9999;  // cosine
constexpr double LIMIT_SLACK = 0.5;        // degrees, for the facets of curved surfaces
constexpr double SMALLEST_AREA = 1;        // mm², of an overhang that counts
constexpr double FLAT_SHARE = 0.02;        // of the surface, for the flat patches of a mesh from a file
constexpr double TREE_DEPTH = 0.5;         // mm: what lies this far below an overhang holds it up
constexpr std::size_t EXAMINED = 24;       // sides of the hull looked at, largest first
constexpr std::size_t SAMPLES = 8;         // points of an overhang that the tree hint looks below
constexpr std::size_t TREE_AREAS = 20;     // overhangs that the tree hint looks below
constexpr std::size_t NO_FLAT_SIDE = 3;    // candidates of a body without a flat side (C5)
constexpr std::size_t NONE = std::numeric_limits<std::size_t>::max();

using Point2 = std::array<double, 2>;

double degrees(double radians) { return radians * 180 / PI; }

bool stopped(const std::function<bool()> &stop) { return stop && stop(); }

/** A triangle's direction (length 1) and area. */
struct Facet {
    Vec3 normal;
    double area = 0;
};

Facet facet_of(const std::vector<Vec3> &points, const Solid::Triangle &t) {
    const Vec3 doubled = cross_of(points[t.corners[1]] - points[t.corners[0]], points[t.corners[2]] - points[t.corners[0]]);
    return {.normal = unit(doubled), .area = length_of(doubled) / 2};
}

std::vector<Vec3> lying_points(const Solid &solid, const Vec3 &down) {
    const Turn turn = turn_down(down);
    std::vector<Vec3> lying;
    lying.reserve(solid.points.size());
    for (const auto &p : solid.points)
        lying.push_back(turned(turn, p));
    return lying;
}

double cross_2d(const Point2 &o, const Point2 &a, const Point2 &b) {
    return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0]);
}

/** The convex hull of points in a plane, counter-clockwise (Andrew's monotone chain). */
std::vector<Point2> convex_2d(std::vector<Point2> points) {
    std::ranges::sort(points);
    points.erase(std::unique(points.begin(), points.end()), points.end());
    if (points.size() < 3)
        return points;
    std::vector<Point2> hull(2 * points.size());
    std::size_t k = 0;
    for (const auto &p : points) {
        while (k >= 2 && cross_2d(hull[k - 2], hull[k - 1], p) <= 0)
            --k;
        hull[k++] = p;
    }
    for (std::size_t i = points.size() - 1, lower = k + 1; i-- > 0;) {
        while (k >= lower && cross_2d(hull[k - 2], hull[k - 1], points[i]) <= 0)
            --k;
        hull[k++] = points[i];
    }
    hull.resize(k - 1);
    return hull;
}

double area_2d(const std::vector<Point2> &polygon) {
    double twice = 0;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const auto &a = polygon[i], &b = polygon[(i + 1) % polygon.size()];
        twice += a[0] * b[1] - b[0] * a[1];
    }
    return std::abs(twice) / 2;
}

/** How far a point is inside a counter-clockwise convex polygon: negative outside, -1 for a polygon of no area. */
double margin_in(const std::vector<Point2> &polygon, const Point2 &q) {
    if (polygon.size() < 3)
        return -1;
    double margin = std::numeric_limits<double>::max();
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const auto &a = polygon[i], &b = polygon[(i + 1) % polygon.size()];
        const double length = std::hypot(b[0] - a[0], b[1] - a[1]);
        if (length > 0)
            margin = std::min(margin, cross_2d(a, b, q) / length);
    }
    return margin;
}

/** Whether a vertical line through `at` meets a triangle more than TREE_DEPTH below `at`. */
bool lies_below(const std::array<Vec3, 3> &t, const Vec3 &at) {
    const double denominator = (t[1].y - t[2].y) * (t[0].x - t[2].x) + (t[2].x - t[1].x) * (t[0].y - t[2].y);
    if (std::abs(denominator) < 1e-12)
        return false; // standing on edge
    const double a = ((t[1].y - t[2].y) * (at.x - t[2].x) + (t[2].x - t[1].x) * (at.y - t[2].y)) / denominator;
    const double b = ((t[2].y - t[0].y) * (at.x - t[2].x) + (t[0].x - t[2].x) * (at.y - t[2].y)) / denominator;
    const double c = 1 - a - b;
    if (a < 0 || b < 0 || c < 0)
        return false;
    return a * t[0].z + b * t[1].z + c * t[2].z < at.z - TREE_DEPTH;
}

/** Whether a part of an overhang lies over the body rather than over the bed: tree supports reach it better (C5). */
bool over_the_body(const Solid &solid, const std::vector<Vec3> &lying, const std::vector<std::uint32_t> &area,
                   const std::function<bool()> &stop) {
    const std::size_t step = std::max<std::size_t>(1, area.size() / SAMPLES);
    for (std::size_t k = 0; k < area.size(); k += step) {
        if (stopped(stop))
            return false;
        const auto &corners = solid.triangles[area[k]].corners;
        const Vec3 centre = (lying[corners[0]] + lying[corners[1]] + lying[corners[2]]) * (1.0 / 3);
        for (const auto &t : solid.triangles)
            if (lies_below({lying[t.corners[0]], lying[t.corners[1]], lying[t.corners[2]]}, centre))
                return true;
    }
    return false;
}

Overhangs overhangs_lying(const Solid &solid, const std::vector<Vec3> &lying, double limit, bool tree,
                          const std::function<bool()> &stop) {
    double bottom = std::numeric_limits<double>::max();
    for (const auto &p : lying)
        bottom = std::min(bottom, p.z);
    std::vector<std::uint32_t> marked;
    std::vector<double> projected;
    for (std::size_t i = 0; i < solid.triangles.size(); ++i) {
        if (i % 4096 == 0 && stopped(stop))
            return {};
        const auto &t = solid.triangles[i];
        const auto facet = facet_of(lying, t);
        const double down = -facet.normal.z;
        if (down <= 0 || degrees(std::asin(std::min(1.0, down))) <= limit + LIMIT_SLACK)
            continue;
        if (std::ranges::all_of(t.corners, [&](std::uint32_t c) { return lying[c].z <= bottom + ON_BED; }))
            continue;
        marked.push_back(static_cast<std::uint32_t>(i));
        projected.push_back(facet.area * down);
    }
    std::vector<std::size_t> parents(marked.size()), owner(lying.size(), NONE);
    std::iota(parents.begin(), parents.end(), std::size_t{0});
    for (std::size_t k = 0; k < marked.size(); ++k)
        for (const auto c : solid.triangles[marked[k]].corners) {
            if (owner[c] == NONE)
                owner[c] = k;
            else
                parents[group_root(parents, k)] = group_root(parents, owner[c]);
        }
    std::map<std::size_t, std::pair<double, std::vector<std::uint32_t>>> areas; // by root, in the order of the triangles
    for (std::size_t k = 0; k < marked.size(); ++k) {
        auto &[area, triangles] = areas[group_root(parents, k)];
        area += projected[k];
        triangles.push_back(marked[k]);
    }
    Overhangs result;
    std::size_t looked = 0;
    for (const auto &[root, area] : areas) {
        if (area.first < SMALLEST_AREA)
            continue;
        ++result.areas;
        result.area += area.first;
        result.triangles.insert(result.triangles.end(), area.second.begin(), area.second.end());
        if (tree && !result.tree && looked++ < TREE_AREAS)
            result.tree = over_the_body(solid, lying, area.second, stop);
    }
    return result;
}

double share_sloped(const Solid &solid, const std::vector<Vec3> &lying) {
    double total = 0, sloped = 0;
    for (const auto &t : solid.triangles) {
        const auto facet = facet_of(lying, t);
        const double tilt = degrees(std::acos(std::min(1.0, std::abs(facet.normal.z))));
        total += facet.area;
        if (tilt >= 1 && tilt <= 30)
            sloped += facet.area;
    }
    return total > 0 ? sloped / total : 0;
}

/** A candidate and how far its centre of mass is inside the side it rests on, mm. */
struct Described {
    Candidate candidate;
    double margin = 0;
};

Described describe(const Solid &solid, const Vec3 &down, const Vec3 &centre, double limit, bool tree,
                   const std::function<bool()> &stop) {
    const auto lying = lying_points(solid, down);
    Vec3 low{std::numeric_limits<double>::max(), std::numeric_limits<double>::max(), std::numeric_limits<double>::max()};
    Vec3 high = low * -1;
    for (const auto &p : lying) {
        low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
        high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
    }
    std::vector<Point2> resting;
    for (const auto &p : lying)
        if (p.z <= low.z + ON_BED)
            resting.push_back({p.x, p.y});
    const auto side = convex_2d(std::move(resting));
    const Vec3 over = turned(turn_down(down), centre);
    const double margin = margin_in(side, {over.x, over.y});
    const double share = share_sloped(solid, lying);
    Candidate candidate{.down = unit(down),
                        .contact = area_2d(side),
                        .height = high.z - low.z,
                        .size = {.x = high.x - low.x, .y = high.y - low.y, .z = high.z - low.z},
                        .support = overhangs_lying(solid, lying, limit, tree, stop),
                        .finish = finish_of(share),
                        .slope_share = share,
                        .flat = true,
                        .stable = margin > 1e-6};
    return {.candidate = std::move(candidate), .margin = margin};
}

int finish_rank(const std::string &finish) { return finish == "smooth" ? 0 : finish == "fair" ? 1 : 2; }

/** What the recommendation compares, best first (C4): least support, best finish, most contact, lowest. */
auto order_key(const Candidate &c) {
    return std::make_tuple(std::llround(c.support.area), finish_rank(c.finish), -std::llround(c.contact), std::llround(c.height * 100));
}

/** Two candidates that a maker could not tell apart, such as the top and the bottom of a box. */
auto signature(const Candidate &c) {
    return std::make_tuple(std::llround(c.contact), std::llround(c.height * 10), std::llround(c.support.area), c.finish,
                           std::llround(std::min(c.size.x, c.size.y) * 10), std::llround(std::max(c.size.x, c.size.y) * 10));
}

std::string reason_of(const std::vector<Candidate> &candidates) {
    if (candidates.size() < 2)
        return "only";
    const auto &a = candidates[0], &b = candidates[1];
    if (a.support.areas == 0 && b.support.areas > 0)
        return "no_support";
    if (std::llround(a.support.area) < std::llround(b.support.area))
        return "least_support";
    if (finish_rank(a.finish) < finish_rank(b.finish))
        return "finish";
    if (std::llround(a.contact) > std::llround(b.contact))
        return "contact";
    return "lowest";
}

/** Marks the triangles of a face from a file that lie in planes of at least FLAT_SHARE of the surface. */
void mark_flat_patches(Solid &solid, const std::vector<std::size_t> &triangles, double surface) {
    std::map<std::pair<std::uint32_t, std::uint32_t>, std::size_t> edges;
    std::vector<std::size_t> parents(triangles.size());
    std::iota(parents.begin(), parents.end(), std::size_t{0});
    std::vector<Facet> facets;
    facets.reserve(triangles.size());
    for (const auto i : triangles)
        facets.push_back(facet_of(solid.points, solid.triangles[i]));
    for (std::size_t k = 0; k < triangles.size(); ++k) {
        const auto &corners = solid.triangles[triangles[k]].corners;
        for (std::size_t e = 0; e < 3; ++e) {
            const auto from = corners[e], to = corners[(e + 1) % 3];
            const auto [found, added] = edges.try_emplace({std::min(from, to), std::max(from, to)}, k);
            const auto other = found->second;
            if (!added && dot_of(facets[k].normal, facets[other].normal) > SAME_DIRECTION)
                parents[group_root(parents, k)] = group_root(parents, other);
        }
    }
    std::map<std::size_t, double> areas;
    for (std::size_t k = 0; k < triangles.size(); ++k)
        areas[group_root(parents, k)] += facets[k].area;
    for (std::size_t k = 0; k < triangles.size(); ++k)
        solid.triangles[triangles[k]].flat = areas[group_root(parents, k)] >= FLAT_SHARE * surface;
}

} // namespace

Solid solid_of(const kernel::Mesh &mesh, bool from_file) {
    Solid solid;
    std::map<std::array<std::int64_t, 3>, std::uint32_t> welded;
    std::vector<std::uint32_t> index;
    index.reserve(mesh.points.size());
    for (const auto &point : mesh.points) {
        const auto &p = point.position;
        const auto [found, added] =
            welded.try_emplace({std::llround(p.x * 1e6), std::llround(p.y * 1e6), std::llround(p.z * 1e6)},
                               static_cast<std::uint32_t>(solid.points.size()));
        if (added)
            solid.points.push_back(p);
        index.push_back(found->second);
    }
    std::map<std::uint32_t, std::vector<std::size_t>> faces;
    for (const auto &t : mesh.triangles) {
        const std::array<std::uint32_t, 3> corners{index[t.points[0]], index[t.points[1]], index[t.points[2]]};
        if (corners[0] == corners[1] || corners[1] == corners[2] || corners[0] == corners[2])
            continue;
        faces[t.face].push_back(solid.triangles.size());
        solid.triangles.push_back({.corners = corners, .face = t.face, .flat = false});
    }
    double surface = 0;
    for (const auto &t : solid.triangles)
        surface += facet_of(solid.points, t).area;
    for (const auto &[face, triangles] : faces) {
        const auto first = facet_of(solid.points, solid.triangles[triangles.front()]);
        const double offset = dot_of(first.normal, solid.points[solid.triangles[triangles.front()].corners[0]]);
        const bool flat = std::ranges::all_of(triangles, [&](std::size_t i) {
            const auto &t = solid.triangles[i];
            const auto facet = facet_of(solid.points, t);
            return (facet.area <= 0 || dot_of(facet.normal, first.normal) > SAME_DIRECTION) &&
                   std::ranges::all_of(t.corners, [&](std::uint32_t c) {
                       return std::abs(dot_of(first.normal, solid.points[c]) - offset) <= SAME_PLANE;
                   });
        });
        if (flat)
            for (const auto i : triangles)
                solid.triangles[i].flat = true;
        else if (from_file)
            mark_flat_patches(solid, triangles, surface);
    }
    return solid;
}

Vec3 centre_of(const Solid &solid) {
    if (solid.points.empty())
        return {};
    const Vec3 origin = solid.points.front();
    double volume = 0, area = 0;
    Vec3 by_volume, by_area;
    for (const auto &t : solid.triangles) {
        const Vec3 a = solid.points[t.corners[0]] - origin, b = solid.points[t.corners[1]] - origin,
                   c = solid.points[t.corners[2]] - origin;
        const double six = dot_of(a, cross_of(b, c)) / 6;
        volume += six;
        by_volume = by_volume + (a + b + c) * (six / 4);
        const double facet = length_of(cross_of(b - a, c - a)) / 2;
        area += facet;
        by_area = by_area + (a + b + c) * (facet / 3);
    }
    if (std::abs(volume) > 1e-9)
        return origin + by_volume * (1 / volume);
    return area > 0 ? origin + by_area * (1 / area) : origin;
}

double slope_share(const Solid &solid, const Vec3 &down) { return share_sloped(solid, lying_points(solid, down)); }

std::string finish_of(double share) { return share < 0.05 ? "smooth" : share <= 0.20 ? "fair" : "rough"; }

Overhangs overhangs(const Solid &solid, const Vec3 &down, double limit, const std::function<bool()> &stop) {
    return overhangs_lying(solid, lying_points(solid, down), limit, true, stop);
}

bool better(const Candidate &a, const Candidate &b) { return order_key(a) < order_key(b); }

std::optional<Orientations> orientations(const Solid &solid, const OrientOptions &options, const std::function<bool()> &stop) {
    if (solid.triangles.empty())
        return std::nullopt;
    auto sides = hull_sides(solid.points, SAME_PLANE, stop);
    if (!sides || sides->empty() || stopped(stop))
        return std::nullopt;
    std::ranges::stable_sort(*sides, [](const HullSide &a, const HullSide &b) { return a.area > b.area; });
    std::vector<std::pair<Vec3, double>> flat_planes; // of the flat triangles: direction and offset
    for (const auto &t : solid.triangles)
        if (t.flat) {
            const auto facet = facet_of(solid.points, t);
            flat_planes.emplace_back(facet.normal, dot_of(facet.normal, solid.points[t.corners[0]]));
        }
    const Vec3 centre = centre_of(solid);
    std::vector<Described> found;
    for (std::size_t k = 0; k < std::min(EXAMINED, sides->size()); ++k) {
        const auto &side = (*sides)[k];
        auto described = describe(solid, side.normal, centre, options.limit, false, stop);
        if (stopped(stop))
            return std::nullopt;
        described.candidate.flat = std::ranges::any_of(flat_planes, [&](const auto &plane) {
            return dot_of(plane.first, side.normal) > SAME_DIRECTION && std::abs(plane.second - side.offset) <= ON_BED;
        });
        found.push_back(std::move(described));
    }
    const auto fits = [&](const Described &d) { return check_bed(d.candidate.size, *options.bed).fits; };
    if (options.bed && std::ranges::any_of(found, fits))
        std::erase_if(found, [&](const Described &d) { return !fits(d); });

    std::vector<Described> chosen;
    for (const auto &d : found)
        if (d.candidate.flat && d.candidate.stable)
            chosen.push_back(d);
    std::size_t most = options.most;
    if (chosen.empty()) { // C5: no flat side to rest on, the steadiest ways
        chosen = found;
        std::ranges::stable_sort(chosen, [](const Described &a, const Described &b) { return a.margin > b.margin; });
        for (auto &d : chosen)
            d.candidate.flat = false;
        most = std::min(most, NO_FLAT_SIDE);
    } else {
        std::ranges::stable_sort(chosen, [](const Described &a, const Described &b) { return better(a.candidate, b.candidate); });
    }
    Orientations result;
    std::vector<decltype(signature(Candidate{}))> seen;
    for (const auto &d : chosen) {
        if (result.candidates.size() >= most)
            break;
        const auto key = signature(d.candidate);
        if (std::ranges::find(seen, key) != seen.end())
            continue;
        seen.push_back(key);
        auto candidate = d.candidate;
        candidate.support = overhangs(solid, candidate.down, options.limit, stop);
        result.candidates.push_back(std::move(candidate));
    }
    if (stopped(stop))
        return std::nullopt;
    const bool any_flat = !result.candidates.empty() && result.candidates.front().flat;
    result.reason = any_flat ? reason_of(result.candidates) : "no_flat";
    return result;
}

Candidate candidate_on(const Solid &solid, const Vec3 &down, double limit) {
    return describe(solid, down, centre_of(solid), limit, true, {}).candidate;
}

std::optional<Vec3> face_normal(const Solid &solid, std::uint32_t face) {
    Vec3 sum;
    bool any = false;
    for (const auto &t : solid.triangles)
        if (t.face == face) {
            if (!t.flat)
                return std::nullopt;
            const auto facet = facet_of(solid.points, t);
            sum = sum + facet.normal * facet.area;
            any = true;
        }
    if (!any || length_of(sum) <= 0)
        return std::nullopt;
    return unit(sum);
}

} // namespace core::print
