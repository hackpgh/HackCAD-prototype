#include "camera.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <numbers>
#include <optional>
#include <span>
#include <utility>

namespace render {
namespace {

constexpr double SMALLEST = 1e-3, LARGEST = 1e8; // of the height, in millimetres

double radians(double degrees) { return degrees * std::numbers::pi / 180; }

/** An angle in the range from -180 to 180. */
double wrapped(double degrees) { return std::remainder(degrees, 360); }

double degrees(double radians) { return radians * 180 / std::numbers::pi; }

/** A vector turned about an axis of length 1, counter-clockwise when the axis points at the viewer (Rodrigues). */
Vec3 turned(const Vec3 &v, const Vec3 &axis, double angle) {
    return v * std::cos(angle) + cross(axis, v) * std::sin(angle) + axis * (dot(axis, v) * (1 - std::cos(angle)));
}

/** Gives a camera the angles of a screen-right and a direction to the eye, which are at right angles and have length 1. */
void set_axes(Camera &camera, const Vec3 &right, const Vec3 &back) {
    const double level = std::hypot(back.x, back.y);
    camera.tilt = 0;
    camera.elevation = degrees(std::atan2(back.z, level));
    if (level < 1e-9) { // straight from above or below, where a tilt and the azimuth are the same turn
        camera.elevation = back.z > 0 ? 90 : -90;
        camera.azimuth = degrees(std::atan2(right.y, right.x));
        return;
    }
    camera.azimuth = degrees(std::atan2(back.x, -back.y));
    const double tilt = degrees(std::atan2(dot(right, camera.up()), dot(right, camera.right())));
    camera.tilt = std::abs(tilt) < 1e-7 ? 0 : tilt; // rounding is no tilt
}

/** The turn that takes the axes of one camera to those of another: an axis, and the angle about it in radians, at most half a turn. */
std::pair<Vec3, double> turn_between(const Camera &from, const Camera &to) {
    const Vec3 f[] = {from.right(), from.up(), from.back()}, t[] = {to.right(), to.up(), to.back()};
    // The matrix of the turn is the sum of t[i] * f[i]^T. Its trace gives the angle and its skew part the axis.
    Vec3 twice_sine;
    double trace = 0;
    for (int i = 0; i < 3; ++i) {
        twice_sine = twice_sine + cross(f[i], t[i]);
        trace += dot(f[i], t[i]);
    }
    const double angle = std::atan2(length(twice_sine), trace - 1);
    if (length(twice_sine) > 1e-6)
        return {normalized(twice_sine), angle};
    if (trace > 0)
        return {{0, 0, 1}, 0};
    // Half a turn: v and its image add up to a multiple of the axis. Take the v that is the nearest to it.
    Vec3 longest;
    for (int i = 0; i < 3; ++i)
        if (length(f[i] + t[i]) > length(longest))
            longest = f[i] + t[i];
    return {normalized(longest), angle};
}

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

Vec3 Camera::right() const {
    const Vec3 level{std::cos(radians(azimuth)), std::sin(radians(azimuth)), 0};
    if (tilt == 0)
        return level;
    return level * std::cos(radians(tilt)) + cross(back(), level) * std::sin(radians(tilt));
}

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

void Camera::rotate(const Vec3 &axis, double degrees, const Vec3 &pivot) {
    const double angle = -radians(degrees); // the camera goes the other way
    const Vec3 new_right = turned(right(), axis, angle), new_back = turned(back(), axis, angle);
    centre = pivot + turned(centre - pivot, axis, angle);
    set_axes(*this, new_right, new_back);
}

void Camera::make_upright(const Vec3 &pivot) {
    if (tilt == 0)
        return;
    rotate(back(), tilt, pivot);
    tilt = 0; // free of rounding
}

void Camera::roll_ball(const Vec2 &from, const Vec2 &to, bool at_rim, const Vec3 &pivot) {
    Vec2 over = to - from; // what turns about an axis in the screen
    if (at_rim) {
        // Near the outline a movement along it turns the picture, and less so further in, so that a drag through the middle goes over.
        const Vec2 middle = (from + to) * 0.5;
        const double distance = length(middle), inward = std::clamp((distance - 0.5) / 0.35, 0.0, 1.0);
        const double rim = inward * inward * (3 - 2 * inward);
        if (rim > 0) {
            const Vec2 along = Vec2{-middle.y, middle.x} * (1 / distance);
            const double by = dot(over, along) * rim;
            rotate(back(), degrees(2 * std::atan(by / 2 / distance)), pivot);
            over = over - along * by;
        }
    }
    if (const double moved = length(over); moved > 0) // `far` is a macro on Windows
        rotate(cross(back(), right() * (over.x / moved) + up() * (over.y / moved)), moved * 90, pivot);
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
    make_upright(pivot);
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

Camera between(const Camera &from, const Camera &to, double part, const std::optional<Vec3> &around) {
    if (part >= 1)
        return to;
    Camera camera = to;
    camera.centre = from.centre + (to.centre - from.centre) * part;
    camera.azimuth = from.azimuth + wrapped(to.azimuth - from.azimuth) * part;
    camera.elevation = from.elevation + (to.elevation - from.elevation) * part;
    camera.height = from.height * std::pow(to.height / from.height, part);
    if (from.tilt != 0 || to.tilt != 0) { // turn about one axis, as the angles would take a detour
        const auto [axis, angle] = turn_between(from, to);
        set_axes(camera, turned(from.right(), axis, angle * part), turned(from.back(), axis, angle * part));
    }
    if (around) {
        const Vec3 a = from.centre - *around, b = to.centre - *around;
        const auto mix = [part](double one, double other) { return one + (other - one) * part; };
        camera.centre = *around + camera.right() * mix(dot(a, from.right()), dot(b, to.right()))
                        + camera.up() * mix(dot(a, from.up()), dot(b, to.up())) + camera.back() * mix(dot(a, from.back()), dot(b, to.back()));
    }
    return camera;
}

} // namespace render
