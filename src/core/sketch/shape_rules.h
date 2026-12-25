/**
 * @file
 * Rules for a shape that has none, or too few (R-LIB-018 C5 to C7): chosen from what holds in it as it is drawn, so that it keeps
 * its form and size and only its place and its angle are free.
 */
#pragma once

#include "core/sketch/sketch.h"

#include <optional>

namespace sketch {

/** A shape with its rules. */
struct HeldShape {
    Sketch sketch;
    bool as_one = false; ///< Its form is held by distances between its points, because it has curves that take no sizes (C7).
};

/**
 * The shape with rules that leave three freedoms, two of place and one angle, and no rule that others say already; circles about one
 * centre have only the two of place. The rules it has come first and stay as far as they hold and say something of their own. None of
 * them, and none that is added, may hold it to the axes or to a place: such as `horizontal` and `lock`. `middle` is a point of it, which
 * is tied to the shape too when nothing ties it yet. Nothing when no rules were found that do it.
 */
std::optional<HeldShape> held_shape(const Sketch &drawn, const Ref &middle);

} // namespace sketch
