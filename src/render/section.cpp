#include "section.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace render {

Plane middle_front(const Bounds &bounds) {
    const Vec3 middle = (bounds.low + bounds.high) * 0.5;
    return {.origin = middle, .x = {1, 0, 0}, .normal = {0, -1, 0}};
}

Section section(const Body &body, const Plane &plane, const std::vector<std::uint32_t> &leave_out) {
    Section result;
    const auto point = [&](std::uint32_t index) {
        const auto &at = body.vertices[index].position;
        return Vec3{at[0], at[1], at[2]};
    };
    const Vec3 up = plane.y();
    const auto along = [&](const Vec3 &at) { return Vec2{dot(at - plane.origin, plane.x), dot(at - plane.origin, up)}; };
    bool first = true;
    const auto grow = [&](const Vec2 &at) {
        result.low = first ? at : Vec2{std::min(result.low.x, at.x), std::min(result.low.y, at.y)};
        result.high = first ? at : Vec2{std::max(result.high.x, at.x), std::max(result.high.y, at.y)};
        first = false;
    };
    const auto left_out = [&](std::size_t index) {
        return std::any_of(leave_out.begin(), leave_out.end(), [&](std::uint32_t face) {
            return face < body.faces.size() && body.faces[face].first <= index && index < std::size_t(body.faces[face].first) + body.faces[face].count;
        });
    };
    for (std::size_t i = 0; i + 2 < body.triangles.size(); i += 3) {
        if (left_out(i))
            continue;
        const std::array<Vec3, 3> corner{point(body.triangles[i]), point(body.triangles[i + 1]), point(body.triangles[i + 2])};
        std::array<double, 3> side{};
        for (std::size_t k = 0; k < 3; ++k)
            side[k] = dot(corner[k] - plane.origin, plane.normal);
        // A corner on the plane counts as in front of it, so that an edge on the plane is cut once and a corner is not cut twice.
        std::vector<Vec2> cuts;
        for (std::size_t k = 0; k < 3; ++k) {
            const std::size_t next = (k + 1) % 3;
            if ((side[k] >= 0) == (side[next] >= 0))
                continue;
            // From the corner in front to the one behind, so that the triangle on the other side of this edge gets the very same point.
            const std::size_t front = side[k] >= 0 ? k : next, behind = front == k ? next : k;
            const double share = side[front] / (side[front] - side[behind]);
            cuts.push_back(along(corner[front] + (corner[behind] - corner[front]) * share));
        }
        if (cuts.size() != 2)
            continue;
        grow(cuts[0]);
        grow(cuts[1]);
        result.pieces.emplace_back(cuts[0], cuts[1]);
    }
    return result;
}

void join(Section &into, const Section &more) {
    if (more.pieces.empty())
        return;
    if (into.pieces.empty()) {
        into.low = more.low;
        into.high = more.high;
    } else {
        into.low = {std::min(into.low.x, more.low.x), std::min(into.low.y, more.low.y)};
        into.high = {std::max(into.high.x, more.high.x), std::max(into.high.y, more.high.y)};
    }
    into.pieces.insert(into.pieces.end(), more.pieces.begin(), more.pieces.end());
}

std::vector<double> crossings(const Section &section, double height) {
    std::vector<double> found;
    for (const auto &[from, to] : section.pieces)
        if (from.y != to.y && std::min(from.y, to.y) <= height && height <= std::max(from.y, to.y))
            found.push_back(from.x + (to.x - from.x) * (height - from.y) / (to.y - from.y));
    std::sort(found.begin(), found.end());
    found.erase(std::unique(found.begin(), found.end(), [](double a, double b) { return b - a < 1e-6; }), found.end());
    return found;
}

} // namespace render
