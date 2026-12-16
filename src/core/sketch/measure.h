/**
 * @file
 * Reading sizes off the geometry. A dimension that only measures shows such a size and holds nothing (R-SKT-024.C5).
 */
#pragma once

#include "core/sketch/curves.h"
#include "core/sketch/sketch.h"

#include <optional>
#include <string>
#include <utility>

namespace sketch {

/** The size that a dimension has now, with the sign that its type gives it; nothing for a rule without a size and for an offset. */
std::optional<double> measured(const Sketch &sketch, const Constraint &rule);

/** Brings every dimension that only measures up to date. */
void measure(Sketch &sketch);

/** The two places between which a length or a distance runs; nothing for another rule. */
std::optional<std::pair<Vec, Vec>> span(const Sketch &sketch, const Constraint &rule);

} // namespace sketch
