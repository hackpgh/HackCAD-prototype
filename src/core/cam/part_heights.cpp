#include "core/cam/part_heights.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** The side of a square of the plan that knows its triangles, in mm. */
constexpr double BIN = 2;
/** A place this beside a triangle counts as on it, in mm, so that no gap opens between two of them. */
constexpr double SEAM = 1e-6;

double outwards(Face side, double height) { return side == Face::top ? height : -height; }

/** The height of a triangle at a place; nothing beside it. */
std::optional<double> height_of(const std::array<Point, 3> &points, const std::array<double, 3> &heights, Point place) {
    const auto first = points[1] - points[0], second = points[2] - points[0], off = place - points[0];
    const double area = cutting::cross(first, second);
    const double b = cutting::cross(off, second) / area, c = cutting::cross(first, off) / area;
    const double slack = SEAM * std::max(cutting::size(first), cutting::size(second)) / std::abs(area) + 1e-9;
    if (b < -slack || c < -slack || b + c > 1 + slack)
        return {};
    return heights[0] + (heights[1] - heights[0]) * b + (heights[2] - heights[0]) * c;
}

int bin_of(double value) { return static_cast<int>(std::floor(value / BIN)); }

} // namespace

PartHeights::PartHeights(const kernel::Mesh &mesh, const Grid &grid) : grid_(grid) {
    for (const auto &triangle : mesh.triangles) {
        Slope slope;
        for (std::size_t i = 0; i < 3; ++i) {
            const auto &point = mesh.points[triangle.points[i]].position;
            slope.points[i] = {point.x, point.y};
            slope.heights[i] = point.z;
            slope.box.add(slope.points[i]);
        }
        if (std::abs(cutting::cross(slope.points[1] - slope.points[0], slope.points[2] - slope.points[0])) < 1e-12)
            continue; // a wall: what is beside it has its own triangles
        const auto number = static_cast<std::uint32_t>(slopes_.size());
        for (int up = bin_of(slope.box.low.y - SEAM); up <= bin_of(slope.box.high.y + SEAM); ++up)
            for (int across = bin_of(slope.box.low.x - SEAM); across <= bin_of(slope.box.high.x + SEAM); ++across)
                bins_[{across, up}].push_back(number);
        slopes_.push_back(slope);
    }
}

double PartHeights::height(Face side, Point place) const {
    double highest = static_cast<double>(NO_PART);
    const auto found = bins_.find({bin_of(place.x), bin_of(place.y)});
    if (found == bins_.end())
        return highest;
    for (const auto number : found->second) {
        const auto &slope = slopes_[number];
        if (place.x < slope.box.low.x - SEAM || place.x > slope.box.high.x + SEAM || place.y < slope.box.low.y - SEAM || place.y > slope.box.high.y + SEAM)
            continue;
        if (const auto height = height_of(slope.points, slope.heights, place))
            highest = std::max(highest, outwards(side, *height));
    }
    return highest;
}

const PartHeights::Tile &PartHeights::tile(Face side, int across, int up) {
    auto &tiles = tiles_[side == Face::top ? 0 : 1];
    const auto key = static_cast<std::uint32_t>(up) << 16U | static_cast<std::uint32_t>(across);
    const auto [place, added] = tiles.try_emplace(key);
    if (!added)
        return place->second;
    auto &tile = place->second;
    tile.cells.assign(static_cast<std::size_t>(Heights::SIDE) * Heights::SIDE, NO_PART);
    const int left = across * Heights::SIDE, front = up * Heights::SIDE;
    const auto low = grid_.middle(left, front), high = grid_.middle(left + Heights::SIDE - 1, front + Heights::SIDE - 1);
    std::vector<std::uint32_t> beside;
    for (int y = bin_of(low.y); y <= bin_of(high.y); ++y)
        for (int x = bin_of(low.x); x <= bin_of(high.x); ++x)
            if (const auto found = bins_.find({x, y}); found != bins_.end())
                beside.insert(beside.end(), found->second.begin(), found->second.end());
    std::ranges::sort(beside);
    beside.erase(std::ranges::unique(beside).begin(), beside.end());
    for (const auto number : beside) {
        const auto &slope = slopes_[number];
        const int first = std::max(left, grid_.column_at(slope.box.low.x) - 1), last = std::min(left + Heights::SIDE - 1, grid_.column_at(slope.box.high.x) + 1);
        const int bottom = std::max(front, grid_.row_at(slope.box.low.y) - 1), top = std::min(front + Heights::SIDE - 1, grid_.row_at(slope.box.high.y) + 1);
        for (int row = bottom; row <= top; ++row)
            for (int column = first; column <= last; ++column)
                if (const auto height = height_of(slope.points, slope.heights, grid_.middle(column, row))) {
                    auto &cell = tile.cells[static_cast<std::size_t>(row - front) * Heights::SIDE + static_cast<std::size_t>(column - left)];
                    cell = std::max(cell, static_cast<float>(outwards(side, *height)));
                }
    }
    if (std::ranges::all_of(tile.cells, [&](float one) { return one == tile.cells.front(); })) {
        tile.level = tile.cells.front();
        tile.cells = {};
    }
    cells_ += tile.cells.size();
    return tile;
}

float PartHeights::at(Face side, int column, int row) {
    const auto &one = tile(side, column / Heights::SIDE, row / Heights::SIDE);
    return one.cells.empty() ? one.level : one.cells[static_cast<std::size_t>(row % Heights::SIDE) * Heights::SIDE + static_cast<std::size_t>(column % Heights::SIDE)];
}

float PartHeights::to_edge(Face side, int column, int row, double drop) {
    auto &edges = edges_[side == Face::top ? 0 : 1];
    const auto [place, added] = edges.try_emplace(static_cast<std::uint32_t>(row) * static_cast<std::uint32_t>(grid_.columns) + static_cast<std::uint32_t>(column), static_cast<float>(drop));
    if (!added)
        return place->second;
    const auto middle = grid_.middle(column, row);
    const double low = static_cast<double>(at(side, column, row)) - drop;
    const auto lower = [&](Point way, double out) { return height(side, middle + way * out) < low; };
    double nearest = drop;
    constexpr int WAYS = 16;
    for (int i = 0; i < WAYS; ++i) {
        const double angle = 2 * std::numbers::pi * i / WAYS;
        const Point way{std::cos(angle), std::sin(angle)};
        if (!lower(way, nearest))
            continue;
        double from = 0, to = nearest;
        for (int half = 0; half < 6; ++half) {
            const double between = (from + to) / 2;
            (lower(way, between) ? to : from) = between;
        }
        nearest = to;
    }
    place->second = static_cast<float>(nearest);
    return place->second;
}

} // namespace core::cam
