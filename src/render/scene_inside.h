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

/** The face that a triangle belongs to, by its place in the list. */
inline std::uint32_t face_at(const Body &body, std::uint32_t triangle) {
    const auto face = std::upper_bound(body.faces.begin(), body.faces.end(), triangle,
                                       [](std::uint32_t t, const Range &r) { return t < r.first + r.count; });
    return static_cast<std::uint32_t>(face - body.faces.begin());
}

/** A ray made ready for the boxes around the triangles of one body. */
class BoxAim {
public:
    explicit BoxAim(const Ray &ray) {
        constexpr double ROUNDING = 1 + 4e-15; // more than all that enter() and TriangleAim round, and far less than can be seen
        for (int axis = 0; axis < 3; ++axis) {
            m_from[axis] = part(ray.from, axis);
            m_in[axis] = 1 / part(ray.direction, axis);
            m_out[axis] = m_in[axis] * ROUNDING;
            m_is_backwards[axis] = m_in[axis] < 0;
        }
    }

    /**
     * How far along the ray, from `begin` on, a box begins, or infinity when the ray misses it or reaches it after `limit`. A
     * box in which TriangleAim finds a triangle is never missed, also when the ray runs along its side or it is as flat as a face.
     */
    template <class Number>
    double enter(const Number *low, const Number *high, double begin, double limit) const {
        for (int axis = 0; axis < 3; ++axis) {
            const Number *const sides[] = {low, high};
            const double in = (sides[m_is_backwards[axis]][axis] - m_from[axis]) * m_in[axis];
            const double out = (sides[!m_is_backwards[axis]][axis] - m_from[axis]) * m_out[axis];
            begin = std::fmax(begin, in); // fmin and fmax leave out the NaN of a ray along the side of a box
            limit = std::fmin(limit, out);
        }
        return begin <= limit ? begin : ENDLESS;
    }

private:
    double m_from[3], m_in[3], m_out[3];
    bool m_is_backwards[3];
};

/**
 * A ray made ready for the triangles of one body. They are seen along the ray, which goes the most along one axis: the ray is
 * then the point (0, 0) of the two others. (S. Woop, C. Benthin, I. Wald: Watertight Ray/Triangle Intersection, JCGT 2013.)
 */
class TriangleAim {
public:
    explicit TriangleAim(const Ray &ray) {
        const double x = std::abs(ray.direction.x), y = std::abs(ray.direction.y), z = std::abs(ray.direction.z);
        m_along = z >= x && z >= y ? 2 : y >= x ? 1 : 0;
        m_across = (m_along + 1) % 3;
        m_up = (m_along + 2) % 3;
        m_from = {part(ray.from, m_across), part(ray.from, m_up), part(ray.from, m_along)};
        m_step = 1 / part(ray.direction, m_along);
        m_aside = {part(ray.direction, m_across) * m_step, part(ray.direction, m_up) * m_step};
    }

    /**
     * How far along the ray a triangle is; infinity when the ray misses it. Two triangles with a side in common judge it by the
     * same numbers, and a ray that meets the side meets both: so no ray slips through between them, and none needs a tolerance
     * that would let it meet a triangle beside it.
     */
    double meet(const float *first, const float *second, const float *third) const {
        const Vec3 a = see(first), b = see(second), c = see(third);
        const double u = side_of(b, c), v = side_of(c, a), w = side_of(a, b);
        if (std::fmin(std::fmin(u, v), w) < 0 && std::fmax(std::fmax(u, v), w) > 0)
            return ENDLESS;
        const double whole = u + v + w;
        if (whole == 0)
            return ENDLESS; // seen from its side
        const double distance = (u * a.z + v * b.z + w * c.z) / whole * m_step;
        return distance > 0 ? distance : ENDLESS;
    }

private:
    /** A point as seen along the ray; z is how far it is on the axis that the ray goes along the most. */
    Vec3 see(const float *point) const {
        const double z = point[m_along] - m_from.z;
        return {point[m_across] - m_from.x - m_aside.x * z, point[m_up] - m_from.y - m_aside.y * z, z};
    }

    /**
     * On which side of the line from a to b the ray passes, by the sign; 0 when it meets the line. With a and b exchanged it is
     * exactly the opposite number. Therefore the two products are rounded each by itself: in one expression the compiler may
     * round only one of them.
     */
    static double side_of(const Vec3 &a, const Vec3 &b) {
        const double one = a.x * b.y;
        const double other = a.y * b.x;
        return one - other;
    }

    int m_along, m_across, m_up;
    Vec3 m_from; // in the same order as see()
    Vec2 m_aside; // how far the ray goes on the two other axes for each step on the first
    double m_step;
};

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
