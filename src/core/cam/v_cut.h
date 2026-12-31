/**
 * @file
 * Where a pointed bit goes to carve a shape between its edges, or to draw a line of one width (R-CAM-014). It follows the middle of
 * the shape: at each place it goes down until its cone touches the edge on both sides, so it is never wider there than the drawing.
 * Plain geometry, without the kernel.
 */
#pragma once

#include "core/cam/path.h"
#include "core/cam/space.h"

#include <cmath>
#include <functional>
#include <numbers>
#include <optional>

namespace core::cam {

class Pen;

/** The end of a pointed bit. */
struct Cone {
    double angle = 0;            ///< Of the whole tip, in degrees.
    double tip = 0;              ///< Half of how wide its flat end is, in mm; 0 when it is sharp.
    double radius = 0;           ///< Of the bit.
    bool centre_cutting = false; ///< Marked as one that cuts straight down.

    /** How much wider the cut gets on each side for every mm it is deeper. */
    double slope() const { return std::tan(angle / 2 * std::numbers::pi / 180); }
    /** How deep it goes for a cut that is `width` wide at the surface; 0 for one narrower than the tip. */
    double depth_for(double width) const { return std::max(0.0, width / 2 - tip) / slope(); }
    /** How wide the cut is at the surface. */
    double width_at(double depth) const { return 2 * (tip + depth * slope()); }
};

/** The heights of a carved shape, in the coordinates of the setup. */
struct Carving {
    double top = 0;      ///< Of the blank, where the bit meets material first.
    double surface = 0;  ///< Where the shape is drawn: there the cut is as wide as the shape.
    double deepest = 0;  ///< Below this the bit never goes; a wider place gets a flat floor here.
    double per_pass = 0;
};

/** How deep a line is drawn that is narrower than the tip of the bit, in mm: just enough to be seen. */
inline constexpr double SCRATCH = 0.05;
/** How high the ridges are that a pointed bit leaves on a flat floor between two ways, in mm; in the middle they are up to twice as high. */
inline constexpr double RIDGE = 0.1;

/**
 * Carves a shape so that the bit touches both of its edges (R-CAM-014 C3 to C7). `Path::flat` says whether a part of it got a flat
 * floor, and `Path::thin` has the places that are narrower than the tip; they stay as they are.
 */
Path v_carve(const Space &shape, const Cone &cone, const Carving &carving, const std::function<bool()> &stop);

/**
 * Draws along the middle of lines at the depth where the cut is `line` wide (R-CAM-014 C2). Where the shape is narrower the cut is
 * too; where it is wider, both of its edges are drawn. What is narrower than the tip is drawn as wide as the tip and is in `Path::thin`.
 */
Path engrave(const Space &shape, const Cone &cone, const Carving &carving, double line, const std::function<bool()> &stop);

/** How wide most of a drawing's lines are: half of their length is at least so wide. Nothing when there is no line. */
std::optional<double> line_width(const Space &shape);

/**
 * Cuts a cone straight below a point, as wide as `radius` at the surface: straight down with a bit that can, else round and round
 * inside the cone, which is never steeper than a ramp.
 * @param to how deep the tip goes; less deep than the whole cone where a hole takes its middle away
 */
void cut_cone(Pen &pen, cutting::Point centre, double radius, const Cone &cone, const Carving &carving, double to);

} // namespace core::cam
