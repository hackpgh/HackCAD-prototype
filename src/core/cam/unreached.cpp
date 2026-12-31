/**
 * What a round bit leaves standing: at every place of the wall the widest round bit that can touch it there, compared with the bit.
 */
#include "core/cam/path.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** A place of the wall that the bit does not touch. */
struct Sample {
    Point at;
    double radius = 0; ///< Of the widest round bit that touches the wall here.
    bool facing = false; ///< It is held by a wall on the other side, not by the next one of a corner.
    Point middle = {};
};

/** Shrinks a bit that touches the wall at `s` until nothing of the edge is inside it; nothing when one of `radius` fits. */
std::optional<Sample> held(const Space &room, Point s, Point into, double radius) {
    double size = radius;
    Point other = s;
    for (int i = 0; i < 40; ++i) {
        const Point middle = s + into * size;
        const auto found = room.nearest(middle);
        if (found.distance >= size - 1e-6)
            break;
        const Point off = found.at - s;
        const double along = dot(into, off);
        // The wall goes on smoothly here.
        if (std::hypot(off.x, off.y) < 1e-3 || along <= 1e-9)
            break;
        other = found.at;
        size = std::min(size, dot(off, off) / (2 * along));
        if (size < 1e-4)
            break;
    }
    // The way of the bit leaves this much at the most, and nobody sees it.
    constexpr double SEEN = 0.03;
    if (size >= radius - SEEN)
        return {};
    const Point middle = s + into * size;
    const Point a = unit(s - middle), b = unit(other - middle);
    return Sample{.at = s, .radius = size, .facing = dot(a, b) < -0.866, .middle = middle};
}

} // namespace

// trace: R-CAM-010.C7
std::vector<Unreached> unreached(const Space &room, double radius) {
    std::vector<Unreached> result;
    const auto add = [&](std::vector<Sample> &run) {
        if (run.empty())
            return;
        const bool narrow = std::ranges::count_if(run, &Sample::facing) * 4 > static_cast<std::ptrdiff_t>(run.size());
        if (narrow)
            std::erase_if(run, [](const Sample &one) { return !one.facing; });
        // The middle of a neck as wide all along.
        const double smallest = std::ranges::min_element(run, {}, &Sample::radius)->radius;
        std::erase_if(run, [&](const Sample &one) { return one.radius > smallest + 0.005; });
        const auto tell = [&](std::size_t from, std::size_t to) {
            const Sample &least = run[(from + to) / 2];
            const Unreached one{.at = narrow ? least.middle : least.at, .width = least.radius < 0.1 ? 0 : 2 * least.radius, .corner = !narrow};
            // Both walls of a slot tell of the same place.
            const auto same = std::ranges::find_if(result, [&](const Unreached &other) { return narrow && !other.corner && apart(other.at, one.at) < 2 * radius; });
            if (same == result.end())
                result.push_back(one);
            else if (one.width < same->width)
                *same = one;
        };
        // Two corners at the end of a slot are in one run.
        std::size_t first = 0;
        for (std::size_t i = 1; i <= run.size(); ++i)
            if (i == run.size() || (!narrow && apart(run[i].at, run[i - 1].at) > 1))
                tell(std::exchange(first, i), i - 1);
        run.clear();
    };
    for (const auto &ring : room.rings()) {
        std::vector<Sample> run, first;
        bool whole = true;
        for (const auto &piece : ring) {
            const double length = length_of(piece), end = std::min(0.02 / length, 0.5);
            const int parts = std::max(2, static_cast<int>(std::ceil(length / 0.5)));
            for (int i = 0; i <= parts; ++i) {
                const double t = std::clamp(static_cast<double>(i) / parts, end, 1 - end);
                const Point way = unit(heading(piece, t));
                if (const auto one = held(room, at(piece, t), {-way.y, way.x}, radius)) {
                    run.push_back(*one);
                    continue;
                }
                // The first run may go on at the end of the ring.
                if (std::exchange(whole, false))
                    first = std::exchange(run, {});
                else
                    add(run);
            }
        }
        run.insert(run.end(), first.begin(), first.end());
        add(run);
    }
    return result;
}

} // namespace core::cam
