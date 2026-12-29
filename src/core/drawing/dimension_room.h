/**
 * @file
 * Where the labels of dimensions have room on a sheet (R-DRW-005 C3, A-DRW-1 P3): lengths on tracks outside the outline of
 * their view, 10 mm from it and 8 mm apart, and round ones and angles around what they measure. Computed on paper, without the
 * model.
 */
#pragma once

#include "core/drawing/dimension_layout.h"
#include "core/drawing/lines.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace core::drawing {

/** How far the first dimension line is from the outline of its view, and each further one from the last (mm on paper). */
inline constexpr double FIRST_TRACK = 10, NEXT_TRACK = 8;

/** What takes room on a sheet, in mm on paper. */
struct Room {
    Rect border;                ///< Everything stays within it.
    std::vector<Rect> views;    ///< Around what each view shows; a dimension keeps out of those that are not its own.
    std::vector<Rect> labels;   ///< Of the dimensions so far, and the title block.
    std::vector<Stroke> edges;  ///< The visible edges of all views; no label covers one.
    std::vector<Stroke> lines;  ///< The dimension lines and leaders so far.
    std::vector<Stroke> extensions; ///< Their extension lines.
};

/** A dimension that needs a place. */
struct Wish {
    Measured measured;    ///< Turned already.
    std::string text;
    std::size_t view = 0; ///< In Room::views.
    OnPaper paper;        ///< Of that view.
    bool machined = false; ///< Goes first when space is short (C5).
};

/** Whether a line crosses a rectangle or lies within it. */
bool crosses(const Stroke &line, const Rect &rect);

/** Whether any of those lines, or of those rectangles, takes room of a rectangle. */
bool covers(const Rect &rect, const std::vector<Stroke> &lines);
bool covers(const Rect &rect, const std::vector<Rect> &others);

/** The place of a rectangle that is nearest to a point. */
kernel::Point2 nearest(const Rect &rect, const kernel::Point2 &to);

/** The visible lines of a view as straight pieces on paper. */
std::vector<Stroke> visible_edges(const ViewLines &lines, const OnPaper &paper);

/** Takes the room of a dimension that is on the sheet. */
void take(Room &room, const Drawn &drawn);

/** A place for the label of a dimension, whose room is then taken; nothing when there is none. */
std::optional<Label> find_room(Room &room, const Wish &wish);

/** In which order dimensions get their places: machined faces first (C5), and shorter lengths nearer to the part. */
bool goes_before(const Wish &a, const Wish &b);

} // namespace core::drawing
