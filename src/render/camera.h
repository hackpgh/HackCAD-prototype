/**
 * @file
 * Where the model is seen from. Knows nothing of windows, input or graphics.
 */
#pragma once

#include "vec.h"

#include <array>
#include <optional>
#include <span>

namespace render {

/** The views that have a key and a place on the view cube, in the order of the keys 1 to 7. */
enum class StandardView { front, top, right, isometric, back, bottom, left };

/** The size of a view in pixels. */
struct Size {
    double width = 1, height = 1;
    bool operator==(const Size &) const = default;
};

/** Where the eye is, as two angles; see Camera. */
struct Direction {
    double azimuth = 0, elevation = 0;
};

/** The direction of a standard view. */
Direction direction(StandardView view);
/** The direction from a corner of the cube around the model; each number is -1 or 1, as in (1, -1, 1) for isometric. */
Direction corner(int x, int y, int z);

/** A line from the eye into the scene: every point is from + direction * t, with t from 0 up. */
struct Ray {
    Vec3 from, direction; ///< The direction has length 1.
};

/** A point as the camera sees it. */
struct Projected {
    Vec2 at;
    double depth = 0; ///< How far along the view direction, in millimetres: from the eye, or from any plane when orthographic.
};

/**
 * Looks at the model from a direction given by two angles. Without a tilt the model's up direction, +Z, is upright on the
 * screen. Front is seen from -Y, with +X to the right. Only the axis widget gives a tilt, and with it any orientation
 * (R-VIEW-014).
 */
class Camera {
public:
    Vec3 centre;                 ///< The point in the middle of the screen; at its depth the height below holds.
    double azimuth = 45;         ///< Degrees that the eye went around +Z, counter-clockwise from above; 0 is the front.
    double elevation = 35.26439; ///< Degrees above the horizon, from -90 to 90.
    double height = 200;         ///< Millimetres from the top to the bottom of the screen, at the centre.
    bool perspective = true;
    double tilt = 0; ///< Degrees that the camera is rolled about the view direction, counter-clockwise; 180 is upside down.

    bool operator==(const Camera &) const = default;

    Vec3 right() const; ///< Screen-right in the model, length 1.
    Vec3 up() const;    ///< Screen-up in the model, length 1.
    Vec3 back() const;  ///< From the model to the eye, length 1. The view direction is its opposite.
    Vec3 eye() const;   ///< The eye; only for perspective.

    /** Where a point is on the screen. In perspective, only for points in front of the eye: with a depth above 0. */
    Projected project(const Vec3 &point, const Size &size) const;
    /** The line of points that are under a pixel. */
    Ray ray(const Vec2 &at, const Size &size) const;
    /** The point under a pixel that is as deep as `like`. */
    Vec3 unproject(const Vec2 &at, const Vec3 &like, const Size &size) const;
    /** How many millimetres a pixel covers at the depth of a point. */
    double pixel(const Vec3 &at, const Size &size) const;

    /** Whether the camera has no tilt. Straight from above or below any turn about the view direction counts as upright. */
    bool is_upright() const { return tilt == 0; }
    /** Takes the tilt away around a point, which stays where it is on the screen. The view direction stays. */
    void make_upright(const Vec3 &pivot);
    /** Turns the model in the picture about an axis through a point: any axis of length 1, and as far as wanted. */
    void rotate(const Vec3 &axis, double degrees, const Vec3 &pivot);
    /**
     * Turns the model like a ball in the hand, around a point. `from` and `to` are places on the ball, with its middle at 0 and its
     * outline at a distance of 1, x to the right and y up; moving by 2, its full width, turns by 180 degrees. When the ball is held
     * `at_rim`, moving along its outline turns the picture about the view direction instead.
     */
    void roll_ball(const Vec2 &from, const Vec2 &to, bool at_rim, const Vec3 &pivot);

    /** Turns around a point, which stays where it is on the screen. Keeps the tilt, which is 0 unless the axis widget gave one. */
    void orbit(const Vec3 &pivot, double by_azimuth, double by_elevation);
    /** Moves the view so that the point that was at `from` comes to `to`. */
    void pan(const Vec3 &point, const Vec2 &from, const Vec2 &to, const Size &size);
    /** Makes everything larger by a factor, around a point that stays where it is on the screen. */
    void zoom(const Vec3 &point, double factor);
    /** Puts the centre at the depth of a point. Nothing on the screen moves. */
    void focus(const Vec3 &point);
    /** Changes the projection. The size on the screen stays the same at the depth of a point. */
    void set_perspective(bool on, const Vec3 &same_size_at);
    /** Moves back or closer until some points fill 85 % of the smaller side of the view; does nothing without points. */
    void fit(std::span<const Vec3> points, const Size &size);
    /** Turns to a direction, upright, around a point, which stays where it is on the screen. */
    void turn_to(const Direction &to, const Vec3 &pivot);

    /**
     * The matrix from the model to the clip space of WebGPU, column by column. Depth runs from 1 at `near` to 0 at `far`,
     * which are depths as project() gives them; that way round a 32-bit depth is equally exact everywhere.
     */
    std::array<float, 16> matrix(const Size &size, double near_depth, double far_depth) const;
};

/**
 * The camera on the way from one view to another, at a part from 0 to 1. It takes the shorter way round. With a point to go
 * `around`, that point moves straight on the screen, so one that both views show at the same place stays there.
 */
Camera between(const Camera &from, const Camera &to, double part, const std::optional<Vec3> &around = {});

/** Half of the angle of view in perspective, from the middle to the upper edge, as a tangent. */
inline constexpr double HALF_VIEW = 0.2679491924311227; // 15 degrees

} // namespace render
