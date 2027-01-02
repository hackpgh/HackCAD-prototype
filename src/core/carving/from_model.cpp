#include "core/carving/from_model.h"

#include "core/eval/face_place.h"
#include "core/eval/model_steps.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <utility>
#include <variant>
#include <vector>

namespace core::carving {
namespace {

using kernel::Vec3;
using Corners = std::array<Vec3, 3>; ///< x and y counted in samples, z the height in mm.

constexpr double NOTHING = -std::numeric_limits<double>::infinity();
/** The largest distance from a triangle, in samples, that still counts as on it: what rounding needs. */
constexpr double SLACK = 1e-6;
/** What is less deep than this is flat, in mm. */
constexpr double FLAT = 1e-3;
/** At most so many pieces to a side of a triangle when it is asked how much of it is hidden. */
constexpr double MOST_PIECES = 64;

struct Grid {
    std::size_t columns, rows;
    std::vector<double> heights; ///< By rows from the lowest y on.
};

/** Twice the area of a triangle on the plane of the samples; below 0 when its corners go clockwise. */
double turn(const Vec3 &a, const Vec3 &b, const Vec3 &c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); }

/** The whole numbers from `low` to `high` that are samples. */
std::pair<std::size_t, std::size_t> span_of(double low, double high, std::size_t count) {
    const double last = static_cast<double>(count - 1);
    const double first = std::clamp(std::ceil(low - SLACK), 0.0, last + 1), end = std::clamp(std::floor(high + SLACK) + 1, 0.0, last + 1);
    return {static_cast<std::size_t>(first), static_cast<std::size_t>(std::max(first, end))};
}

/** Raises the samples that are on a triangle to it. */
void draw(Grid &grid, const Corners &at) {
    const double whole = turn(at[0], at[1], at[2]);
    const auto [low_x, high_x] = std::minmax({at[0].x, at[1].x, at[2].x});
    const auto [low_y, high_y] = std::minmax({at[0].y, at[1].y, at[2].y});
    const auto [low_z, high_z] = std::minmax({at[0].z, at[1].z, at[2].z});
    const double longest = std::max({std::hypot(at[1].x - at[0].x, at[1].y - at[0].y), std::hypot(at[2].x - at[1].x, at[2].y - at[1].y),
                                     std::hypot(at[0].x - at[2].x, at[0].y - at[2].y)});
    if (std::abs(whole) <= SLACK * SLACK || std::abs(whole) <= 1e-9 * longest * longest)
        return; // it stands upright: its edges are those of its neighbours
    const double slack = -SLACK * longest / std::abs(whole);
    const auto [first_column, last_column] = span_of(low_x, high_x, grid.columns);
    const auto [first_row, last_row] = span_of(low_y, high_y, grid.rows);
    for (auto row = first_row; row < last_row; ++row)
        for (auto column = first_column; column < last_column; ++column) {
            const Vec3 place{static_cast<double>(column), static_cast<double>(row), 0};
            const double a = turn(at[1], at[2], place) / whole, b = turn(at[2], at[0], place) / whole, c = 1 - a - b;
            if (a < slack || b < slack || c < slack)
                continue;
            auto &height = grid.heights[row * grid.columns + column];
            height = std::max(height, std::clamp(a * at[0].z + b * at[1].z + c * at[2].z, low_z, high_z));
        }
}

/** Whether something is above a place: all samples around it are higher. Nothing is above what is outside. */
bool covered(const Grid &grid, double x, double y, double z, double within) {
    if (x < 0 || y < 0 || x > static_cast<double>(grid.columns - 1) || y > static_cast<double>(grid.rows - 1))
        return false;
    const auto place = [](double at, std::size_t count) {
        return static_cast<std::size_t>(std::clamp(std::floor(at), 0.0, static_cast<double>(count - 2)));
    };
    const auto column = place(x, grid.columns), row = place(y, grid.rows);
    const auto *first = &grid.heights[row * grid.columns + column];
    return std::min({first[0], first[1], first[grid.columns], first[grid.columns + 1]}) > z + within;
}

/**
 * The share of a triangle that is hidden, from the middles of equal pieces of it. `aside` is its normal as seen from above: an
 * upright wall is hidden only when both of its sides are, as it is at the edge of what stands on it.
 */
double hidden_share(const Grid &grid, const Corners &at, const Vec3 &aside, double within) {
    const double longest = std::max({std::hypot(at[1].x - at[0].x, at[1].y - at[0].y), std::hypot(at[2].x - at[1].x, at[2].y - at[1].y),
                                     std::hypot(at[0].x - at[2].x, at[0].y - at[2].y)});
    const int pieces = static_cast<int>(std::clamp(std::ceil(longest), 1.0, MOST_PIECES));
    int hidden = 0;
    const auto look = [&](double a, double b) {
        const double c = 1 - a - b;
        const Vec3 place{a * at[0].x + b * at[1].x + c * at[2].x, a * at[0].y + b * at[1].y + c * at[2].y, a * at[0].z + b * at[1].z + c * at[2].z};
        hidden += covered(grid, place.x + aside.x, place.y + aside.y, place.z, within) && covered(grid, place.x - aside.x, place.y - aside.y, place.z, within);
    };
    for (int i = 0; i < pieces; ++i)
        for (int j = 0; i + j < pieces; ++j) {
            look((i + 1.0 / 3) / pieces, (j + 1.0 / 3) / pieces);
            if (i + j + 1 < pieces)
                look((i + 2.0 / 3) / pieces, (j + 2.0 / 3) / pieces);
        }
    return static_cast<double>(hidden) / (static_cast<double>(pieces) * pieces);
}


} // namespace

// trace: R-CAM-032.C1, C3, C4, C5, C6
std::variant<Seen, Refusal> seen_from(const kernel::Mesh &mesh, const Vec3 &toward, double spacing, const std::function<bool()> &stop) {
    using eval::model_steps::dot;
    const auto plane = eval::read_plane({0, 0, 0}, eval::unit(toward));
    const auto y_axis = eval::across(plane.normal, plane.x_axis);
    std::vector<Vec3> points;
    points.reserve(mesh.points.size());
    Vec3 low{-NOTHING, -NOTHING, -NOTHING}, high{NOTHING, NOTHING, NOTHING};
    for (const auto &point : mesh.points) {
        const Vec3 at{dot(point.position, plane.x_axis), dot(point.position, y_axis), dot(point.position, plane.normal)};
        low = {std::min(low.x, at.x), std::min(low.y, at.y), std::min(low.z, at.z)};
        high = {std::max(high.x, at.x), std::max(high.y, at.y), std::max(high.z, at.z)};
        points.push_back(at);
    }
    const double width = high.x - low.x, height = high.y - low.y;
    if (points.empty() || !(width > FLAT) || !(height > FLAT))
        return Refusal{"Nothing of the model can be seen from there."};

    // As close together as asked for, unless that were too many; a sample is at each edge.
    const auto fits = [&](double step) {
        const double across = std::ceil(width / step) + 1, down = std::ceil(height / step) + 1;
        return across <= static_cast<double>(MOST_ACROSS) && down <= static_cast<double>(MOST_ACROSS) && across * down <= static_cast<double>(MOST_SAMPLES);
    };
    double step = spacing;
    while (!fits(step))
        step *= 1.01;
    const auto count = [&](double length) { return std::max<std::size_t>(2, static_cast<std::size_t>(std::ceil(length / step - 1e-9)) + 1); };
    Grid grid{count(width), count(height), {}};
    grid.heights.assign(grid.columns * grid.rows, NOTHING);
    for (auto &at : points)
        at = {(at.x - low.x) / width * static_cast<double>(grid.columns - 1), (at.y - low.y) / height * static_cast<double>(grid.rows - 1), at.z};

    const auto asked = [&](std::size_t i) { return i % 4096 == 0 && stop && stop(); };
    const auto corners = [&](const kernel::Triangle &one) { return Corners{points[one.points[0]], points[one.points[1]], points[one.points[2]]}; };
    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        if (asked(i))
            return Refusal{};
        draw(grid, corners(mesh.triangles[i]));
    }
    const auto [lowest_seen, highest] = std::ranges::minmax(grid.heights);
    if (highest == NOTHING)
        return Refusal{"Nothing of the model can be seen from there."};
    const double lowest = std::max(lowest_seen, low.z); // with a place where there is nothing, the lowest level of the model
    if (highest - lowest < FLAT)
        return Refusal{"Seen from there the model is flat, so there is nothing to carve. Choose another side."};

    double all = 0, hidden = 0;
    const double within = 0.01 + 0.1 * step;
    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        if (asked(i))
            return Refusal{};
        const auto &one = mesh.triangles[i];
        const auto at = corners(one);
        if (std::max({at[0].z, at[1].z, at[2].z}) < low.z + FLAT)
            continue; // what it stands on
        const auto &first = mesh.points[one.points[0]].position;
        const auto normal = eval::across(eval::model_steps::minus(mesh.points[one.points[1]].position, first), eval::model_steps::minus(mesh.points[one.points[2]].position, first));
        const double area = std::sqrt(dot(normal, normal)) / 2;
        if (!(area > 0))
            continue;
        all += area;
        hidden += area * hidden_share(grid, at, {dot(normal, plane.x_axis) / (2 * area), dot(normal, y_axis) / (2 * area), 0}, within);
    }

    Seen seen{.depths = {.columns = grid.columns, .rows = grid.rows, .samples = {}, .across = width, .down = height},
              .range = highest - lowest,
              .spacing = std::max(width / static_cast<double>(grid.columns - 1), height / static_cast<double>(grid.rows - 1)),
              .hidden = all > 0 ? hidden / all : 0};
    seen.depths.samples.reserve(grid.heights.size());
    for (std::size_t row = grid.rows; row-- > 0;) // a picture has its top row first
        for (std::size_t column = 0; column < grid.columns; ++column) {
            const double share = (std::max(grid.heights[row * grid.columns + column], lowest) - lowest) / seen.range;
            seen.depths.samples.push_back(static_cast<std::uint16_t>(std::lround(share * WHITE)));
        }
    return seen;
}

} // namespace core::carving
