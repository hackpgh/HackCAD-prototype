/**
 * @file
 * The shortest way over triangles: Dijkstra's method over their corners and points on their edges, and then each corner of the way
 * moved along its edge to where the way is shortest.
 */
#include "core/electronics/wire_length.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <queue>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Vec3;

/** More than these are not walked over; a wire is then as long as the straight way. Our own limit, for speed. */
constexpr std::size_t MOST_TRIANGLES = 200000;
/** How many points an edge as long as the body gets. */
constexpr double PER_BODY = 60;
/** Corners of triangles nearer than this are one, in mm: faces of a mesh do not share theirs. */
constexpr double SAME = 1e-5;

Vec3 between(const Vec3 &a, const Vec3 &b, double part) { return {a.x + (b.x - a.x) * part, a.y + (b.y - a.y) * part, a.z + (b.z - a.z) * part}; }
double apart(const Vec3 &a, const Vec3 &b) { return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z); }
double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 way(const Vec3 &a, const Vec3 &b) { return {b.x - a.x, b.y - a.y, b.z - a.z}; }

/** The point of a triangle that is nearest to another. */
Vec3 nearest(const Vec3 &p, const Vec3 &a, const Vec3 &b, const Vec3 &c) {
    const auto on_edge = [&](const Vec3 &from, const Vec3 &to) {
        const auto along = way(from, to);
        const double size = dot(along, along);
        return between(from, to, size > 0 ? std::clamp(dot(way(from, p), along) / size, 0.0, 1.0) : 0);
    };
    const auto u = way(a, b), v = way(a, c), w = way(a, p);
    const double uu = dot(u, u), uv = dot(u, v), vv = dot(v, v), wu = dot(w, u), wv = dot(w, v), whole = uu * vv - uv * uv;
    if (whole > 0) {
        const double s = (vv * wu - uv * wv) / whole, t = (uu * wv - uv * wu) / whole;
        if (s >= 0 && t >= 0 && s + t <= 1)
            return {a.x + u.x * s + v.x * t, a.y + u.y * s + v.y * t, a.z + u.z * s + v.z * t};
    }
    const std::array edges{on_edge(a, b), on_edge(b, c), on_edge(c, a)};
    return *std::ranges::min_element(edges, {}, [&](const Vec3 &one) { return apart(p, one); });
}

double length_of(const std::vector<Vec3> &points) {
    double sum = 0;
    for (std::size_t i = 1; i < points.size(); ++i)
        sum += apart(points[i - 1], points[i]);
    return sum;
}

} // namespace

WirePath straight(const Vec3 &from, const Vec3 &to) { return {.points = {from, to}, .length = apart(from, to)}; }

WireGround::WireGround(const kernel::Mesh &mesh) {
    if (mesh.triangles.size() > MOST_TRIANGLES)
        return;
    std::map<std::array<long long, 3>, std::size_t> corners;
    Vec3 low{1e300, 1e300, 1e300}, high{-1e300, -1e300, -1e300};
    std::vector<std::size_t> node_of;
    for (const auto &point : mesh.points) {
        const auto &p = point.position;
        const auto [found, is_new] = corners.try_emplace({std::llround(p.x / SAME), std::llround(p.y / SAME), std::llround(p.z / SAME)}, m_nodes.size());
        if (is_new) {
            m_nodes.push_back(p);
            m_edges.push_back({found->second, found->second});
        }
        node_of.push_back(found->second);
        low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
        high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
    }
    const double step = apart(low, high) / PER_BODY;
    std::map<std::pair<std::size_t, std::size_t>, std::vector<std::size_t>> edges;
    for (const auto &triangle : mesh.triangles) {
        const std::array corner{node_of[triangle.points[0]], node_of[triangle.points[1]], node_of[triangle.points[2]]};
        if (corner[0] == corner[1] || corner[1] == corner[2] || corner[2] == corner[0])
            continue;
        std::vector<std::size_t> nodes(corner.begin(), corner.end());
        for (std::size_t i = 0; i < 3; ++i) {
            const std::pair<std::size_t, std::size_t> ends = std::minmax(corner[i], corner[(i + 1) % 3]);
            const auto [edge, is_new] = edges.try_emplace(ends);
            if (is_new) {
                const auto a = m_nodes[ends.first], b = m_nodes[ends.second];
                const auto pieces = static_cast<std::size_t>(std::ceil(apart(a, b) / step));
                for (std::size_t k = 1; k < pieces; ++k) {
                    edge->second.push_back(m_nodes.size());
                    m_nodes.push_back(between(a, b, double(k) / double(pieces)));
                    m_edges.push_back({ends.first, ends.second});
                }
            }
            nodes.insert(nodes.end(), edge->second.begin(), edge->second.end());
        }
        m_triangles.push_back(std::move(nodes));
    }
    m_touch.resize(m_nodes.size());
    for (std::size_t i = 0; i < m_triangles.size(); ++i)
        for (const auto node : m_triangles[i])
            m_touch[node].push_back(i);
}

WireGround::Foot WireGround::foot_of(const Vec3 &point) const {
    Foot best;
    double least = std::numeric_limits<double>::max();
    for (std::size_t i = 0; i < m_triangles.size(); ++i) {
        const auto at = nearest(point, m_nodes[m_triangles[i][0]], m_nodes[m_triangles[i][1]], m_nodes[m_triangles[i][2]]);
        if (const double away = apart(point, at); away < least) {
            least = away;
            best = {.triangle = i, .at = at};
        }
    }
    return best;
}

/** Moves each corner of a way along its edge, again and again, to where the way over it is shortest. */
void WireGround::shorten(std::vector<std::size_t> &nodes, WirePath &path) const {
    constexpr int ROUNDS = 40, HALVES = 30;
    for (int round = 0; round < ROUNDS; ++round) {
        const double before = length_of(path.points);
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            const auto [a, b] = m_edges[nodes[i]];
            if (a == b)
                continue;
            const auto &last = path.points[i + 1], &next = path.points[i + 3];
            const auto over = [&](double part) {
                const auto at = between(m_nodes[a], m_nodes[b], part);
                return apart(last, at) + apart(at, next);
            };
            double low = 0, high = 1;
            for (int k = 0; k < HALVES; ++k) {
                const double one = low + (high - low) / 3, other = high - (high - low) / 3;
                if (over(one) < over(other))
                    high = other;
                else
                    low = one;
            }
            path.points[i + 2] = between(m_nodes[a], m_nodes[b], (low + high) / 2);
        }
        if (before - length_of(path.points) < 1e-6)
            break;
    }
}

std::vector<WirePath> WireGround::paths(const Vec3 &from, const std::vector<Vec3> &to) const {
    std::vector<WirePath> result;
    if (m_triangles.empty()) {
        for (const auto &end : to)
            result.push_back(straight(from, end));
        return result;
    }
    const auto start = foot_of(from);
    constexpr double FAR = std::numeric_limits<double>::max();
    std::vector<double> least(m_nodes.size(), FAR);
    std::vector<std::size_t> last(m_nodes.size(), m_nodes.size());
    using Next = std::pair<double, std::size_t>;
    std::priority_queue<Next, std::vector<Next>, std::greater<>> open;
    for (const auto node : m_triangles[start.triangle]) {
        least[node] = apart(start.at, m_nodes[node]);
        open.emplace(least[node], node);
    }
    while (!open.empty()) {
        const auto [so_far, node] = open.top();
        open.pop();
        if (so_far > least[node])
            continue;
        for (const auto triangle : m_touch[node])
            for (const auto other : m_triangles[triangle])
                if (const double sum = so_far + apart(m_nodes[node], m_nodes[other]); sum < least[other]) {
                    least[other] = sum;
                    last[other] = node;
                    open.emplace(sum, other);
                }
    }
    for (const auto &end : to) {
        const auto goal = foot_of(end);
        if (goal.triangle == start.triangle) {
            WirePath path{.points = {from, start.at, goal.at, end}, .length = 0};
            path.length = length_of(path.points);
            result.push_back(std::move(path));
            continue;
        }
        const auto whole = [&](std::size_t node) { return least[node] == FAR ? FAR : least[node] + apart(m_nodes[node], goal.at); };
        auto node = *std::ranges::min_element(m_triangles[goal.triangle], {}, whole);
        if (whole(node) == FAR) {
            result.push_back(straight(from, end));
            continue;
        }
        std::vector<std::size_t> nodes;
        for (; node != m_nodes.size(); node = last[node])
            nodes.push_back(node);
        std::ranges::reverse(nodes);
        WirePath path{.points = {from, start.at}, .length = 0};
        for (const auto one : nodes)
            path.points.push_back(m_nodes[one]);
        path.points.push_back(goal.at);
        path.points.push_back(end);
        shorten(nodes, path);
        path.length = length_of(path.points);
        result.push_back(std::move(path));
    }
    return result;
}

} // namespace core::electronics
