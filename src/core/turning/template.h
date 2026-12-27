/**
 * @file
 * The drawing of a turned part at full size, tiled over pages that are taped together (R-WOOD-014, DLG-WOOD-02): where everything lies
 * on paper, in mm with x to the right and y up from the lower left corner of a page. The axis of the part lies along the pages, its
 * top end on the left. The words are put to it by who draws it.
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/turning/profile.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace turning {

inline constexpr double MARGIN = 12.7, OVERLAP = 12.7; ///< Of a page, in mm (C2).

/** What is drawn on a page, in mm of that page. */
struct Mark {
    /** `outline`, `centre`, `square`, `station` or `cross`. */
    std::string style;
    /** `line` x, y, x, y; `arc` centre, radius, and the two angles counter-clockwise in radians; or `circle` centre, radius. */
    std::string form;
    std::vector<double> numbers;
};

/** The number of a station, in a circle around a place. */
struct Tag {
    std::size_t station;
    kernel::Point2 at;
};

/** A piece of the table of the stations, below its own heading. */
struct Rows {
    kernel::Point2 at; ///< Its upper left corner.
    std::size_t first, count;
};

struct Page {
    double from = 0, to = 0; ///< What it shows of the part, from its top end; both 0 on a page that has only rows of the table.
    std::vector<Mark> marks;
    std::vector<Tag> tags;
    std::vector<kernel::Point2> tapes; ///< The middle of the words that say where to tape.
    std::vector<Rows> rows;
};

struct Template {
    kernel::Point2 paper;
    double check = 0;     ///< The side of the check square.
    kernel::Point2 square; ///< Its lower left corner, on every page.
    double row_height = 0, row_width = 0;
    std::vector<Station> stations;
    std::vector<Page> pages;
};

/**
 * The template of a part: `size` is `Letter` or `Tabloid`, `square` the station above which the blank stays square. Or why there is
 * none, when the part is too wide for the paper.
 */
std::variant<Template, std::string> template_of(const sketch::Sketch &profile, const Room &blank, std::optional<double> square, const std::string &size);

} // namespace turning
