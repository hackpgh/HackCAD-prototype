#include "drawing.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace render {

std::optional<Vec3> meet(const Ray &ray, const Plane &plane) {
    const double towards = dot(ray.direction, plane.normal);
    if (std::abs(towards) < 1e-6)
        return {};
    return ray.from + ray.direction * (dot(plane.origin - ray.from, plane.normal) / towards);
}

void Drawing::add(std::vector<float> &to, const Vec3 &point) {
    to.insert(to.end(), {static_cast<float>(point.x), static_cast<float>(point.y), static_cast<float>(point.z)});
}

void Drawing::line(const std::vector<Vec2> &points) {
    if (points.size() < 2)
        return;
    for (const auto &point : points)
        add(lines_, plane_.at(point));
    edges_.push_back(static_cast<std::uint32_t>(starts_.size()));
    starts_.push_back(static_cast<std::uint32_t>(lines_.size() / 3));
}

void Drawing::arc(const Vec2 &middle, const Vec2 &long_half, double short_half, double from, double by) {
    const double size = length(long_half);
    if (!(size > 0))
        return;
    const Vec2 across = Vec2{-long_half.y, long_half.x} * (short_half / size);
    const int pieces = std::max(2, static_cast<int>(std::ceil(std::abs(by) / std::numbers::pi * 48))); // the corners cannot be seen
    std::vector<Vec2> points;
    for (int i = 0; i <= pieces; ++i) {
        const double angle = from + by * i / pieces;
        points.push_back(middle + long_half * std::cos(angle) + across * std::sin(angle));
    }
    line(points);
}

void Drawing::rectangle(const Vec2 &low, const Vec2 &high) {
    const std::vector<Vec2> corners{low, {high.x, low.y}, high, {low.x, high.y}, low};
    const auto first = static_cast<std::uint32_t>(positions_.size() / 3);
    for (std::size_t i = 0; i < 4; ++i) {
        add(positions_, plane_.at(corners[i]));
        add(normals_, plane_.normal);
    }
    for (const std::uint32_t i : {0U, 1U, 2U, 0U, 2U, 3U})
        triangles_.push_back(first + i);
    const std::uint32_t face = faces_.empty() ? 1 : faces_.back() + 1;
    faces_.insert(faces_.end(), 2, face);
    line(corners);
}

std::shared_ptr<const Body> Drawing::body() const {
    if (empty())
        return {};
    return std::make_shared<const Body>(hc_mesh{positions_.size() / 3, positions_.data(), normals_.data(), faces_.size(), triangles_.data(),
                                                faces_.data(), edges_.size(), starts_.data(), edges_.data(), lines_.data()});
}

double grid_step(double at_least, GridSteps steps) {
    const double unit = steps == GridSteps::millimetres ? 1 : 25.4;
    const double wanted = std::clamp(at_least / unit, 1e-6, 1e9) * (1 - 1e-9); // a step that fits exactly is wide enough
    if (steps == GridSteps::inch_fractions && wanted <= 1)
        return unit * std::exp2(std::ceil(std::log2(wanted)));
    const double ten = std::pow(10, std::floor(std::log10(wanted)));
    for (const double factor : {1.0, 2.0, 5.0})
        if (ten * factor >= wanted)
            return unit * ten * factor;
    return unit * ten * 10;
}

std::shared_ptr<const Body> grid(const Plane &plane, double step, const Vec2 &around, int lines_each_way) {
    const double half = step * lines_each_way;
    const Vec2 middle{std::round(around.x / step) * step, std::round(around.y / step) * step};
    Drawing drawing(plane);
    for (int i = -lines_each_way; i <= lines_each_way; ++i) {
        drawing.line({{middle.x + i * step, middle.y - half}, {middle.x + i * step, middle.y + half}});
        drawing.line({{middle.x - half, middle.y + i * step}, {middle.x + half, middle.y + i * step}});
    }
    return drawing.body();
}

} // namespace render
