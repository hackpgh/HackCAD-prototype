/**
 * @file
 * Hole tables on paper (R-DRW-008): their rows, read off the bodies, and a place for each tag beside its hole.
 */
#pragma once

#include "core/drawing/hole_table.h"
#include "core/drawing/holes.h"
#include "core/drawing/page.h"
#include "core/json.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace core::drawing {

inline constexpr const char *NO_HOLES = "No holes face this view"; ///< C7

/** The columns Hole, X, Y, Size and Depth (C1). */
inline constexpr std::size_t COLUMNS = 5;

/** A row, with the tag beside the hole. */
struct LaidRow {
    std::string hole; ///< Its key.
    std::array<std::string, COLUMNS> cells;
    Rect row;         ///< On paper, in the table.
    Rect tag;         ///< Around the text of the tag.
    std::optional<Stroke> leader; ///< When the tag had no room near its hole.
    kernel::Point2 at; ///< The middle of the hole on paper, and its radius there.
    double radius = 0;
};

/** A table on paper. One with more rows than the frame is high goes on beside itself, with its head again. */
struct LaidTable {
    std::string id, view;
    Rect rect;
    std::vector<Rect> heads;
    std::array<double, COLUMNS> widths{};
    std::vector<LaidRow> rows;
    kernel::Point2 origin;       ///< The point 0,0 on paper.
    bool picked = false, origin_gone = false; ///< Whether it was picked, and whether that corner is no longer there.
    std::string message;         ///< Instead of rows: that no hole faces the view, or that the part could not be rebuilt.
    bool failed = false;
};

/** Lays out the tables of a sheet and takes their room and that of their tags. */
std::vector<LaidTable> lay_out(const Evaluated &evaluated, const Sheet &sheet, Page &page);

/** Puts a table where it has room, on the right and high up if it can; `page` has the room of the others. */
void find_place(HoleTable &table, const Evaluated &evaluated, const Sheet &sheet, const Page &page);

/** Renews what a table remembers of its holes and of its point 0,0, as long as they are there. */
void note(HoleTable &table, const Evaluated &evaluated, const Sheet &sheet);

/** `holeTables` of the view `sheet`. */
json::Array to_json(const std::vector<LaidTable> &tables);

} // namespace core::drawing
