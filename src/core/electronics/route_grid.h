/**
 * @file
 * The grid on which route assist looks for a way (R-ELEC-012 C1): a point every 0.1 mm on each copper layer, what it costs to pass
 * there, and the cheapest way between two sets of points. The same costs always give the same way (C6).
 *
 * The search is A*, Dijkstra's algorithm led by the distance that is left ("Advanced Algorithms and Data Structures", M. La Rocca, chapter 14). All costs
 * are whole numbers, so that the points that wait lie in one list for each cost instead of in a heap.
 */
#pragma once

#include "core/electronics/flat.h"
#include "core/kernel/kernel.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <vector>

namespace core::electronics {

/** The points of a rectangle, row by row. */
class RouteGrid {
public:
    static constexpr double STEP = 0.1; ///< In mm.

    /** Covers a box; `through` is a place that lies on a point exactly. */
    RouteGrid(const FlatBox &box, kernel::Point2 through);

    [[nodiscard]] std::size_t count() const { return m_wide * m_high; }
    [[nodiscard]] std::size_t wide() const { return m_wide; }
    [[nodiscard]] kernel::Point2 at(std::size_t cell) const;
    /** The nearest point; one on the rim for a place outside. */
    [[nodiscard]] std::size_t nearest(kernel::Point2 place) const;
    /** Calls `put(cell, distance)` for each point that is less than `reach` from a shape; 0 inside it. A point may come more than once. */
    void each_near(const Flat &flat, double reach, const std::function<void(std::size_t, double)> &put) const;
    /** Calls `put(cell)` for each point that is not inside a polygon. */
    void each_outside(const std::vector<kernel::Point2> &polygon, const std::function<void(std::size_t)> &put) const;

private:
    void each_inside(const std::vector<kernel::Point2> &polygon, const std::function<void(std::size_t)> &put) const;
    void each_near_line(kernel::Point2 from, kernel::Point2 to, double reach, const std::function<void(std::size_t, double)> &put) const;

    kernel::Point2 m_low;
    std::size_t m_wide = 0, m_high = 0;
};

/** What it costs beyond the way itself to pass each point. */
class RouteCosts {
public:
    static constexpr std::uint16_t BLOCKED = 0xFFFF, MOST = 4000;

    explicit RouteCosts(std::size_t cells) : m_costs(cells, 0) {}
    void block(std::size_t cell) { m_costs[cell] = BLOCKED; }
    /** Adds to a point that is not blocked. */
    void add(std::size_t cell, double cost);
    [[nodiscard]] bool blocked(std::size_t cell) const { return m_costs[cell] == BLOCKED; }
    [[nodiscard]] std::uint16_t of(std::size_t cell) const { return m_costs[cell]; }

private:
    std::vector<std::uint16_t> m_costs;
};

/** The costs on both layers and those of a via; a layer or vias that cannot be used are left out. */
struct RouteMap {
    RouteGrid grid;
    std::optional<RouteCosts> layers[2]; ///< Bottom, top.
    std::optional<RouteCosts> vias;
};

/** A point on a layer. */
struct RouteSpot {
    std::size_t cell = 0;
    bool top = false;
    bool operator==(const RouteSpot &) const = default;
};

/** A way through the grid. */
struct RouteWay {
    std::vector<RouteSpot> corners; ///< Where it starts, turns, changes the layer and ends.
    double length = 0;              ///< In mm.
};

/** What `find_way` may do. */
struct RouteLimits {
    bool vias = false;
    double longest = std::numeric_limits<double>::max(); ///< No way that costs more than one of this length, in mm.
};

/** The cheapest way from any of the starts to any of the ends; nothing when there is none, or when `stop` said so. */
std::optional<RouteWay> find_way(const RouteMap &map, const std::vector<RouteSpot> &starts, const std::vector<RouteSpot> &ends, const RouteLimits &limits,
                                 const std::function<bool()> &stop);

/** What the cheapest way from any of the starts costs to each point, without vias: the bottom first, then the top. */
std::vector<std::uint32_t> costs_from(const RouteMap &map, const std::vector<RouteSpot> &starts, const std::function<bool()> &stop);
/** A point that no way leads to. */
inline constexpr std::uint32_t NO_WAY = std::numeric_limits<std::uint32_t>::max();

} // namespace core::electronics
