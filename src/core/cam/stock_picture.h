/**
 * @file
 * The blank of a playback as triangles, tile by tile, so that a move only renews the tiles that it cut (R-CAM-021 C1).
 */
#pragma once

#include "core/cam/stock_field.h"
#include "core/kernel/kernel.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace core::cam {

/** The face numbers of a tile. */
enum class Skin : std::uint32_t {
    whole = 1, ///< As the blank came.
    cut = 2    ///< Left by a bit.
};

class StockPicture {
  public:
    /** @param first the blank before anything is cut: what still has its height is `whole` */
    explicit StockPicture(Stock first) : first_(std::move(first)) {}

    /** Shows another moment and names the tiles that look different from the last one; the first time all of them. */
    std::vector<std::size_t> show(Stock stock);
    /** A tile as it is shown now, both sides and its walls, in the coordinates of the model. Empty where nothing is left. */
    kernel::Mesh tile(std::size_t tile) const;
    std::size_t tiles() const { return first_.top.tiles(); }

  private:
    Stock first_;
    std::optional<Stock> now_;
};

} // namespace core::cam
