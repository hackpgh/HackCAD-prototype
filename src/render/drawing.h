/**
 * @file
 * Lines that lie in a plane, such as the grid and the shapes of a sketch, made into something a view can show. Knows nothing
 * of windows, input or graphics.
 */
#pragma once

#include "camera.h"
#include "scene.h"
#include "vec.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace render {

struct Cut;

/** A plane with directions of its own. The second one, up when the plane is seen from the front, follows from the others. */
struct Plane {
    Vec3 origin, x{1, 0, 0}, normal{0, 0, 1}; ///< The directions have length 1 and are at right angles.
    bool operator==(const Plane &) const = default;

    /** The direction across `x`. */
    Vec3 y() const { return cross(normal, x); }
    /** A point of the plane, given by its distances from the origin along x and y. */
    Vec3 at(const Vec2 &point) const { return origin + x * point.x + y() * point.y; }
    /** The distances of the point that is nearest to a point in space. */
    Vec2 from(const Vec3 &point) const { return {dot(point - origin, x), dot(point - origin, y())}; }
};

/** Where a line meets a plane, also behind the beginning of the line; nothing when they run beside each other. */
std::optional<Vec3> meet(const Ray &ray, const Plane &plane);

/** A line from one point to another. */
struct Stretch {
    Vec3 from, to;
};
/**
 * The part of a line without ends that a view shows, and a little more on both sides, so that it goes across the whole picture;
 * nothing when it is out of sight. A line that runs away from the eye ends far behind the centre of the view.
 */
std::optional<Stretch> part_in_view(const Camera &camera, const Size &size, const Ray &line);

/** Points along a part of an ellipse, as Drawing::arc() takes it, so close that no corner can be seen. */
std::vector<Vec2> arc_points(const Vec2 &middle, const Vec2 &long_half, double short_half, double from, double by);

/** Collects lines and surfaces in a plane. */
class Drawing {
public:
    /** An empty drawing in a plane. */
    explicit Drawing(const Plane &plane) : plane_(plane) {}

    /** Adds lines from each point to the next one. */
    void line(const std::vector<Vec2> &points);
    /** Adds lines from each point to the next one, points in space that need not lie in the plane: a ghost of a shape. */
    void line_in_space(const std::vector<Vec3> &points);
    /** Adds the same line as dashes of a length, with gaps that are two thirds as long. */
    void dashed(const std::vector<Vec2> &points, double dash);
    /** Adds the surface inside an outline that does not cross itself, whose last point may be the first one again. */
    void fill(const std::vector<Vec2> &outline);
    /** Adds a part of an ellipse: `long_half` goes from the middle to one end; the angles are in radians, counter-clockwise. */
    void arc(const Vec2 &middle, const Vec2 &long_half, double short_half, double from, double by);
    /** Adds a filled rectangle, with its outline. */
    void rectangle(const Vec2 &low, const Vec2 &high);

    /** Adds a face of a body where that is, with the lines around it; of both only what a cut leaves, when there is one. */
    void face(const Body &body, std::uint32_t number, const Cut *cut = nullptr);

    /** Whether nothing was added. */
    bool empty() const { return starts_.size() == 1 && triangles_.empty(); }
    /** What was added, for a Layer; null when the drawing is empty. */
    std::shared_ptr<const Body> body() const;

private:
    void add(std::vector<float> &to, const Vec3 &point);
    /** The number of the next surface: every one is a face of its own. */
    std::uint32_t next_face() const { return faces_.empty() ? 1 : faces_.back() + 1; }

    Plane plane_;
    std::vector<float> positions_, normals_, lines_;
    std::vector<std::uint32_t> triangles_, faces_, starts_{0}, edges_;
};

/** In which steps the lines of a grid may be apart. */
enum class GridSteps {
    millimetres,   ///< 1, 2 and 5, with any power of ten.
    inches,        ///< The same in inches.
    inch_fractions ///< Halves, quarters, eighths and so on below an inch; 1, 2 and 5 from there up.
};

/** The smallest step of a grid that is at least as wide as a distance in millimetres. */
double grid_step(double at_least, GridSteps steps);

/** A square grid around a point of a plane, whose lines go through the origin of the plane, also when that is far away. */
std::shared_ptr<const Body> grid(const Plane &plane, double step, const Vec2 &around, int lines_each_way);

/** How a grid() is laid out about a point of its plane that a view shows. */
struct GridSpan {
    double step = 0;  ///< In millimetres.
    Vec2 around;      ///< The crossing of two lines that is nearest to the point, in the plane.
    int lines = 0;    ///< How many lines there are on each side of `around`.
    bool operator==(const GridSpan &) const = default;
};

/**
 * The grid of a plane about a point `seen` of it: the smallest step that is `apart` pixels wide there (R-SKT-015 C3, R-VIEW-016 C3), and
 * as many lines each way as reach `reach` times the diagonal of the view from that point.
 */
GridSpan grid_span(const Camera &camera, const Size &size, const Plane &plane, const Vec3 &seen, double apart, GridSteps steps, double reach);

/** A part of a grid: its lines, and apart from them the two that go through the origin of the plane; null where there are none. */
struct GridBand {
    std::shared_ptr<const Body> lines, along_x, along_y;
};

/**
 * The lines of a grid that lie between two squares about `around`, whose half sides are `inner` and `outer` millimetres; with an
 * `inner` of 0 the whole square. Bands that meet share no line.
 */
GridBand grid_band(const Plane &plane, double step, const Vec2 &around, double inner, double outer);

} // namespace render
