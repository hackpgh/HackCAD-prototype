/**
 * @file
 * Closed outlines of text, drawings and scales, whichever they come from: moving them, measuring them, finding which are holes, and
 * keeping them in a project (R-SKT-042 C1, C4, R-FEAT-027 C1, C6, R-FEAT-028 C3, C4). In mm on a plane of their own.
 */
#pragma once

#include "core/json.h"
#include "core/kernel/kernel.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace core::artwork {

/** Shapes with their holes; the plane of each is not used. */
using Shapes = std::vector<kernel::Profile>;

/** Where the pieces of an outline start and end. A circle has neither: its first point is given for both. */
kernel::Point2 start_of(const kernel::Curve &curve);
kernel::Point2 end_of(const kernel::Curve &curve);

/** The same run the other way. */
kernel::Curve reversed(const kernel::Curve &curve);
kernel::Outline reversed(const kernel::Outline &outline);

/** A change of place, size and shape that keeps straight lines straight: x' = a x + c y + e, y' = b x + d y + f. */
struct Move {
    double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
    [[nodiscard]] kernel::Point2 of(const kernel::Point2 &point) const { return {a * point.x + c * point.y + e, b * point.x + d * point.y + f}; }
    /** First `first`, then this one. */
    [[nodiscard]] Move after(const Move &first) const;
    /** Whether circles stay circles. */
    [[nodiscard]] bool keeps_circles() const;
    [[nodiscard]] double scale() const; ///< How much longer lines become, on average.
};

/** A turn by an angle in degrees, then a shift. */
Move turned(double degrees, kernel::Point2 to = {});

/** Adds a piece to an outline, moved. Circles and arcs that would become ellipses are added as exact free curves. */
void add_moved(kernel::Outline &to, const kernel::Curve &curve, const Move &move);
kernel::Outline moved(const kernel::Outline &outline, const Move &move);
Shapes moved(const Shapes &shapes, const Move &move);

/** The smallest upright rectangle. */
struct Box {
    kernel::Point2 low{1e300, 1e300}, high{-1e300, -1e300};
    [[nodiscard]] bool empty() const { return low.x > high.x; }
    [[nodiscard]] double width() const { return high.x - low.x; }
    [[nodiscard]] double height() const { return high.y - low.y; }
    [[nodiscard]] kernel::Point2 middle() const { return {(low.x + high.x) / 2, (low.y + high.y) / 2}; }
    void add(const kernel::Point2 &point);
    void add(const Box &other);
};
Box box_of(const kernel::Curve &curve);
Box box_of(const kernel::Outline &outline);
Box box_of(const Shapes &shapes);

/** A round piece by its centre: where it starts, in radians, and how far it turns, counter-clockwise above 0. */
struct Turn {
    kernel::Point2 centre;
    double radius = 0, from = 0, by = 0;
    [[nodiscard]] kernel::Point2 at(double along) const;
};
/** Of an arc or a circle; nothing for an arc whose three points lie on a line. */
std::optional<Turn> turn_of(const kernel::Arc &arc);
Turn turn_of(const kernel::Circle &circle);
/** The arc that turns so; a whole turn becomes a circle. */
kernel::Curve as_curve(const Turn &turn);

/** A point of any piece, from 0 at its start to 1 at its end. */
kernel::Point2 point_on(const kernel::Curve &curve, double along);

/** An outline as points, `per_curve` for each round or free piece and one for each straight one. */
std::vector<kernel::Point2> points_of(const kernel::Outline &outline, int per_curve = 16);

/** The area inside, above 0 when the outline runs counter-clockwise. Exact but for weighted curves and ellipses. */
double area_of(const kernel::Outline &outline);
/** The area of the shapes without their holes. */
double area_of(const Shapes &shapes);

/** How often a ring of points runs round a point, counter-clockwise above 0. */
int turns_round(const std::vector<kernel::Point2> &ring, const kernel::Point2 &point);

/** What makes an area inside: any direction, or every second line crossed. */
enum class Inside { any_direction, every_second };

/**
 * Which outlines are holes of which. Each outline that has the inside on one side only becomes the outer edge or a hole of a shape;
 * one inside another of the same direction, with the inside on both sides, is left out, for it changes nothing. The outlines may not
 * cross each other.
 */
Shapes grouped(std::vector<kernel::Outline> outlines, Inside inside);

/** Shapes in a project, and back: a list of pieces is a list of lists of numbers, told apart by how many they are. */
json::Value outlines_json(const kernel::Outline &outline);
json::Value shapes_json(const Shapes &shapes);
/** Nothing for what is no such list, or is not finite. */
std::optional<kernel::Outline> outline_from(const json::Value &value);
std::optional<Shapes> shapes_from(const json::Value &value);

/** The number of pieces. */
std::size_t pieces_of(const Shapes &shapes);

} // namespace core::artwork
