#include "core/electronics/standoffs.h"

#include "core/features/hole_sizes.h"

#include <algorithm>
#include <optional>
#include <vector>

namespace core::electronics {
namespace {

constexpr double PLAY = 0.1; ///< A screw needs at least this much more room than its thread is wide, in mm.
constexpr double WALL = 1.5; ///< Around the hole for an insert, in mm.

} // namespace

std::optional<Fixing> fixing_for(double hole) {
    std::optional<Fixing> best;
    double widest = 0;
    for (const auto &size : features::hole_sizes()) {
        const auto *insert = size.insert || size.inch ? nullptr : features::matching_size(size.id, true);
        if (!insert || size.nominal + PLAY > hole + 1e-9 || size.nominal <= widest)
            continue;
        widest = size.nominal;
        best = Fixing{size.id, insert->clearance, insert->head, size.tap_drill, insert->clearance + 2 * WALL};
    }
    return best;
}

std::vector<kernel::Point2> corners_around(const std::vector<kernel::Point2> &outline) {
    if (outline.empty())
        return {};
    auto low = outline.front(), high = low;
    for (const auto &point : outline) {
        low = {std::min(low.x, point.x), std::min(low.y, point.y)};
        high = {std::max(high.x, point.x), std::max(high.y, point.y)};
    }
    return {low, {high.x, low.y}, high, {low.x, high.y}};
}

} // namespace core::electronics
