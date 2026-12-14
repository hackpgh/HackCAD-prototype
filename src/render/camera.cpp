#include "camera.h"

#include <algorithm>
#include <numbers>

namespace render {
namespace {

constexpr double SMALLEST = 1e-3, LARGEST = 1e8; // of the height, in millimetres

double radians(double degrees) { return degrees * std::numbers::pi / 180; }

/** An angle in the range from -180 to 180. */
double wrapped(double degrees) { return std::remainder(degrees, 360); }

} // namespace

Direction direction(StandardView view) {
    switch (view) {
    case StandardView::front:
        return {0, 0};
    case StandardView::top:
        return {0, 90};
    case StandardView::right:
        return {90, 0};
    case StandardView::isometric:
        return corner(1, -1, 1);
    case StandardView::back:
        return {180, 0};
    case StandardView::bottom:
        return {0, -90};
    case StandardView::left:
        return {-90, 0};
    }
    return {};
}

Direction corner(int x, int y, int z) {
    // atan(1 / sqrt(2)): the same angle to all three axes
    static const double SLOPE = std::atan(std::numbers::sqrt2 / 2) * 180 / std::numbers::pi;
    return {std::atan2(x, -y) * 180 / std::numbers::pi, z * SLOPE};
}

Vec3 Camera::right() const { return {std::cos(radians(azimuth)), std::sin(radians(azimuth)), 0}; }

Vec3 Camera::back() const {
    const double a = radians(azimuth), e = radians(elevation);
    return {std::cos(e) * std::sin(a), -std::cos(e) * std::cos(a), std::sin(e)};
}

Vec3 Camera::up() const { return cross(back(), right()); }

Vec3 Camera::eye() const { return centre + back() * (height / 2 / HALF_VIEW); }

Projected Camera::project(const Vec3 &point, const Size &size) const {
    const Vec3 from_centre = point - centre;
    const double distance = height / 2 / HALF_VIEW, depth = distance - dot(from_centre, back());
    const double scale = size.height / height * (perspective ? distance / depth : 1);
    return {{size.width / 2 + dot(from_centre, right()) * scale, size.height / 2 - dot(from_centre, up()) * scale}, depth};
}

Ray Camera::ray(const Vec2 &at, const Size &size) const {
    const double scale = height / size.height;
    const Vec3 on_plane =
        centre + right() * ((at.x - size.width / 2) * scale) + up() * ((size.height / 2 - at.y) * scale);
    if (perspective)
        return {eye(), normalized(on_plane - eye())};
    return {on_plane + back() * LARGEST, -back()};
}

Vec3 Camera::unproject(const Vec2 &at, const Vec3 &like, const Size &size) const {
    const double scale = pixel(like, size);
    const Vec3 middle = perspective ? eye() - back() * dot(eye() - like, back()) : centre - back() * dot(centre - like, back());
    return middle + right() * ((at.x - size.width / 2) * scale) + up() * ((size.height / 2 - at.y) * scale);
}

double Camera::pixel(const Vec3 &at, const Size &size) const {
    if (!perspective)
        return height / size.height;
    return std::max(dot(eye() - at, back()), 0.0) * 2 * HALF_VIEW / size.height;
}

void Camera::orbit(const Vec3 &pivot, double by_azimuth, double by_elevation) {
    const Vec3 arm = centre - pivot;
    const double x = dot(arm, right()), y = dot(arm, up()), z = dot(arm, back());
    azimuth = wrapped(azimuth + by_azimuth);
    elevation = std::clamp(elevation + by_elevation, -90.0, 90.0);
    centre = pivot + right() * x + up() * y + back() * z;
}

void Camera::pan(const Vec3 &point, const Vec2 &from, const Vec2 &to, const Size &size) {
    centre = centre - (unproject(to, point, size) - unproject(from, point, size));
}

void Camera::zoom(const Vec3 &point, double factor) {
    factor = height / std::clamp(height / factor, SMALLEST, LARGEST);
    centre = point + (centre - point) * (1 / factor);
    height /= factor;
}

void Camera::focus(const Vec3 &point) {
    const double nearer = dot(point - centre, back());
    const double distance = height / 2 / HALF_VIEW - nearer;
    if (perspective && distance <= 0)
        return; // behind the eye
    centre = centre + back() * nearer;
    if (perspective)
        height = distance * 2 * HALF_VIEW;
}

void Camera::set_perspective(bool on, const Vec3 &same_size_at) {
    focus(same_size_at);
    perspective = on;
}

void Camera::fit(std::span<const Vec3> points, const Size &size) {
    if (points.empty())
        return;
    Vec3 low = points.front(), high = low;
    for (const Vec3 &p : points) {
        low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
        high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
    }
    centre = (low + high) * 0.5;
    // Far enough back for all points to be in front of the eye; the steps below come closer.
    height = std::clamp(length(high - low) * 1.5, 1.0, LARGEST);
    const double wanted = 0.85 * std::min(size.width, size.height);
    for (int i = 0; i < 8; ++i) { // in perspective every step changes what is near and far, but quickly less
        Vec2 from{LARGEST, LARGEST}, to{-LARGEST, -LARGEST};
        for (const Vec3 &p : points) {
            const Vec2 at = project(p, size).at;
            from = {std::min(from.x, at.x), std::min(from.y, at.y)};
            to = {std::max(to.x, at.x), std::max(to.y, at.y)};
        }
        centre = unproject((from + to) * 0.5, centre, size);
        const double extent = std::max(to.x - from.x, to.y - from.y);
        if (extent < 1e-6 * wanted)
            break; // a single point
        height = std::clamp(height * extent / wanted, SMALLEST, LARGEST);
    }
}

void Camera::turn_to(const Direction &to, const Vec3 &pivot) {
    orbit(pivot, wrapped(to.azimuth - azimuth), to.elevation - elevation);
    azimuth = to.azimuth; // free of rounding
    elevation = to.elevation;
}

std::array<float, 16> Camera::matrix(const Size &size, double near_depth, double far_depth) const {
    const double distance = height / 2 / HALF_VIEW, range = far_depth - near_depth;
    const Vec3 r = right(), u = up(), b = back();
    const double sx = 2 / height * size.height / size.width, sy = 2 / height;
    // Each row gives one clip coordinate as row · (x, y, z, 1), with everything relative to the centre first.
    const auto row = [&](const Vec3 &v, double constant) {
        return std::array<double, 4>{v.x, v.y, v.z, constant - dot(v, centre)};
    };
    std::array<std::array<double, 4>, 4> rows;
    if (perspective) {
        rows[0] = row(r * (sx * distance), 0);
        rows[1] = row(u * (sy * distance), 0);
        rows[2] = row(b * (near_depth / range), near_depth * (far_depth - distance) / range);
        rows[3] = row(-b, distance);
    } else {
        rows[0] = row(r * sx, 0);
        rows[1] = row(u * sy, 0);
        rows[2] = row(b * (1 / range), (far_depth - distance) / range);
        rows[3] = {0, 0, 0, 1};
    }
    std::array<float, 16> result{};
    for (std::size_t column = 0; column < 4; ++column)
        for (std::size_t line = 0; line < 4; ++line)
            result[column * 4 + line] = static_cast<float>(rows[line][column]);
    return result;
}

Camera between(const Camera &from, const Camera &to, double part) {
    if (part >= 1)
        return to;
    Camera camera = to;
    camera.centre = from.centre + (to.centre - from.centre) * part;
    camera.azimuth = from.azimuth + wrapped(to.azimuth - from.azimuth) * part;
    camera.elevation = from.elevation + (to.elevation - from.elevation) * part;
    camera.height = from.height * std::pow(to.height / from.height, part);
    return camera;
}

} // namespace render
