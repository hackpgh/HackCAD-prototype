/**
 * @file
 * What has to be asked about measured heights (R-CAM-037 C22): a number typed in the wrong unit or without its minus sign is inside of
 * what is taken, and would cut far too deep or not at all. A single one stands out from the points around it. Several in a block agree with
 * each other, so the steps between neighbours are looked at, and the surface at the zero of the job, where the height is 0. An even slope
 * shows none of that: what is far from 0 is asked about too, and heights in another unit than the machine's always.
 */
#pragma once

#include "core/cutting/pieces.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace core::cam {

/** A height farther than this from what the points around it suggest has to be confirmed, in mm; a value of our own. */
inline constexpr double STANDS_OUT = 0.3;
/** Two neighbours whose heights differ by more than this are asked about too, in mm; a value of our own. */
inline constexpr double LARGE_STEP = 0.5;
/** And a surface that is farther than this from 0 at the zero of the job, in mm; a value of our own. */
inline constexpr double OFF_ZERO = 0.3;
/** Outside of the grid a board may slope up to the zero: so much more for each mm of the way, and so much at the most in all, in mm. */
inline constexpr double SLOPES = 0.005, MOST_OFF_ZERO = 0.6;
/** Once all are known, a height farther than this from 0 is asked about wherever it is, in mm; a value of our own. */
inline constexpr double FAR_OFF = 0.6;

/** A point that stands out. */
struct OddHeight {
    std::size_t point = 0; ///< Its place, from 0.
    double by = 0;         ///< How much higher it is than the points around it suggest, in mm; below 0 when it is lower.
};

// trace: R-CAM-037.C22
/** The points that stand out, in order. One with too few neighbours to tell is none of them. */
std::vector<OddHeight> doubts_in(const std::vector<std::optional<double>> &heights, int columns, int rows);

/** Something that somebody has to look at again. */
struct Question {
    enum class About { unit, around, neighbour, whole };
    About about = About::around;
    std::size_t point = 0; ///< The one that is asked about, from 0; for the zero the nearest one, for the unit an example.
    double by = 0;         ///< How far it is off: from what the points around it suggest, from its neighbour, or the surface from 0.
    std::size_t other = 0; ///< The neighbour.
    double away = 0;       ///< From the zero to the grid, in mm; 0 inside of it.
    bool off_zero = false; ///< About the whole: that the surface is not near 0 at the zero.
    std::optional<std::size_t> farthest = {}; ///< About the whole: the point that is farthest from 0, when that is far.
    std::size_t count = 0; ///< About the unit: how many were entered in the other one.
};

inline bool is_about_point(const Question &one) { return one.about == Question::About::around || one.about == Question::About::neighbour; }

// trace: R-CAM-037.C22
/** All questions about the heights of a grid over `area`: those about points in order, each asked about once, and one about the whole. */
std::vector<Question> questions_in(const std::vector<std::optional<double>> &heights, int columns, int rows, const cutting::Box &area);

// trace: R-CAM-037.C22
/** What is asked once all heights are known and some were entered in another unit than the machine's. `inches` has those that were in inches. */
std::optional<Question> unit_in(const std::vector<std::optional<double>> &heights, const std::vector<std::optional<double>> &inches, bool machine_in_inches);

} // namespace core::cam
