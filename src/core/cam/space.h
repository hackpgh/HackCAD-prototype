/**
 * @file
 * The room that a bit has at one depth (R-CAM-010, R-CAM-011): a flat area between closed contours, how far a point in it is from
 * its edge, and the contours that keep a distance from all of the edge. Each contour is worked out from the edge itself and never
 * from another contour, so nothing adds up. Plain geometry, without the kernel.
 */
#pragma once

#include "core/cutting/pieces.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <vector>

namespace core::cam {

/** A closed contour of lines and arcs, with the room on its left. */
using Ring = std::vector<cutting::Piece>;

/** How long the way once round is, in mm. */
double length_of(const Ring &ring);
/** The length of a piece. */
double length_of(const cutting::Piece &piece);
/** The box around a ring. */
cutting::Box box_of(const Ring &ring);
/** The longer side of that box. */
inline double extent(const Ring &ring) {
    const auto box = box_of(ring);
    return std::max(box.width(), box.height());
}
/** Which way along a contour its point nearest to `p` is, in mm from its start. */
double place_on(const Ring &ring, cutting::Point p);
/** A stretch of a closed contour between two places in mm from its start; it may pass the start, and go round more than once. */
Ring stretch(const Ring &ring, double from, double to);
/** The same way back. */
Ring backwards(const Ring &way);
/** The point at a place of a closed contour. */
cutting::Point point_at(const Ring &ring, double place);

/** The place of a contour that is nearest to a point. */
struct Nearest {
    double distance = 1e300;
    cutting::Point at = {};
    std::size_t ring = 0, piece = 0;
};
Nearest nearest_on(const cutting::Piece &piece, cutting::Point p);

/** An area between closed contours: outer ones run counter-clockwise, those around islands clockwise. */
class Space {
  public:
    explicit Space(std::vector<Ring> rings);

    const std::vector<Ring> &rings() const { return rings_; }
    /** The nearest place of the edge. */
    Nearest nearest(cutting::Point p) const;
    /** Whether a point is in the area; one on the edge may be either. */
    bool holds(cutting::Point p) const;
    /** The smallest distance of a straight way from the edge, never above the true one by more than 0.001 mm. */
    double clearance(cutting::Point from, cutting::Point to) const;
    /**
     * The contours at a distance from the edge, inside: everything that they enclose is at least so far from it. None when the area
     * is too narrow; nothing when they cannot be worked out. The source of a piece is that of the edge it runs along; of an arc
     * around a corner it is that of the edge before it.
     */
    std::optional<std::vector<Ring>> inset(double distance) const;
    /** The width of the widest round bit that fits somewhere, within 0.01 mm. */
    double widest() const;

  private:
    struct Edge {
        cutting::Piece piece;
        cutting::Box box;
        std::size_t ring = 0, place = 0;
    };
    std::vector<cutting::Piece> shifted(double distance) const;
    std::optional<std::vector<Ring>> inset_exactly(double distance) const;

    std::vector<Ring> rings_;
    std::vector<Edge> edges_;
    std::vector<std::vector<cutting::Point>> traced_;
    cutting::Box box_;
};

} // namespace core::cam
