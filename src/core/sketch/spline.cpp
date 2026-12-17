#include "core/sketch/spline.h"

#include "core/sketch/suggest.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <vector>

namespace sketch {
namespace {

/** The pieces through some points, with the direction at both ends where one is given. No two that follow are the same. */
std::vector<Curve> through(const std::vector<Vec> &points, std::optional<Vec> first, std::optional<Vec> last) {
    const std::size_t n = points.size();
    std::vector<double> size(n - 1), diagonal(n, 1), above(n, 0), below(n, 0);
    std::vector<Vec> bend(n); // how the direction changes at each point; first the right side of the equations for it
    for (std::size_t i = 0; i + 1 < n; ++i)
        size[i] = length(points[i + 1] - points[i]);
    const auto way = [&](std::size_t i) { return (points[i + 1] - points[i]) * (1 / size[i]); };
    for (std::size_t i = 1; i + 1 < n; ++i) {
        below[i] = size[i - 1];
        diagonal[i] = 2 * (size[i - 1] + size[i]);
        above[i] = size[i];
        bend[i] = (way(i) - way(i - 1)) * 6;
    }
    if (first) {
        diagonal[0] = 2 * size[0];
        above[0] = size[0];
        bend[0] = (way(0) - *first) * 6;
    }
    if (last) {
        diagonal[n - 1] = 2 * size[n - 2];
        below[n - 1] = size[n - 2];
        bend[n - 1] = (*last - way(n - 2)) * 6;
    }
    for (std::size_t i = 1; i < n; ++i) {
        const double by = below[i] / diagonal[i - 1];
        diagonal[i] -= by * above[i - 1];
        bend[i] = bend[i] - bend[i - 1] * by;
    }
    for (std::size_t i = n; i-- > 0;)
        bend[i] = (bend[i] - (i + 1 < n ? bend[i + 1] * above[i] : Vec{})) * (1 / diagonal[i]);
    std::vector<Curve> out;
    for (std::size_t i = 0; i + 1 < n; ++i) {
        const double h = size[i];
        const auto along = points[i + 1] - points[i];
        Curve piece{points[i], along - (bend[i] * 2 + bend[i + 1]) * (h * h / 6), {}, 0, 1, false, true,
                    bend[i] * (h * h / 2), (bend[i + 1] - bend[i]) * (h * h / 6)};
        if (length(piece.square) + length(piece.cube) <= 1e-12 * h)
            piece = {points[i], along, {}, 0, 1, true};
        out.push_back(piece);
    }
    return out;
}

} // namespace

std::vector<Curve> curves_of(const Sketch &sketch, const Entity &entity) {
    if (entity.kind != Kind::spline)
        return {curve_of(entity)};
    std::vector<Vec> points;
    for (const auto &id : entity.through)
        if (const auto at = vec(*position(sketch, {id, Spot::whole})); points.empty() || length(at - points.back()) > 1e-9)
            points.push_back(at);
    if (points.size() < 2)
        return {};
    const bool closed = entity.through.front() == entity.through.back();
    if (!closed) {
        std::optional<Vec> first, last;
        if (const auto end = tangent_end(sketch, entity, true))
            first = onward(sketch, *end);
        if (const auto end = tangent_end(sketch, entity, false))
            last = onward(sketch, *end) * -1;
        return through(points, first, last);
    }
    // Goes round often enough before and after that the ends are not felt: a point is felt a quarter as much by the next one.
    constexpr std::size_t more = 32;
    const std::size_t count = points.size() - 1;
    std::vector<Vec> round;
    for (std::size_t i = 0; i <= count + 2 * more; ++i)
        round.push_back(points[(i + count * more - more) % count]);
    const auto all = through(round, {}, {});
    return {all.begin() + static_cast<std::ptrdiff_t>(more), all.begin() + static_cast<std::ptrdiff_t>(more + count)};
}

} // namespace sketch
