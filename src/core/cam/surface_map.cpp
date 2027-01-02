#include "core/cam/surface_map.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** So near to the edge of the grid counts as in it, in mm. */
constexpr double EDGE = 1e-6;

/** The angles at which an arc is as far along one axis as a grid line, as parts of its way. */
void arc_crossings(std::vector<double> &found, double start, double sweep, double radius, double line, bool along_x) {
    if (std::abs(line) >= radius)
        return;
    const double turned = along_x ? std::acos(line / radius) : std::asin(line / radius);
    for (const double angle : {turned, along_x ? -turned : std::numbers::pi - turned})
        for (int turn = -2; turn <= 2; ++turn)
            if (const double part = (angle + turn * 2 * std::numbers::pi - start) / sweep; part > 0 && part < 1)
                found.push_back(part);
}

} // namespace

Surface::Surface(const cutting::Box &area, int columns, int rows, std::vector<double> heights)
    : area_(area), columns_(columns), rows_(rows), wide_(area.width() / (columns - 1)), deep_(area.height() / (rows - 1)), heights_(std::move(heights)) {}

double Surface::lowest() const { return *std::ranges::min_element(heights_); }
double Surface::highest() const { return *std::ranges::max_element(heights_); }

bool Surface::holds(Point p) const { return p.x >= area_.low.x - EDGE && p.x <= area_.high.x + EDGE && p.y >= area_.low.y - EDGE && p.y <= area_.high.y + EDGE; }

Surface::Cell Surface::cell_at(Point p) const {
    const auto place = [](double way, double size, int count) { return std::clamp(static_cast<int>(std::floor(way / size)), 0, count - 2); };
    return {place(p.x - area_.low.x, wide_, columns_), place(p.y - area_.low.y, deep_, rows_)};
}

// trace: R-CAM-037.C8
double Surface::at(Point p) const {
    p = {std::clamp(p.x, area_.low.x, area_.high.x), std::clamp(p.y, area_.low.y, area_.high.y)};
    const auto [column, row] = cell_at(p);
    const double u = (p.x - area_.low.x) / wide_ - column, v = (p.y - area_.low.y) / deep_ - row;
    return (height(column, row) * (1 - u) + height(column + 1, row) * u) * (1 - v) + (height(column, row + 1) * (1 - u) + height(column + 1, row + 1) * u) * v;
}

std::vector<double> Surface::crossings(Point from, const Move &move) const {
    std::vector<double> found{0, 1};
    const auto arm = from - move.centre;
    const double radius = cutting::size(arm), start = std::atan2(arm.y, arm.x);
    const auto cross = [&](double line, bool along_x) {
        if (move.sweep != 0)
            return arc_crossings(found, start, move.sweep, radius, line - (along_x ? move.centre.x : move.centre.y), along_x);
        const double a = along_x ? from.x : from.y, b = along_x ? move.to.x : move.to.y;
        if ((line - a) * (line - b) < 0)
            found.push_back((line - a) / (b - a));
    };
    for (int i = 1; i + 1 < columns_; ++i)
        cross(area_.low.x + i * wide_, true);
    for (int i = 1; i + 1 < rows_; ++i)
        cross(area_.low.y + i * deep_, false);
    std::ranges::sort(found);
    // Nothing shorter than what a machine can tell apart.
    const double length = move.sweep != 0 ? std::abs(move.sweep) * radius : cutting::apart(from, move.to);
    std::vector<double> result{0};
    for (const double one : found)
        if ((one - result.back()) * length > 1e-4 && (1 - one) * length > 1e-4)
            result.push_back(one);
    result.push_back(1);
    return result;
}

// trace: R-CAM-037.C8
int Surface::parts(Point from, const Move &move) const {
    const auto [column, row] = cell_at(point_on(from, move, 0.5));
    const double a = height(column, row), b = height(column + 1, row), c = height(column, row + 1), d = height(column + 1, row + 1);
    const double twist = (a - b - c + d) / (wide_ * deep_);
    double bend = 0; // how far the height is from a straight line over the whole piece, at the most
    if (move.sweep == 0)
        bend = std::abs(twist * (move.to.x - from.x) * (move.to.y - from.y)) / 4;
    else {
        const double radius = cutting::apart(from, move.centre);
        const double x = move.centre.x - area_.low.x - column * wide_, y = move.centre.y - area_.low.y - row * deep_;
        const double slope = std::hypot((b - a) / wide_ + twist * y, (c - a) / deep_ + twist * x);
        bend = move.sweep * move.sweep * (radius * slope + 2 * std::abs(twist) * radius * radius) / 8;
    }
    return std::max(1, static_cast<int>(std::ceil(std::sqrt(bend / LEVEL_ERROR))));
}

std::vector<Point> grid_points(const cutting::Box &area, int columns, int rows) {
    std::vector<Point> result;
    for (int row = 0; row < rows; ++row)
        for (int column = 0; column < columns; ++column)
            result.push_back({area.low.x + area.width() * column / (columns - 1), area.low.y + area.height() * row / (rows - 1)});
    return result;
}

Point point_on(Point from, const Move &move, double part) {
    if (part >= 1)
        return move.to;
    if (move.sweep == 0)
        return from + (move.to - from) * part;
    const auto arm = from - move.centre;
    const double c = std::cos(move.sweep * part), s = std::sin(move.sweep * part);
    return move.centre + Point{arm.x * c - arm.y * s, arm.x * s + arm.y * c};
}

cutting::Box cut_box(const Path &path) {
    cutting::Box box;
    Point at;
    for (const auto &move : path.moves) {
        if (move.motion != Motion::rapid) {
            box.add(at);
            box.add(move.to);
            if (move.sweep != 0) {
                // Where the arc is farthest out along an axis.
                const auto arm = at - move.centre;
                const double start = std::atan2(arm.y, arm.x), radius = cutting::size(arm), quarter = std::numbers::pi / 2;
                const int first = static_cast<int>(std::ceil(std::min(start, start + move.sweep) / quarter));
                const int last = static_cast<int>(std::floor(std::max(start, start + move.sweep) / quarter));
                for (int i = first; i <= last; ++i)
                    box.add(move.centre + Point{radius * std::cos(i * quarter), radius * std::sin(i * quarter)});
            }
        }
        at = move.to;
    }
    return box;
}

// trace: R-CAM-037.C8
Path levelled(const Path &path, const Surface &surface, double clear) {
    auto result = path;
    result.moves.clear();
    const double low = surface.lowest(), high = surface.highest();
    Point at;
    double z = 0; // of the flat path
    for (const auto &move : path.moves) {
        const bool stays = move.sweep == 0 && cutting::apart(at, move.to) < 1e-9;
        auto whole = move;
        if (move.motion == Motion::rapid) {
            if (move.z < clear - 1e-9)
                whole.z += stays ? surface.at(move.to) : std::max(high, 0.0);
            result.moves.push_back(whole);
        } else if (stays || high - low < 1e-9) {
            whole.z += surface.at(move.to);
            result.moves.push_back(whole);
        } else {
            const auto ends = surface.crossings(at, move);
            for (std::size_t i = 1; i < ends.size(); ++i) {
                const double begin = ends[i - 1], length = ends[i] - begin;
                auto piece = move;
                piece.to = point_on(at, move, ends[i]);
                piece.sweep = move.sweep * length;
                const int parts = surface.parts(point_on(at, move, begin), piece);
                for (int k = 1; k <= parts; ++k) {
                    const double part = k == parts ? ends[i] : begin + length * k / parts;
                    auto one = move;
                    one.to = point_on(at, move, part);
                    one.sweep = move.sweep * length / parts;
                    one.z = z + (move.z - z) * part + surface.at(one.to);
                    result.moves.push_back(one);
                }
            }
        }
        at = move.to;
        z = move.z;
    }
    return result;
}

} // namespace core::cam
