/**
 * @file
 * A blank as heights over its plan, and what a bit takes away from it (R-CAM-020, R-CAM-021).
 */
#pragma once

#include "core/cam/bit.h"
#include "core/cam/blank_left.h"
#include "core/cam/path.h"
#include "core/cutting/pieces.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <vector>

namespace core::cam {

/** What of a bit in its holder a finding is about. */
enum class Section { bit, shank, holder };

/** A part of a bit from a height over the tip upwards, as wide as it is anywhere above that. */
struct Cylinder {
    double from = 0, radius = 0;
    Section section = Section::bit;
};

/**
 * How wide the holder of a bit counts as, in mm. No file of a bit says it and no source was found, so this is an assumption of HackCAD, which
 * the simulation says in its answer.
 */
inline constexpr double HOLDER = 35;

/** The shape of a bit and of what holds it, from its tip upwards. */
class BitShape {
  public:
    explicit BitShape(const Bit &bit);

    double radius() const { return radius_; }
    /** How high the edge of the bit is over its tip at a distance from its middle, which is not over the radius. */
    double rise(double distance) const;
    /** Whether its end is flat all across. */
    bool flat() const { return flat_ >= radius_; }
    /** Half of how wide the flat part of its end is. */
    double tip() const { return flat_; }
    /** From here on up it does not cut, and from there on is the holder. */
    double cutting_length() const { return cutting_; }
    double reach() const { return reach_; }
    /** Beside this nothing may stand above the edges that cut: the shank, or the cut itself. */
    double shank() const { return shank_; }
    /** How much a pointed bit rises for each mm from its middle; 0 without a point. */
    double slope() const { return steep_; }
    /** What takes up room, for the distance to a clamp; wider than the bit by up to an eighth of its cone. */
    std::vector<Cylinder> cylinders() const;

  private:
    double radius_ = 0;
    double flat_ = 0;          ///< The radius of the flat part of the end.
    double ball_ = 0;          ///< The radius of the round part, which begins at `flat_`.
    double cone_from_ = 0;     ///< Where a cone begins,
    double cone_low_ = 0;      ///< how high it is there,
    double steep_ = 0;         ///< and how much it rises for each mm; 0 without one.
    double cutting_ = 0, reach_ = 0, shank_ = 0;
};

/** Cells over the plan of a blank, in the coordinates of the model. */
struct Grid {
    cutting::Point low = {};
    double cell = 0.1;
    int columns = 0, rows = 0;

    Grid() = default;
    Grid(const cutting::Box &plan, double cell);
    cutting::Point middle(int column, int row) const { return {low.x + (column + 0.5) * cell, low.y + (row + 0.5) * cell}; }
    int column_at(double x) const { return static_cast<int>(std::floor((x - low.x) / cell)); }
    int row_at(double y) const { return static_cast<int>(std::floor((y - low.y) / cell)); }
    bool holds(int column, int row) const { return column >= 0 && row >= 0 && column < columns && row < rows; }
};

/**
 * One height for every cell, kept in tiles. A copy shares its tiles until one of the two changes, so that the state of a blank at many
 * moments takes little room. A tile that is level all over takes none.
 */
class Heights {
  public:
    static constexpr int SIDE = 64; ///< Cells along a tile.
    using Tile = std::array<float, static_cast<std::size_t>(SIDE) * SIDE>;

    Heights() = default;
    Heights(const Grid &grid, double level);

    const Grid &grid() const { return grid_; }
    float at(int column, int row) const {
        const auto &slot = slots_[slot_of(column, row)];
        return slot.tile ? (*slot.tile)[cell_of(column, row)] : slot.level;
    }
    void put(int column, int row, float height);
    /** The highest that anything of a tile can be. */
    float highest(int across, int up) const { return slots_[static_cast<std::size_t>(up) * static_cast<std::size_t>(across_) + static_cast<std::size_t>(across)].highest; }
    int across() const { return across_; }
    int up() const { return up_; }
    /** Makes tiles that are level again small, and finds the highest of each. */
    void settle();
    /** Whether a tile is the very same one in another state of the blank. */
    bool same_tile(const Heights &other, std::size_t tile) const {
        const auto &one = slots_[tile], &two = other.slots_[tile];
        return one.tile == two.tile && (one.tile || one.level == two.level);
    }
    std::size_t tiles() const { return slots_.size(); }
    /** How many bytes its tiles take. */
    std::size_t room() const { return made_ * sizeof(Tile); }

  private:
    struct Slot {
        std::shared_ptr<Tile> tile = {};
        float level = 0, highest = 0;
    };
    std::size_t slot_of(int column, int row) const { return static_cast<std::size_t>(row / SIDE) * static_cast<std::size_t>(across_) + static_cast<std::size_t>(column / SIDE); }
    static std::size_t cell_of(int column, int row) { return static_cast<std::size_t>(row % SIDE) * SIDE + static_cast<std::size_t>(column % SIDE); }

    Grid grid_;
    int across_ = 0, up_ = 0;
    std::size_t made_ = 0;
    std::vector<Slot> slots_;
};

/**
 * A blank with what was cut away on both sides. Heights count outwards: those of the top are heights of the model, those of the underside
 * are heights below it, so that a cell is cut through when the two together are not above 0.
 */
struct Stock {
    Heights top, underside;

    Stock() = default;
    Stock(const Box &blank, double cell);
    Heights &side(Face face) { return face == Face::top ? top : underside; }
    const Heights &side(Face face) const { return face == Face::top ? top : underside; }
    double thickness(int column, int row) const { return static_cast<double>(top.at(column, row)) + static_cast<double>(underside.at(column, row)); }
};

/** A straight piece of a way of the tip, over the plan of the model with its height counted outwards. */
struct Stroke {
    cutting::Point from = {}, to = {};
    double from_z = 0, to_z = 0;

    double lowest() const { return std::min(from_z, to_z); }
};

/** From the coordinates of a setup to those that a Stock counts in. A setup that is turned over is a mirror image of the plan. */
class Lying {
  public:
    explicit Lying(const Frame &frame);
    Face side() const { return frame_.z.z > 0 ? Face::top : Face::underside; }
    cutting::Point plan(cutting::Point place) const;
    double height(double z) const { return z + offset_; }
    double z_of(double height) const { return height - offset_; }
    /** Back to the setup. */
    cutting::Point place(cutting::Point plan) const;

  private:
    Frame frame_;
    double offset_ = 0;
};

/** The straight pieces of a move, up to a part of it from 0 to 1; those of an arc leave it by no more than 0.002 mm. */
std::vector<Stroke> strokes_of(const Lying &lying, cutting::Point from, double from_z, const Move &move, double part = 1);

/** How steep pieces are cut up for a bit with a pointed or round end, in mm. */
inline constexpr double STEP_DOWN = 0.01;

/**
 * Visits each cell whose middle comes within `radius` of the middle of a bit on its way, with its distance and the lowest that the tip is while
 * it is that near. A bit without a flat end goes in level steps that are at most STEP_DOWN too deep.
 */
template <typename Visit> void visit(const Grid &grid, const Stroke &stroke, double radius, bool flat, const Visit &each) {
    if (!flat && std::abs(stroke.to_z - stroke.from_z) > STEP_DOWN) {
        const int steps = static_cast<int>(std::ceil(std::abs(stroke.to_z - stroke.from_z) / STEP_DOWN));
        if (cutting::apart(stroke.from, stroke.to) < 1e-6)
            return visit(grid, Stroke{stroke.to, stroke.to, stroke.lowest(), stroke.lowest()}, radius, true, each);
        for (int i = 0; i < steps; ++i) {
            const double from = static_cast<double>(i) / steps, to = static_cast<double>(i + 1) / steps;
            const double low = std::min(stroke.from_z + (stroke.to_z - stroke.from_z) * from, stroke.from_z + (stroke.to_z - stroke.from_z) * to);
            const auto off = stroke.to - stroke.from;
            visit(grid, Stroke{stroke.from + off * from, stroke.from + off * to, low, low}, radius, true, each);
        }
        return;
    }
    const auto off = stroke.to - stroke.from;
    const double length = cutting::size(off);
    const cutting::Point along = length > 0 ? off * (1 / length) : cutting::Point{1, 0};
    const double low_y = std::min(stroke.from.y, stroke.to.y) - radius, high_y = std::max(stroke.from.y, stroke.to.y) + radius;
    const int first = std::max(0, grid.row_at(low_y)), last = std::min(grid.rows - 1, grid.row_at(high_y));
    const double slope = length > 0 ? (stroke.to_z - stroke.from_z) / length : 0;
    for (int row = first; row <= last; ++row) {
        const double y = grid.middle(0, row).y;
        double left = 1e300, right = -1e300;
        for (const auto &end : {stroke.from, stroke.to})
            if (const double square = radius * radius - (y - end.y) * (y - end.y); square >= 0) {
                left = std::min(left, end.x - std::sqrt(square));
                right = std::max(right, end.x + std::sqrt(square));
            }
        for (const double beside : {-radius, radius})
            if (std::abs(off.y) > 1e-12) {
                const double part = (y - stroke.from.y - along.x * beside) / off.y;
                if (part >= 0 && part <= 1) {
                    left = std::min(left, stroke.from.x - along.y * beside + off.x * part);
                    right = std::max(right, stroke.from.x - along.y * beside + off.x * part);
                }
            } else if (std::abs(y - stroke.from.y) <= radius) {
                left = std::min(left, std::min(stroke.from.x, stroke.to.x));
                right = std::max(right, std::max(stroke.from.x, stroke.to.x));
            }
        if (left > right)
            continue;
        const int start = std::max(0, grid.column_at(left)), end = std::min(grid.columns - 1, grid.column_at(right));
        for (int column = start; column <= end; ++column) {
            const auto from = grid.middle(column, row) - stroke.from;
            const double place = cutting::dot(from, along), aside = std::abs(cutting::cross(along, from));
            const double nearest = std::clamp(place, 0.0, length);
            const double distance = std::hypot(place - nearest, aside);
            if (distance >= radius)
                continue;
            double z = stroke.from_z;
            if (slope != 0) {
                const double half = std::sqrt(std::max(0.0, radius * radius - aside * aside));
                z += slope * std::clamp(slope < 0 ? place + half : place - half, 0.0, length);
            } else if (length == 0)
                z = stroke.lowest();
            each(column, row, distance, z);
        }
    }
}

/** Takes away what a bit takes on a stroke. */
void take_away(Heights &side, const BitShape &bit, const Stroke &stroke);

} // namespace core::cam
