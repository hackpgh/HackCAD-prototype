#include "drawing.h"

#include "cut.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <numbers>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

namespace render {

std::optional<Vec3> meet(const Ray &ray, const Plane &plane) {
    const double towards = dot(ray.direction, plane.normal);
    if (std::abs(towards) < 1e-6)
        return {};
    return ray.from + ray.direction * (dot(plane.origin - ray.from, plane.normal) / towards);
}

std::optional<Stretch> part_in_view(const Camera &camera, const Size &size, const Ray &line) {
    constexpr double ROOM = 1.5;              // times half of the view, to each side of its middle
    constexpr double CLOSEST = 0.05, FARTHEST = 20; // times the distance of the centre from the eye
    const double distance = camera.height / 2 / HALF_VIEW, aspect = size.width / size.height;
    // Where the line is seen from the eye, as a + b · t at t millimetres along it.
    struct Along {
        double a, b;
    };
    const Vec3 start = line.from - camera.centre;
    const auto along = [&](const Vec3 &axis) { return Along{dot(start, axis), dot(line.direction, axis)}; };
    const Along right = along(camera.right()), up = along(camera.up()), back = along(camera.back());
    const Along depth{distance - back.a, -back.b};
    const Along half = camera.perspective ? Along{depth.a * HALF_VIEW * ROOM, depth.b * HALF_VIEW * ROOM} : Along{camera.height / 2 * ROOM, 0};
    const Along wide{half.a * aspect, half.b * aspect};
    const Along inside[] = {{wide.a - right.a, wide.b - right.b},
                            {wide.a + right.a, wide.b + right.b},
                            {half.a - up.a, half.b - up.b},
                            {half.a + up.a, half.b + up.b},
                            {depth.a - (camera.perspective ? CLOSEST : -FARTHEST) * distance, depth.b},
                            {FARTHEST * distance - depth.a, -depth.b}};
    double from = -std::numeric_limits<double>::infinity(), to = -from;
    for (const auto &[a, b] : inside) { // all of them are above 0 in the view
        if (std::abs(b) < 1e-12) {
            if (a < 0)
                return {};
        } else if (b > 0) {
            from = std::max(from, -a / b);
        } else {
            to = std::min(to, -a / b);
        }
    }
    if (!(from < to) || !std::isfinite(from) || !std::isfinite(to))
        return {};
    return Stretch{line.from + line.direction * from, line.from + line.direction * to};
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

void Drawing::line_in_space(const std::vector<Vec3> &points) {
    if (points.size() < 2)
        return;
    for (const auto &point : points)
        add(lines_, point);
    edges_.push_back(static_cast<std::uint32_t>(starts_.size()));
    starts_.push_back(static_cast<std::uint32_t>(lines_.size() / 3));
}

std::vector<Vec2> arc_points(const Vec2 &middle, const Vec2 &long_half, double short_half, double from, double by) {
    const double size = length(long_half);
    if (!(size > 0))
        return {};
    const Vec2 across = Vec2{-long_half.y, long_half.x} * (short_half / size);
    const int pieces = std::max(2, static_cast<int>(std::ceil(std::abs(by) / std::numbers::pi * 48))); // the corners cannot be seen
    std::vector<Vec2> points;
    for (int i = 0; i <= pieces; ++i) {
        const double angle = from + by * i / pieces;
        points.push_back(middle + long_half * std::cos(angle) + across * std::sin(angle));
    }
    return points;
}

void Drawing::arc(const Vec2 &middle, const Vec2 &long_half, double short_half, double from, double by) {
    line(arc_points(middle, long_half, short_half, from, by));
}

void Drawing::dashed(const std::vector<Vec2> &points, double dash) {
    const double step = dash * 5 / 3;
    if (points.size() < 2 || !(dash > 0))
        return;
    double all = 0;
    for (std::size_t i = 0; i + 1 < points.size(); ++i)
        all += length(points[i + 1] - points[i]);
    if (all / step > 2000) // so small on the screen that nobody sees a gap, or so large that most of it is out of sight
        return line(points);
    std::vector<Vec2> piece{points[0]};
    double left = dash;
    bool on = true;
    for (std::size_t i = 0; i + 1 < points.size(); ++i) {
        const double size = length(points[i + 1] - points[i]);
        double done = 0;
        while (size - done > left) {
            done += left;
            const auto at = points[i] + (points[i + 1] - points[i]) * (done / size);
            if (on) {
                piece.push_back(at);
                line(piece);
            }
            piece = {at};
            on = !on;
            left = on ? dash : step - dash;
        }
        left -= size - done;
        if (on)
            piece.push_back(points[i + 1]);
    }
    if (on)
        line(piece);
}

void Drawing::fill(const std::vector<Vec2> &outline) {
    std::vector<Vec2> corners;
    for (const auto &point : outline)
        if (corners.empty() || length(point - corners.back()) > 1e-9)
            corners.push_back(point);
    while (corners.size() > 1 && length(corners.front() - corners.back()) <= 1e-9)
        corners.pop_back();
    if (corners.size() < 3)
        return;
    const auto turn = [](const Vec2 &a, const Vec2 &b, const Vec2 &c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); };
    double area = 0;
    for (std::size_t i = 0; i < corners.size(); ++i)
        area += turn({}, corners[i], corners[(i + 1) % corners.size()]);
    if (area < 0)
        std::reverse(corners.begin(), corners.end());

    const auto first = static_cast<std::uint32_t>(positions_.size() / 3);
    for (const auto &corner : corners) {
        add(positions_, plane_.at(corner));
        add(normals_, plane_.normal);
    }
    const std::uint32_t face = next_face();
    std::vector<std::uint32_t> left(corners.size());
    std::iota(left.begin(), left.end(), 0U);
    // Cuts off one corner after the other whose triangle has no other corner in it.
    for (std::size_t at = 0, tried = 0; left.size() >= 3;) {
        const std::size_t n = left.size();
        at %= n;
        const auto i = left[(at + n - 1) % n], j = left[at], k = left[(at + 1) % n];
        const auto &a = corners[i], &b = corners[j], &c = corners[k];
        const double size = turn(a, b, c);
        const bool free = size > 0 && std::none_of(left.begin(), left.end(), [&](std::uint32_t other) {
            const auto &p = corners[other];
            return other != i && other != j && other != k && turn(a, b, p) > 0 && turn(b, c, p) > 0 && turn(c, a, p) > 0;
        });
        if (!free && size != 0 && ++tried <= n) { // after a whole round only rounding is in the way
            ++at;
            continue;
        }
        if (size > 0) {
            for (const std::uint32_t corner : {i, j, k})
                triangles_.push_back(first + corner);
            faces_.push_back(face);
        }
        left.erase(left.begin() + static_cast<std::ptrdiff_t>(at));
        tried = 0;
    }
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
    const std::uint32_t face = next_face();
    faces_.insert(faces_.end(), 2, face);
    line(corners);
}

void Drawing::face(const Body &body, std::uint32_t number, const Cut *cut) {
    if (number == 0 || number >= body.faces.size())
        return;
    const auto at = [](const float (&point)[3]) { return Vec3{point[0], point[1], point[2]}; };
    // Where the way from one point to another goes through the cut, which is between them.
    const auto through = [&](const Vec3 &a, const Vec3 &b) { return a + (b - a) * (cut->ahead(a) / (cut->ahead(a) - cut->ahead(b))); };
    const auto hides = [&](const Vec3 &point) { return cut && cut->hides(point); };

    const std::uint32_t mine = next_face();
    const auto [first, count] = body.faces[number];
    for (std::uint32_t i = first; i < first + count; i += 3) {
        std::vector<Vec3> left; // of the triangle: three corners, or four when the cut takes one of them away
        for (std::uint32_t k = 0; k < 3; ++k) {
            const Vec3 a = at(body.vertices[body.triangles[i + k]].position), b = at(body.vertices[body.triangles[i + (k + 1) % 3]].position);
            if (!hides(a))
                left.push_back(a);
            if (hides(a) != hides(b))
                left.push_back(through(a, b));
        }
        const auto start = static_cast<std::uint32_t>(positions_.size() / 3);
        for (const auto &corner : left) {
            add(positions_, corner);
            add(normals_, at(body.vertices[body.triangles[i]].normal));
        }
        for (std::uint32_t k = 1; k + 1 < left.size(); ++k) {
            triangles_.insert(triangles_.end(), {start, start + k, start + k + 1});
            faces_.push_back(mine);
        }
    }
    for (const std::uint32_t edge : body.face_edges[number]) {
        std::vector<Vec3> points;
        const auto [begin, pieces] = body.edges[edge];
        for (std::uint32_t i = begin; i < begin + pieces; ++i) {
            const Vec3 a = at(body.segments[i].from), b = at(body.segments[i].to);
            if (points.empty() && !hides(a))
                points.push_back(a);
            if (hides(a) != hides(b))
                points.push_back(through(a, b));
            if (!hides(b))
                points.push_back(b);
            else
                line_in_space(std::exchange(points, {}));
        }
        line_in_space(points);
    }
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

GridSpan grid_span(const Camera &camera, const Size &size, const Plane &plane, const Vec3 &seen, double apart, GridSteps steps, double reach) {
    const double pixel = camera.pixel(seen, size);
    const double step = grid_step(apart * pixel, steps);
    const auto at = plane.from(seen);
    return {.step = step,
            .around = {std::round(at.x / step) * step, std::round(at.y / step) * step},
            .lines = int(std::ceil(reach * std::hypot(size.width, size.height) * pixel / step))};
}

GridBand grid_band(const Plane &plane, double step, const Vec2 &around, double inner, double outer) {
    constexpr double CLOSE = 1e-9; // of a step: a line on the inner square belongs to the band inside it
    Drawing lines(plane), along_x(plane), along_y(plane);
    // The lines along y (`vertical`) or along x; `middle` is the middle across them and `along_middle` the one along them.
    const auto cross = [&](double middle, double along_middle, bool vertical) {
        const auto first = long(std::ceil((middle - outer) / step - CLOSE)), last = long(std::floor((middle + outer) / step + CLOSE));
        for (long k = first; k <= last; ++k) {
            const double at = double(k) * step;
            Drawing &into = k != 0 ? lines : vertical ? along_y : along_x;
            const auto put = [&](double from, double to) {
                into.line(vertical ? std::vector<Vec2>{{at, from}, {at, to}} : std::vector<Vec2>{{from, at}, {to, at}});
            };
            if (inner > 0 && std::abs(at - middle) <= inner + CLOSE * step) { // crosses the hole
                put(along_middle - outer, along_middle - inner);
                put(along_middle + inner, along_middle + outer);
            } else
                put(along_middle - outer, along_middle + outer);
        }
    };
    cross(around.x, around.y, true);
    cross(around.y, around.x, false);
    return {.lines = lines.body(), .along_x = along_x.body(), .along_y = along_y.body()};
}

} // namespace render
