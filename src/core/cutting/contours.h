/**
 * @file
 * Pieces joined into contours, and what a laser does with each (R-XCH-012 C1 to C3, C7; R-XCH-013 C4): ends that nearly meet are
 * joined, closed contours are outlines or holes by how they lie in each other, and gaps, duplicates and crossings are found. Nothing
 * here changes the model (C8): it works on copies of its lines.
 */
#pragma once

#include "core/cutting/pieces.h"

#include <cstddef>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::cutting {

/** Ends at most this far apart are one point, in mm, without a word (R-XCH-012 C1). */
inline constexpr double JOINED = 0.001;
/** Gaps below this are closed by "Join" without a question (C3). */
inline constexpr double SMALL_GAP = 0.01;
/** Open ends at most this far apart are a gap; further apart they are the ends of a line drawn so on purpose. */
inline constexpr double GAP = 1;

/** What a contour is to the part. */
enum class Role {
    outline,   ///< A closed contour around material.
    hole,      ///< A closed contour inside an outline.
    line,      ///< An open contour.
    engraving, ///< A recess of a face, such as engraved text.
};

/** What the machine does with a contour. */
enum class Operation { cut, score, engrave, leave_out };

/** A contour: pieces one after another. Outlines run counter-clockwise, holes and engravings clockwise. */
struct Contour {
    std::string key;  ///< The same for the same lines, whatever else changes: the sources, sorted.
    std::string name; ///< Such as "Outline", "Hole 2" or "Line 1".
    std::vector<Piece> pieces;
    bool closed = false;
    Role role = Role::line;
};

/** A gap between two open ends, which may be the two ends of one contour. */
struct Gap {
    Point from, to;
    double size = 0;
    std::size_t first = 0, second = 0; ///< The contours of the two ends.
};

/** The lines of a part, as contours. */
struct Flat {
    std::vector<Contour> contours;
    std::vector<Gap> gaps;              ///< Nearest first.
    std::set<std::string> engraved;     ///< The sources of engraved recesses.
};

/**
 * Joins pieces into contours, ends at most JOINED apart into one point; gives them roles, ways round, names and keys, and finds the gaps.
 * @param engraved sources whose closed contours are engravings
 */
Flat arrange(std::vector<Piece> pieces, std::set<std::string> engraved = {});

/** Closes some gaps of arrange() with straight lines and arranges again; the lines of `flat` stay as they are (C8). */
Flat close_gaps(const Flat &flat, const std::vector<std::size_t> &gaps);

/** What the machine should do with a contour at first (R-XCH-013 C4). */
Operation proposed(const Flat &flat, std::size_t contour);

/** Contours that cross each other, or lie on top of each other, by their numbers (R-XCH-012 C7). */
struct Overlaps {
    std::vector<std::pair<std::size_t, std::size_t>> duplicates; ///< The same lines twice.
    std::vector<std::pair<std::size_t, std::size_t>> crossings;  ///< Others that meet.
};

/** Finds them among the contours that are not left out. */
Overlaps overlaps(const Flat &flat, const std::vector<Operation> &operations);

/** The points of a contour, closed ones without the first point again at the end. */
std::vector<Point> ring_of(const Contour &contour, double within = CLOSE);

} // namespace core::cutting
