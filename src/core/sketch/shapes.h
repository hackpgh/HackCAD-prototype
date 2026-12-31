/**
 * @file
 * The drawing tools: what a few clicks and typed sizes add to a sketch (R-SKT-008, R-SKT-009), with the rules that the
 * member most likely means (R-SKT-010). The same function makes the preview and the finished shape, so that what is shown
 * is what is added.
 */
#pragma once

#include "core/sketch/curves.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace sketch {

/** A shape to draw. */
struct Request {
    /**
     * With its points and the sizes that can be typed:
     *
     * - `line`: start, end; its length.
     * - `arc`: start, a point on the way, end; its radius.
     * - `centred_arc`: centre, start, end; its radius.
     * - `tangent_arc`: start, end; its radius. It goes on from `from` without a corner.
     * - `circle`: centre, a point on it; its diameter.
     * - `rectangle`: two opposite corners; its width and height.
     * - `centred_rectangle`: centre, corner; its width and height.
     * - `slot`: the centres of both ends, a point on a side; its whole length and its width.
     * - `polygon`: centre, corner; its width from corner to corner.
     * - `ellipse`: centre, an end of the first axis, a point as far out as the other axis; both axes in full.
     * - `spline`: two or more points that it goes through; the last one on the first one closes it. No sizes.
     */
    std::string shape;
    std::vector<Vec> points;
    std::vector<std::optional<double>> values; ///< Typed sizes, which become dimensions; missing ones come from the points.
    double sides = 6;                          ///< Of a polygon.
    bool clockwise = false;                    ///< The way round of a `centred_arc`.
    std::optional<Ref> from;                   ///< The end that the first point is joined to whatever else holds.
    bool automatic = true;                     ///< Whether to add the rules the member most likely means.
    double reach = 0;                          ///< How near a point has to be to a place to be put there, in mm.
    /**
     * The edges of the face that the sketch lies on, as projected construction geometry that is not in the sketch. A point
     * goes to them when nothing drawn is as good a place, and an edge that a rule then needs is added (R-SKT-010 C13).
     */
    std::vector<Entity> outline = {};
    /**
     * Whether a `rectangle` is a slot right across its face, from the edge near its first point to the opposite one. Its
     * sizes are then its width, and how far its centre line is from the nearest edge along it (R-SKT-030 C5).
     */
    bool across = false;
    Vec face = {}; ///< The width and height of the face that the sketch lies on, around its origin; 0 without one.
};

/** How many points and typed sizes a shape takes, a spline that many points or more; nothing for a name that is none. */
struct Takes {
    std::size_t points, values;
};
std::optional<Takes> takes(const std::string &shape);

/** A sketch with the shape in it. */
struct Drawn {
    Sketch sketch;
    std::vector<std::string> entities; ///< IDs of what the shape added.
    /** A rule that was added because of where the points are, and where its mark goes. */
    struct Added {
        Constraint rule;
        Vec at;
    };
    std::optional<Ref> end; ///< Where a line or arc ended, to go on from.
    std::vector<Added> rules;
    std::vector<double> sizes; ///< What the shape measures, in the order of `values`.
    std::vector<std::string> dimensions = {}; ///< The IDs of the rules that keep those sizes; empty for one that was not typed.
    /** An edge of the face, by its ends, that a typed distance is measured from and that has no line in the sketch yet. */
    std::optional<std::array<Vec, 2>> missing = {};
};

/** Draws a shape; the reason, in a sentence for the member, when it cannot be drawn. */
std::variant<Drawn, std::string> draw(const Sketch &sketch, const Request &request);

} // namespace sketch
