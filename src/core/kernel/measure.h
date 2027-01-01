/**
 * @file
 * Measuring picked faces, edges and corners on the exact shape, never on a mesh (R-VIEW-011). Part of the kernel adapter;
 * no Open CASCADE here.
 */
#pragma once

#include "core/kernel/anatomy.h"
#include "core/kernel/kernel.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace kernel {

/** What one face, edge or corner measures (R-VIEW-011 C2). */
struct Size {
    Form form = Form::point;
    double length = 0;            ///< mm, of an edge.
    double area = 0;              ///< mm², of a face.
    std::optional<double> radius; ///< Of a circle or an arc, and of a cylindrical or spherical face.
    Vec3 at;                      ///< Where a corner is; the centre of mass of a face or an edge.
    std::optional<Vec3> centre;   ///< The centre of a circle or a sphere, or a point on the axis of a cylinder.
};

/** Measures one part of a shape, numbered from 1 as a mesh counts them. */
Result<Size> size_of(const Shape &shape, Part part, std::uint32_t number);

/** An opening, a recess or a boss in a flat face: the middle of the box around its loop along the axes of the face, and the way the face looks. */
struct Opening {
    Vec3 centre;
    Vec3 normal; ///< Of length 1, out of the body.
};
/** The one that an edge is on; nothing when the edge is on no inner loop of a flat face. */
std::optional<Opening> opening_of(const Shape &shape, std::uint32_t edge);

/** An opening or a recess in a flat face, with what its edge looks like. */
struct FlatOpening {
    Opening at;
    std::vector<std::uint32_t> edges; ///< Its loop, each from 1.
    std::vector<Vec3> corners;        ///< The loop as points, so near that lines between them look like it.
    bool round = false;               ///< The loop is one whole circle.
};
/** All openings and recesses in the flat faces of a body that look along `way` or against it; bosses are none. `stop` ends it early, with what was found. */
Result<std::vector<FlatOpening>> flat_openings(const Shape &shape, const Vec3 &way, const std::function<bool()> &stop = {});

/** A face, an edge or a corner of a body, as it stands in the project. */
struct Pick {
    Shape shape; ///< The whole body.
    Part part = Part::face;
    std::uint32_t number = 0; ///< From 1.
};

/** How two different bodies meet. */
enum class Contact {
    apart,       ///< There is room between them, or both picks are on one body.
    touching,    ///< They meet, sharing no volume.
    overlapping, ///< They share volume.
};

/** What lies between two picks (R-VIEW-011 C1, C3 to C7). */
struct Between {
    double distance = 0; ///< The smallest distance, 0 where they touch.
    Vec3 from, to;       ///< The nearest point on the first pick and on the second.
    /** Between the centres of two circles or arcs, or between the axes of two cylindrical faces whose axes are parallel. */
    std::optional<double> centres;
    /** Of two straight edges, two flat faces or one of each, from 0° to 90°; its other side is 180° less it. Nothing when parallel. */
    std::optional<double> angle;
    Contact contact = Contact::apart; ///< Of the two bodies, whichever parts are picked.
};

/** Two directions this close, in degrees, are parallel (R-VIEW-011 C5). */
inline constexpr double PARALLEL_DEGREES = 0.001;

/** Measures between two picks, which may be on one body or on two. */
Result<Between> between(const Pick &first, const Pick &second);

} // namespace kernel
