/**
 * @file
 * How high the top of a blank really is over its zero, from points measured in a grid, and a path that follows it (R-CAM-037).
 */
#pragma once

#include "core/cam/path.h"
#include "core/cutting/pieces.h"

#include <cstddef>
#include <utility>
#include <vector>

namespace core::cam {

/** A levelled path is so near to the measured surface, in mm: less than half of what is allowed, as the numbers of a file are rounded too. */
inline constexpr double LEVEL_ERROR = 0.004;

/** And so far from the wanted depth under it a cut may be at the most, in mm (C8). */
inline constexpr double LEVEL_GIVES = 0.01;

/** Points in even columns and rows over a box, each with its height; between four of them the height changes bilinearly. */
class Surface {
  public:
    /** @param heights one for each point, row by row from the front, each row from the left; in mm over the zero */
    Surface(const cutting::Box &area, int columns, int rows, std::vector<double> heights);

    const cutting::Box &area() const { return area_; }
    double lowest() const;
    double highest() const;
    /** Whether heights are known at a point. */
    bool holds(cutting::Point p) const;
    /** The height at a point; beside the grid that of its nearest edge, which only counts for moves through the air. */
    double at(cutting::Point p) const;

    /** Where a line, from 0 to 1, or an arc crosses from one cell into the next, in order, with 0 and 1. */
    std::vector<double> crossings(cutting::Point from, const Move &move) const;
    /** Into how many equal parts a piece of a way within one cell has to go, so that a straight line in Z is near enough. */
    int parts(cutting::Point from, const Move &move) const;

  private:
    struct Cell {
        int column, row;
    };
    Cell cell_at(cutting::Point p) const;
    double height(int column, int row) const { return heights_[static_cast<std::size_t>(row) * static_cast<std::size_t>(columns_) + static_cast<std::size_t>(column)]; }

    cutting::Box area_;
    int columns_, rows_;
    double wide_, deep_; ///< Of a cell.
    std::vector<double> heights_;
};

/** Where the points of a grid are, in the order of their numbers. */
std::vector<cutting::Point> grid_points(const cutting::Box &area, int columns, int rows);

/** Around all that a path cuts, its plunges included, by the middle of the bit. */
cutting::Box cut_box(const Path &path);

/**
 * The same path with every cut moved up or down by the height of the surface. Moves through the air stay as they are from `clear` on; one
 * that ends lower, just over the blank, moves with the surface too, or it would run into a place that is raised.
 */
Path levelled(const Path &path, const Surface &surface, double clear);

/** Where the bit is on a move, from 0 to 1 of its way. */
cutting::Point point_on(cutting::Point from, const Move &move, double part);

} // namespace core::cam
