/**
 * @file
 * The tools that change what is drawn already (R-SKT-012 to R-SKT-014). The same function makes the preview and the change,
 * so that what is shown is what is done. A tool keeps every constraint that its result still meets and counts the others; it
 * never leaves a sketch without a solution, and one that cannot do what is asked says why and changes nothing.
 */
#pragma once

#include "core/sketch/curves.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace sketch {

/** What to change. */
struct Ask {
    /**
     * With what it takes:
     *
     * - `fillet`: one point at the corner; the radius.
     * - `add_point`: a spline and a point near it.
     * - `remove_point`: a point of a spline.
     * - `offset`: lines and arcs that make one chain, one of them with all that goes on from it, or a circle; the distance,
     *   above 0 outside of an outline and to the side of the point of an open chain, left of it without a point.
     *   Without a distance the copy goes through the point.
     * - `trim`: a curve and points on the pieces to take away, or without a curve what is nearest to each point.
     * - `extend`: the same; each is made longer at the end that is nearer to the point.
     * - `mirror`: a line, and then what is copied to its other side.
     */
    std::string tool;
    std::vector<std::string> entities;
    std::vector<Vec> points;
    std::optional<double> size; ///< In mm.
    double reach = 0;           ///< How near a point has to be to what it is meant for, in mm.
};

/** A sketch after the change. */
struct Edited {
    Sketch sketch;
    std::vector<std::string> entities = {}; ///< IDs of what is new or has another form.
    std::size_t removed = 0;                ///< Constraints that could not hold any longer.
    std::vector<std::vector<Vec>> cut = {}; ///< What is taken away, as lines through points.
    std::optional<double> size = {};        ///< The distance of an offset, which a point may have given.
};

/** Why a tool cannot do it, in a sentence for the member. */
struct Refused {
    std::string why;
    std::optional<double> largest = {}; ///< The largest size that works, when the size is the reason.
};

using Edit = std::variant<Edited, Refused>;

/** Why the lines of a reference overlay are not edited where they are shown (R-SKT-041 C3). */
inline constexpr const char *REFERENCE_STAYS = "This line belongs to a reference. Use Copy into sketch to change it here";

/** Changes a sketch. */
Edit edit(const Sketch &sketch, const Ask &ask);

Edit fillet(const Sketch &sketch, const Ask &ask);
Edit add_point(const Sketch &sketch, const Ask &ask);
Edit remove_point(const Sketch &sketch, const Ask &ask);
Edit offset(const Sketch &sketch, const Ask &ask);
Edit trim(const Sketch &sketch, const Ask &ask);
Edit extend(const Sketch &sketch, const Ask &ask);
Edit mirror(const Sketch &sketch, const Ask &ask);

// What the tools share.

/** Takes entities out, with the constraints that name them, which it counts. */
void drop(Edited &from, const std::vector<std::string> &ids);

/** Whether the geometry meets a constraint where it is now. */
bool holds(const Sketch &sketch, const Constraint &rule);

/**
 * Takes out and counts the constraints on some entities that do not hold where the geometry is now, and solves the rest;
 * false when that has no solution.
 */
bool settle(Edited &sketch, const std::vector<std::string> &touched);

/** The largest size that works, between one that does and one that does not; a short number when there is one. */
double largest(double works, double fails, const std::function<bool(double)> &fits);

/** "Largest that fits: 20", in mm. */
std::string largest_text(double size);

} // namespace sketch
