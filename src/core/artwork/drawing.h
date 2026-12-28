/**
 * @file
 * Drawings from SVG and DXF files, as outlines in mm (R-FEAT-027). The readers look at nothing but the bytes they are given: no scripts,
 * links or other files, and every count and depth has a limit.
 */
#pragma once

#include "core/artwork/outlines.h"
#include "core/refusal.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::artwork {

inline constexpr std::size_t MOST_DRAWING_BYTES = 50'000'000; ///< C7.
inline constexpr std::size_t MOST_CURVES = 100'000;           ///< C7.
/** Ends nearer than this, in mm, are one point: files round their numbers. */
inline constexpr double SAME_POINT = 1e-4;
/** The widest gap that is closed on request (C5). */
inline constexpr double SMALL_GAP = 0.01;

/** What a drawing file has, x to the right and y up, in mm. */
struct Drawing {
    Shapes filled;                      ///< Filled shapes of an SVG file, each element with its own holes.
    std::vector<kernel::Outline> loops; ///< The other closed outlines: one inside another is its hole.
    std::vector<kernel::Outline> open;  ///< Lines whose ends do not meet.
    bool has_units = true;              ///< Whether the file says how large it is.
    std::size_t texts = 0;              ///< Texts, which are left out: they need the font of the computer that made them.
};

/** Pieces of a file on their way to a Drawing. */
struct Runs {
    std::vector<std::vector<kernel::Outline>> filled; ///< The outlines of each filled element.
    std::vector<Inside> rules;                        ///< What is inside each of them.
    std::vector<kernel::Outline> lines;               ///< Connected lines, open or closed.
    bool has_units = true;
    std::size_t texts = 0;
    std::size_t curves = 0; ///< Counted while reading.
};

/** Why a drawing with too many curves is refused. */
Refusal too_many_curves();
/** Why a file with more than MOST_DRAWING_BYTES is refused. */
Refusal too_large_a_file();

using ReadRuns = std::variant<Runs, Refusal>;
/** Reads the bytes of a file. Both stop at MOST_CURVES, whatever the file repeats. */
ReadRuns read_svg(std::string_view bytes);
ReadRuns read_dxf(std::string_view bytes);

/** Reads a drawing by the ending of its name. Refuses a file that is too large, damaged, or has no outlines, with the reason (C7). */
std::variant<Drawing, Refusal> read_drawing(std::string_view name, std::string_view bytes);

/** Joins lines whose ends are nearer than `within`; the closed ones go to the first list and the others to the second. */
struct Joined {
    std::vector<kernel::Outline> closed, open;
};
Joined joined(std::vector<kernel::Outline> lines, double within);

/** What is raised or engraved: every closed outline, with `close_gaps` also those that a gap of at most SMALL_GAP keeps open. */
Shapes shapes_of(const Drawing &drawing, bool close_gaps);

/** How many outlines are closed, and the two ends of each open one (C4). Lengths as in the drawing. */
struct Counted {
    std::size_t closed = 0;
    std::vector<std::pair<kernel::Point2, kernel::Point2>> open;
    std::vector<kernel::Outline> open_lines;
};
Counted counted(const Drawing &drawing, bool close_gaps);

/** The smallest rectangle round everything in a drawing, its open lines too. */
Box box_of(const Drawing &drawing);

/** A drawing as the text that a project keeps, and back (C6). */
std::string kept_text(const Drawing &drawing);
std::optional<Drawing> drawing_from(std::string_view text);

} // namespace core::artwork
