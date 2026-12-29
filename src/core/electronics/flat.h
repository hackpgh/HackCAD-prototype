/**
 * @file
 * Flat shapes on a board and how far they are apart: pads, vias, traces, holes and areas (R-ELEC-010 C4). In mm.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <optional>
#include <vector>

namespace core::electronics {

/** All that lies within `radius` of its core: a point (a disc), two points (a trace or an oval pad), or the inside of a polygon. */
struct Flat {
    std::vector<kernel::Point2> core;
    double radius = 0;
};

/** The box of a shape along the axes. */
struct FlatBox {
    kernel::Point2 low, high;
};
FlatBox box_of(const Flat &flat);

/** Whether a point lies within a polygon, or on its edge. */
bool inside(const std::vector<kernel::Point2> &polygon, kernel::Point2 point);

/** How far a point is from the closed line round a polygon, whichever side it is on. */
double to_edge(const std::vector<kernel::Point2> &polygon, kernel::Point2 point);

/** How far two shapes are apart; 0 when they touch or overlap. */
double distance(const Flat &a, const Flat &b);

/** Where they are nearest: the middle between them. */
kernel::Point2 between(const Flat &a, const Flat &b);

/** Whether a shape lies within a polygon as a whole, to within 0.001 mm. */
bool within(const std::vector<kernel::Point2> &polygon, const Flat &flat);

/** Whether the insides of two polygons share more than their edges, to within 0.001 mm. */
bool overlap(const std::vector<kernel::Point2> &a, const std::vector<kernel::Point2> &b);

/** The point of the closed line round a polygon that is nearest to a point, and the way out of the polygon there. */
struct EdgePoint {
    kernel::Point2 at, out;
    double distance = 0;
};
std::optional<EdgePoint> nearest_edge(const std::vector<kernel::Point2> &polygon, kernel::Point2 point);

} // namespace core::electronics
