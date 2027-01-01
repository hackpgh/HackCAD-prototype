#include "core/electronics/arrange.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;

constexpr double ROUNDING = 1e-9;
constexpr double BESIDE = 1;      ///< Between a part that was not on the breadboard and the others, in mm.
constexpr double STEP = 1;        ///< Between the places that are tried for it.
constexpr double LARGEST = 1000;  ///< The side of the largest board that is tried.

/** A block along one axis. */
struct Reach {
    double at = 0, low = 0, high = 0;
};

/** Low and high end of the blocks when their spots are drawn together. */
std::pair<double, double> ends(const std::vector<Reach> &all, double scale) {
    std::pair<double, double> result{0, 0};
    for (std::size_t i = 0; i < all.size(); ++i) {
        const double low = all[i].at * scale + all[i].low, high = all[i].at * scale + all[i].high;
        result = i == 0 ? std::pair(low, high) : std::pair(std::min(result.first, low), std::max(result.second, high));
    }
    return result;
}

/** The largest scale up to 1 at which the blocks are no longer together than the room; nothing when there is none. */
std::optional<double> scale_for(const std::vector<Reach> &all, double room) {
    double scale = 1;
    for (const auto &one : all)
        for (const auto &other : all)
            if (const double apart = one.at - other.at; apart > ROUNDING)
                scale = std::min(scale, (room - one.high + other.low) / apart);
    if (scale < 0)
        return std::nullopt;
    const auto [low, high] = ends(all, scale);
    return high - low <= room + ROUNDING ? std::optional(scale) : std::nullopt;
}

std::vector<Reach> along(const std::vector<Block> &all, double Point2::*axis) {
    std::vector<Reach> result;
    for (const auto &one : all)
        result.push_back({one.at.*axis, one.low.*axis, one.high.*axis});
    return result;
}

bool overlap(const Block &one, const Block &other, double room) {
    return one.at.x + one.low.x < other.at.x + other.high.x + room - ROUNDING && other.at.x + other.low.x < one.at.x + one.high.x + room - ROUNDING &&
           one.at.y + one.low.y < other.at.y + other.high.y + room - ROUNDING && other.at.y + other.low.y < one.at.y + one.high.y + room - ROUNDING;
}

/** The free place nearest to the middle of the board, a quarter turn tried too. */
bool put_beside(Block &block, const std::vector<Block> &placed, Size board) {
    const auto quarter = Block{block.part, {}, block.rotation + 90, {-block.high.y, block.low.x}, {-block.low.y, block.high.x}};
    std::optional<Block> best;
    for (auto one : {block, quarter}) {
        const double right = board.width / 2 - EDGE_ROOM - one.high.x, top = board.height / 2 - EDGE_ROOM - one.high.y;
        for (double x = -board.width / 2 + EDGE_ROOM - one.low.x; x <= right + ROUNDING; x += STEP)
            for (double y = -board.height / 2 + EDGE_ROOM - one.low.y; y <= top + ROUNDING; y += STEP) {
                one.at = {x, y};
                if ((!best || std::hypot(x, y) < std::hypot(best->at.x, best->at.y) - ROUNDING) &&
                    std::ranges::none_of(placed, [&](const Block &other) { return overlap(one, other, BESIDE); }))
                    best = one;
            }
    }
    if (best)
        block = *best;
    return best.has_value();
}

/** Two blocks overlap that lay apart on the breadboard. */
bool pushed_together(const std::vector<Block> &before, const std::vector<Block> &after) {
    for (std::size_t i = 0; i < before.size(); ++i)
        for (std::size_t j = i + 1; j < before.size(); ++j)
            if (overlap(after[i], after[j], 0) && !overlap(before[i], before[j], 0))
                return true;
    return false;
}

/** The first board from a size on that works, both sides growing together. */
template <typename Works> Size grow(Size size, Works works) {
    size = {std::ceil(size.width - ROUNDING), std::ceil(size.height - ROUNDING)};
    while (std::max(size.width, size.height) < LARGEST && !works(size))
        size = {size.width + 1, size.height + 1};
    return size;
}

/** What the largest block needs on each axis, whole or with the arrangement at its distances. */
Size extent(const std::vector<Block> &all, double scale) {
    const auto x = ends(along(all, &Point2::x), scale), y = ends(along(all, &Point2::y), scale);
    return {x.second - x.first + 2 * EDGE_ROOM, y.second - y.first + 2 * EDGE_ROOM};
}

} // namespace

std::optional<std::vector<Block>> arrange(const std::vector<Block> &arranged, const std::vector<Block> &beside, Size board) {
    const Size room{board.width - 2 * EDGE_ROOM, board.height - 2 * EDGE_ROOM};
    double area = 0;
    for (const auto *list : {&arranged, &beside})
        for (const auto &one : *list)
            area += (one.high.x - one.low.x) * (one.high.y - one.low.y);
    const auto x = along(arranged, &Point2::x), y = along(arranged, &Point2::y);
    const auto wide = scale_for(x, room.width), high = scale_for(y, room.height);
    if (!wide || !high || room.width <= 0 || room.height <= 0 || area > room.width * room.height)
        return std::nullopt;
    const auto [left, right] = ends(x, *wide);
    const auto [bottom, top] = ends(y, *high);
    auto result = arranged;
    for (auto &one : result)
        one.at = {one.at.x * *wide - (left + right) / 2, one.at.y * *high - (bottom + top) / 2};
    for (auto one : beside) {
        if (!put_beside(one, result, board))
            return std::nullopt;
        result.push_back(std::move(one));
    }
    return result;
}

Size least_board(const std::vector<Block> &arranged, const std::vector<Block> &beside, bool apart) {
    return grow(extent(arranged, 0), [&](Size size) {
        const auto placed = arrange(arranged, beside, size);
        return placed && !(apart && pushed_together(arranged, *placed));
    });
}

Size whole_board(const std::vector<Block> &arranged, const std::vector<Block> &beside) {
    return grow(extent(arranged, 1), [&](Size size) { return arrange(arranged, beside, size).has_value(); });
}

} // namespace core::electronics
