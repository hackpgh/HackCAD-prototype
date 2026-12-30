/**
 * @file
 * What the files of the scene share and nothing else uses: the tree of boxes of a mesh, the nearest face of a ray and the
 * arithmetic of boxes, rays and triangles. It is in a header so that the searches can still build it in.
 */
#pragma once

#include "scene.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace render {
namespace scene_inner {

inline constexpr double ENDLESS = std::numeric_limits<double>::infinity();

inline Vec3 vec(const float *p) { return {p[0], p[1], p[2]}; }

inline double part(const Vec3 &v, int axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }

inline void widen(Bounds &bounds, const Vec3 &p) {
    bounds.low = {std::min(bounds.low.x, p.x), std::min(bounds.low.y, p.y), std::min(bounds.low.z, p.z)};
    bounds.high = {std::max(bounds.high.x, p.x), std::max(bounds.high.y, p.y), std::max(bounds.high.z, p.z)};
}

inline constexpr Bounds NOTHING{{ENDLESS, ENDLESS, ENDLESS}, {-ENDLESS, -ENDLESS, -ENDLESS}};

/** One of the eight corners of a box. */
inline Vec3 corner_of_box(const Bounds &b, int i) {
    return {(i & 1) ? b.high.x : b.low.x, (i & 2) ? b.high.y : b.low.y, (i & 4) ? b.high.z : b.low.z};
}

/** How far along a ray, from `begin` on, a box begins, or infinity when the ray misses it or reaches it after `limit`. */
inline double enter(const float *low, const float *high, const Vec3 &from, const Vec3 &inverse, double begin, double limit) {
    double end = limit;
    for (int axis = 0; axis < 3; ++axis) {
        const double a = (low[axis] - part(from, axis)) * part(inverse, axis);
        const double b = (high[axis] - part(from, axis)) * part(inverse, axis);
        begin = std::fmax(begin, std::fmin(a, b)); // fmin and fmax leave out the NaN of a ray along the side of a box
        end = std::fmin(end, std::fmax(a, b));
    }
    return begin <= end ? begin : ENDLESS;
}

/** The face that a triangle belongs to, by its place in the list. */
inline std::uint32_t face_at(const Body &body, std::uint32_t triangle) {
    const auto face = std::upper_bound(body.faces.begin(), body.faces.end(), triangle,
                                       [](std::uint32_t t, const Range &r) { return t < r.first + r.count; });
    return static_cast<std::uint32_t>(face - body.faces.begin());
}

/** How far along a ray a triangle is; infinity when the ray misses it. */
inline double meet(const Ray &ray, const Vec3 &a, const Vec3 &b, const Vec3 &c) {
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

} // namespace scene_inner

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

    explicit Tree(const Body &body);
    /** Puts the box around `count` triangles from `first` of `order` at the end of `nodes`, and below it those it is divided into. */
    void build(std::uint32_t first, std::uint32_t count, const std::vector<Vec3> &middles, const std::vector<Bounds> &boxes);
};

/** The nearest face along a ray. */
struct Scene::Found {
    const std::string *body = nullptr;
    std::uint32_t face = 0;
    double distance = scene_inner::ENDLESS;
    bool is_cut = false; ///< It is the cut face of the body.
};

} // namespace render
