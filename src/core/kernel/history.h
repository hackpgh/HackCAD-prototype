/**
 * @file
 * Where the faces of a result come from (A-KERN-1 P6, A-NAME-1). Names are made from this and from nothing else: the
 * numbers are those of a mesh, which change with every rebuild, so nothing may keep them. No Open CASCADE here.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstdint>
#include <variant>
#include <vector>

namespace kernel {

/** What a face of a result was made from, or which face it was before. */
struct From {
    enum class What {
        face,   ///< It is this face of an operand, whole, trimmed, extended, moved or one piece of it.
        edge,   ///< It was made along this edge of the operand, as by a fillet.
        corner, ///< It was made at this corner of the operand, where fillets meet.
        piece,  ///< It was drawn from this piece of an outline.
        start,  ///< It is the profile itself.
        end,    ///< It is where the profile came to.
    };
    What what = What::face;
    std::uint32_t operand = 0; ///< Which shape, from 0; of a piece which outline: 0 is the outer one, then the holes.
    std::uint32_t number = 0;  ///< Of the face, edge or corner from 1; of the piece from 0.
    friend auto operator<=>(const From &, const From &) = default;
};

/** A shape, and for each of its faces all it comes from, sorted. Two faces that became one have two; none is a gap. */
struct Made {
    Shape shape;
    std::vector<std::vector<From>> faces;
};

/**
 * As extrude(), with the history.
 * @param taper in degrees, from -45 to 45: a positive one makes the section smaller as it goes. Only along the normal of the plane
 *              or against it; `taper_closes` when the sides meet before the end.
 */
Result<Made> extrude_traced(const Profile &profile, const Vec3 &direction, double distance, double taper = 0);
/** A straight line in space. */
struct Axis {
    Vec3 origin;
    Vec3 direction{0, 0, 1};
};

/**
 * Turns a profile about an axis in its plane (R-FEAT-005). The sides come from the pieces as in extrude_traced(); a
 * piece on the axis makes no face, and a full turn has no start and end.
 * @param angle in degrees, more than 0 and at most 360, counter-clockwise looking against the direction of the axis
 */
Result<Made> revolve_traced(const Profile &profile, const Axis &axis, double angle);

/** A straight piece of a path. */
struct Segment {
    Vec3 from, to;
};
/** An arc of a path through three points. */
struct Bow {
    Vec3 from, through, to;
};
/** A cubic piece of a path by its four Bézier points. */
struct Cubic {
    Vec3 a, b, c, d;
};
/** A piece of a path. */
using Stroke = std::variant<Segment, Bow, Cubic>;
/** Pieces that meet end to end, in any order and either way round: the kernel joins them. */
using Path = std::vector<Stroke>;

/** How a sweep holds its profile (R-FEAT-006 C2, C4). */
struct Sweep {
    bool upright = false;           ///< The profile keeps its direction instead of turning with the path.
    const Shape *surface = nullptr; ///< Follow face: the body whose face the path follows, or none.
    std::uint32_t face = 0;         ///< That flat face, from 1; the path is projected onto it and its smooth neighbours.
};

/**
 * Moves a profile along a path (R-FEAT-006). An open path starts at the end nearer the profile; mitres at corners.
 * The sides come from the pieces as in extrude_traced(); a closed path has no start and end.
 */
Result<Made> sweep_traced(const Profile &profile, const Path &path, const Sweep &how = {});

/** A circle of a diameter at the start of the path, at right angles to it; on a followed face its centre is on it. */
Result<Profile> round_profile(const Path &path, double diameter, const Sweep &how = {});

/** For tests and pictures: points of the path as it follows the face of Sweep, every `step` mm. */
Result<std::vector<Vec3>> followed(const Path &path, const Sweep &how, double step);

/**
 * A solid through profiles in their order (R-FEAT-007), with guide curves that each touch every profile. Start
 * points are matched for the smallest sum of distances. The sides come from the pieces of the first profile; the
 * start is the first profile and the end the last.
 */
Result<Made> loft_traced(const std::vector<Profile> &profiles, const std::vector<Path> &guides = {});

/** The distance from a point to a shape, in mm. */
Result<double> distance_to(const Shape &shape, const Vec3 &point);

/** As push_faces(), with the history. */
Result<Made> push_faces_traced(const Shape &shape, const std::vector<std::uint32_t> &faces, double distance);

/** As combine(), with the history: operand 0 is the first shape and 1 the second. */
Result<Made> combine_traced(Boolean operation, const Shape &first, const Shape &second, double *tolerance = nullptr);

/** Rounds edges with a radius, and with them those that continue them without a corner. */
Result<Made> round_edges(const Shape &shape, const std::vector<std::uint32_t> &edges, double radius);

/** Cuts edges off at equal distances on both sides. */
Result<Made> bevel_edges(const Shape &shape, const std::vector<std::uint32_t> &edges, double distance);

/** A copy at another place. Its faces have the numbers of the original. */
Result<Shape> moved(const Shape &shape, const Vec3 &by);

/** In what order parts are numbered. */
enum class Order { kernel, reversed, shuffled };

/**
 * For tests: numbers the faces, edges and corners of every shape in another order, as another version of the kernel may.
 * No name may change by it. Set it only while nothing is computed, and forget what was computed before.
 */
void set_order(Order order);

} // namespace kernel
