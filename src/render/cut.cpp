#include "cut.h"

#include "drawing.h"
#include "scene.h"
#include "section.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace render {
namespace {

/** A piece of the outline that goes up. */
struct Side {
    Vec2 low, high;
    /** Where it is at a height; exactly its end at the height of that. */
    double x(double y) const {
        if (y == low.y)
            return low.x;
        return y == high.y ? high.x : low.x + (high.x - low.x) * (y - low.y) / (high.y - low.y);
    }
};

/** The surface between two sides, from one height to another, both given by their place in the list of heights. */
struct Span {
    std::size_t left, right, from, to;
};

/** The heights at which a side begins or ends, and the surface inside the outline as spans between them. */
struct Filling {
    std::vector<Side> sides;
    std::vector<double> heights;
    std::vector<Span> spans;

    explicit Filling(const Section &section) {
        for (const auto &[a, b] : section.pieces) {
            if (a.y == b.y)
                continue; // the sides that it joins bound the surface
            sides.push_back(a.y < b.y ? Side{a, b} : Side{b, a});
            heights.insert(heights.end(), {a.y, b.y});
        }
        std::ranges::sort(heights);
        heights.erase(std::unique(heights.begin(), heights.end()), heights.end());
        std::ranges::sort(sides, {}, [](const Side &side) { return side.low.y; });
        sweep();
    }

    /** Goes up through the heights. A point is inside when an odd number of sides is to the left of it. */
    void sweep() {
        struct Open {
            std::size_t right = 0, from = 0, seen = 0;
        };
        struct Crossing {
            double x;
            std::size_t side;
        };
        std::vector<Open> open(sides.size()); // by the side on the left
        std::vector<std::size_t> active, lefts, before;
        std::vector<Crossing> across;
        std::size_t next = 0;
        for (std::size_t level = 0; level < heights.size(); ++level) {
            const double here = heights[level];
            std::erase_if(active, [&](std::size_t side) { return sides[side].high.y <= here; });
            for (; next < sides.size() && sides[next].low.y <= here; ++next)
                active.push_back(next);
            across.clear();
            const double middle = level + 1 < heights.size() ? (here + heights[level + 1]) / 2 : here;
            for (const auto side : active)
                across.push_back({sides[side].x(middle), side});
            std::ranges::sort(across, {}, &Crossing::x);
            std::swap(lefts, before);
            lefts.clear();
            // A span goes on while the same two sides bound it; `seen` is the last level at which they did, plus one.
            for (std::size_t i = 0; i + 1 < across.size(); i += 2) {
                const auto left = across[i].side, right = across[i + 1].side;
                Open &now = open[left];
                if (now.seen != level || level == 0 || now.right != right) {
                    if (now.seen == level && level > 0)
                        spans.push_back({left, now.right, now.from, level});
                    now = {.right = right, .from = level, .seen = level};
                }
                now.seen = level + 1;
                lefts.push_back(left);
            }
            for (const auto left : before)
                if (open[left].seen == level)
                    spans.push_back({left, open[left].right, open[left].from, level});
        }
    }
};

/** Any direction at a right angle to another. */
Vec3 beside(const Vec3 &normal) {
    const bool upright = std::abs(normal.z) > 0.9;
    return normalized(cross(upright ? Vec3{0, 1, 0} : Vec3{0, 0, 1}, normal));
}

} // namespace

std::shared_ptr<const Body> cap(const Body &body, const Cut &cut) {
    const Plane plane{.origin = cut.normal * cut.distance, .x = beside(cut.normal), .normal = cut.normal};
    const Section outline = section(body, plane);
    const Filling filling(outline);
    if (filling.spans.empty())
        return nullptr;

    // Every corner of a span is a point of all spans that touch it, or single pixels would stay open between them.
    std::vector<std::vector<double>> points(filling.heights.size());
    for (const auto &[left, right, from, to] : filling.spans)
        for (const auto level : {from, to})
            for (const auto side : {left, right})
                points[level].push_back(filling.sides[side].x(filling.heights[level]));
    std::vector<float> positions, normals;
    std::vector<std::uint32_t> first, triangles;
    for (std::size_t level = 0; level < points.size(); ++level) {
        auto &here = points[level];
        std::ranges::sort(here);
        here.erase(std::unique(here.begin(), here.end()), here.end());
        first.push_back(static_cast<std::uint32_t>(positions.size() / 3));
        for (const double x : here) {
            const Vec3 at = plane.at({x, filling.heights[level]});
            positions.insert(positions.end(), {static_cast<float>(at.x), static_cast<float>(at.y), static_cast<float>(at.z)});
            normals.insert(normals.end(), {static_cast<float>(cut.normal.x), static_cast<float>(cut.normal.y), static_cast<float>(cut.normal.z)});
        }
    }
    for (const auto &[left, right, from, to] : filling.spans) {
        const auto place = [&](std::size_t side, std::size_t level) {
            const auto &here = points[level];
            const double x = filling.sides[side].x(filling.heights[level]);
            return first[level] + static_cast<std::uint32_t>(std::ranges::lower_bound(here, x) - here.begin());
        };
        const auto x = [&](std::uint32_t point, std::size_t level) { return points[level][point - first[level]]; };
        std::uint32_t low = place(left, from), high = place(left, to);
        const std::uint32_t low_end = place(right, from), high_end = place(right, to);
        while (low < low_end || high < high_end) { // to the right, along the bottom or the top, whose next point is nearer
            if (high >= high_end || (low < low_end && x(low + 1, from) <= x(high + 1, to))) {
                triangles.insert(triangles.end(), {low, low + 1, high});
                ++low;
            } else {
                triangles.insert(triangles.end(), {low, high + 1, high});
                ++high;
            }
        }
    }

    const std::vector<std::uint32_t> faces(triangles.size() / 3, 1);
    const std::uint32_t no_lines = 0;
    auto made = std::make_shared<Body>(hc_mesh{positions.size() / 3, positions.data(), normals.data(), faces.size(), triangles.data(),
                                               faces.data(), 0, &no_lines, nullptr, nullptr});
    for (const auto &[a, b] : outline.pieces) {
        const Vec3 from = plane.at(a), to = plane.at(b);
        made->segments.push_back({{static_cast<float>(from.x), static_cast<float>(from.y), static_cast<float>(from.z)},
                                  {static_cast<float>(to.x), static_cast<float>(to.y), static_cast<float>(to.z)},
                                  0});
    }
    made->edges = {Range{}, Range{0, static_cast<std::uint32_t>(made->segments.size())}};
    return made;
}

} // namespace render
