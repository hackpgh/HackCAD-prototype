/**
 * @file
 * Depths of a part that no view of a sheet shows (R-DRW-007): the floors of pockets and of blind holes that are drawn solid from the
 * side nowhere and that no section passes through.
 */
#pragma once

#include "core/drawing/dimensions.h"
#include "core/drawing/sheet.h"

#include <functional>
#include <optional>
#include <string>

namespace core::drawing {

/** The largest of them, and the line of a section that would show it. */
struct HiddenDepth {
    std::string view;          ///< The kind of the view that the line goes across.
    kernel::Point2 from, to;   ///< On paper.
    std::optional<Anchor> on = {}; ///< Of a round floor: its edge, whose centre is `from`.
};

/** Nothing when every depth can be read off the sheet, or when it was stopped. */
std::optional<HiddenDepth> hidden_depth(const Evaluated &bodies, const Sheet &sheet, const std::function<bool()> &stop);

} // namespace core::drawing
