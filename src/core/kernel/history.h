/**
 * @file
 * Where the faces of a result come from (A-KERN-1 P6, A-NAME-1). Names are made from this and from nothing else: the
 * numbers are those of a mesh, which change with every rebuild, so nothing may keep them. No Open CASCADE here.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstdint>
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
