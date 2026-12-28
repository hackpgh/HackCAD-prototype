/**
 * @file
 * Measuring scales: where the ticks and numbers are, and their outlines (R-FEAT-029).
 */
#pragma once

#include "core/artwork/outlines.h"

#include <cstddef>
#include <string>
#include <vector>

namespace core::artwork {

/** The most ticks of one rule. */
inline constexpr std::size_t MOST_TICKS = 2000;
/** The fence scale of a router table (C4), in mm. */
inline constexpr double FENCE_LENGTH = 7.5 * 25.4, FENCE_TICK = 25.4 / 4, FENCE_NUMBER = 25.4, FENCE_DEPTH = 0.02 * 25.4;
/** How wide the lines are, unless the ticks are too close for it. */
inline constexpr double LINE_WIDTH = 0.5;

/** Which way a rule runs from zero, as the reader of the face sees it. */
enum class Way { right, left, up, down };

/** The sizes of a rule, in mm. */
struct Rule {
    double length = 0;
    double tick = 0;
    double number = 0; ///< Between two numbers: the whole units.
    double unit = 1;   ///< What the numbers count, in mm.
};

struct Tick {
    double at = 0;     ///< From zero, along the rule.
    double length = 0; ///< Across it.
};

struct Number {
    double at = 0;
    std::string text;
};

struct Marks {
    std::vector<Tick> ticks;
    std::vector<Number> numbers;
    double height = 0; ///< Of the numbers.
};

/** Why a rule cannot be made, in plain words; empty when it can. */
std::string problem_of(const Rule &rule);
/** Every tick and number, each measured from zero (C1 to C3). */
Marks marks_of(const Rule &rule);
/**
 * The outlines of a rule from a zero point. The numbers are upright whichever way it runs, beside the long ticks.
 * @param side of an upright rule: 1 has the ticks to the right of its line and -1 to the left; a level one has them above
 */
Shapes rule_shapes(const Rule &rule, Way way, kernel::Point2 zero, int side = 1);

} // namespace core::artwork
