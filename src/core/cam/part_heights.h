/**
 * @file
 * How high the finished part is at each place of its plan, seen from above and from below: what no bit may go under (R-CAM-020 C1).
 */
#pragma once

#include "core/cam/stock_field.h"
#include "core/kernel/kernel.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <unordered_map>
#include <vector>

namespace core::cam {

/** Where nothing of the part is. */
inline constexpr float NO_PART = -1e30F;

/** The part from its two sides. Heights count outwards, as those of a Stock. Only one thread may use it. */
class PartHeights {
  public:
    /** @param mesh of the part in the coordinates of the model */
    PartHeights(const kernel::Mesh &mesh, const Grid &grid);

    /** At the middle of a cell. */
    float at(Face side, int column, int row);
    /** At any place. */
    double height(Face side, cutting::Point place) const;
    /**
     * How far it is from the middle of a cell to where the part is more than `drop` lower, up to that same length: next to a wall a bit may be
     * that much farther in before it counts as cutting into the part.
     */
    float to_edge(Face side, int column, int row, double drop);

    /** About how many bytes the heights take that were asked for. */
    std::size_t room() const { return cells_ * sizeof(float) + (edges_[0].size() + edges_[1].size()) * 48; }

  private:
    struct Slope {
        std::array<cutting::Point, 3> points = {};
        std::array<double, 3> heights = {}; ///< Of the model.
        cutting::Box box = {};
    };
    struct Tile {
        float level = NO_PART;
        std::vector<float> cells = {}; ///< Empty when all have the same height.
    };
    const Tile &tile(Face side, int across, int up);

    Grid grid_;
    std::size_t cells_ = 0;
    std::vector<Slope> slopes_;
    std::map<std::pair<int, int>, std::vector<std::uint32_t>> bins_; ///< The slopes over each square of the plan.
    std::array<std::unordered_map<std::uint32_t, Tile>, 2> tiles_;
    std::array<std::unordered_map<std::uint32_t, float>, 2> edges_;
};

} // namespace core::cam
