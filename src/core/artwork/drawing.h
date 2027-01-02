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

/** Things of one kind that a file has and that are not read as they are drawn. */
struct Unread {
    std::string what;                  ///< As the format calls it: `HATCH`, `clip path`.
    std::size_t count = 1;
    std::optional<kernel::Point2> at;  ///< The first one, in mm, when it has a place.
    bool area = false;                 ///< Whether it may cover or take away an area, so that a layer of copper is not complete without it.
    bool hidden = false;               ///< The file has it and does not show it.
};
/** Adds one; a file with very many kinds gets one entry for the last of them. */
Unread &add_unread(std::vector<Unread> &to, std::string_view what, std::optional<kernel::Point2> at, bool area);
/** `HATCH`, or `HATCH (3)` for three of them. */
std::string named(const Unread &unread);

/** What a drawing file has, x to the right and y up, in mm. */
struct Drawing {
    Shapes filled;                      ///< Filled shapes of an SVG file, each element with its own holes.
    std::vector<kernel::Outline> loops; ///< The other closed outlines: one inside another is its hole.
    std::vector<kernel::Outline> open;  ///< Lines whose ends do not meet.
    bool has_units = true;              ///< Whether the file says how large it is.
    std::size_t texts = 0;              ///< Texts, which are left out: they need the font of the computer that made them.
    std::vector<Unread> unread = {};    ///< Whatever else is left out or looks different in the file.
};

/** One element of a file the way it is painted, for those who need the width of its lines. */
struct Ink {
    enum class End { round, flat, square };
    /** What is known about the width of its line. */
    enum class Line {
        even,
        changing,   ///< Not equally wide everywhere, and `width` is 0.
        stretched,  ///< Under a scale that is not the same in all directions, so that it is wider one way than the other.
        screen_wide ///< `vector-effect: non-scaling-stroke` under a scale: it is as wide as the screen that shows it says.
    };
    std::vector<kernel::Outline> lines;
    bool filled = false;
    Inside rule = Inside::any_direction; ///< What is inside, when it is filled.
    double width = 0;                    ///< Of its line; 0 when it has none or the file does not say it.
    End end = End::flat;                 ///< How an open line ends.
    bool round_corners = false;          ///< Otherwise the corners of the line are pointed.
    bool paper = false;                  ///< Painted white.
    std::string colour = {};             ///< `#rrggbb`, or `gradient`; empty when the file does not say it or it is not read.
    Line line = Line::even;
    bool faint = false;                  ///< Painted half transparent.
    bool dot = false;                    ///< A line without length, which its round or square ends make a filled shape.
};

/** Pieces of a file on their way to a Drawing. */
struct Runs {
    std::vector<std::vector<kernel::Outline>> filled; ///< The outlines of each filled element.
    std::vector<Inside> rules;                        ///< What is inside each of them.
    std::vector<kernel::Outline> lines;               ///< Connected lines, open or closed.
    std::vector<Ink> inks;                            ///< All of these once more, as they are painted.
    bool has_units = true;
    std::size_t texts = 0;
    std::vector<Unread> unread = {};
    std::size_t curves = 0; ///< Counted while reading.
};

/** Whether a move makes a round dot longer one way than the other, by more than 1 %. */
bool stretches(const Move &move);

/** Why a drawing with too many curves is refused. */
Refusal too_many_curves();
/** Why a file with more than MOST_DRAWING_BYTES is refused. */
Refusal too_large_a_file();

using ReadRuns = std::variant<Runs, Refusal>;
/** Reads the bytes of a file. Both stop at MOST_CURVES, whatever the file repeats. */
ReadRuns read_svg(std::string_view bytes);
ReadRuns read_dxf(std::string_view bytes);

/**
 * Reads a drawing by the ending of its name. Refuses a file that is too large, damaged, or has no outlines, with the reason (C7).
 * @param inks gets its elements as they are painted, for those who need the width of a line too
 */
std::variant<Drawing, Refusal> read_drawing(std::string_view name, std::string_view bytes, std::vector<Ink> *inks = nullptr);

/** The elements of a file as they are painted. Refuses what read_drawing() refuses, but for a file without any. */
struct Painted {
    std::vector<Ink> inks;
    bool has_units = true;
    std::size_t texts = 0;
    std::vector<Unread> unread = {};
};
std::variant<Painted, Refusal> read_painted(std::string_view name, std::string_view bytes);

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
