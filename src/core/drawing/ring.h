/**
 * @file
 * The inside of the circle of a detail (R-DRW-006 C4): the lines of a view cut off where they leave it.
 */
#pragma once

#include "core/drawing/lines.h"
#include "core/kernel/kernel.h"

#include <optional>
#include <utility>

namespace core::drawing {

/** The piece of a straight line that lies in the circle; nothing when none does. */
std::optional<std::pair<kernel::Point2, kernel::Point2>> within(const kernel::Point2 &from, const kernel::Point2 &to, const Ring &ring);

/** What of the lines of a view lies in the circle. The loops of cut faces stay whole: their hatching is cut off when it is drawn. */
ViewLines within(const ViewLines &lines, const Ring &ring);

} // namespace core::drawing
