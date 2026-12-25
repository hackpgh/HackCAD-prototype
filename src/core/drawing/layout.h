/**
 * @file
 * Where the views of a new sheet go and at what scale (A-DRW-1 P2, R-DRW-001): the paper, the frame and the title block, the
 * standard views in first or third angle or the flat-part arrangement, and the largest scale at which they fit. Lengths on paper
 * are in mm, with x to the right and y up from the lower left corner.
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/units.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::drawing {

/** Space between views, and between the views and the frame or the title block (C4), and from the paper's edge to the frame. */
inline constexpr double GAP = 10;

/** A rectangle on paper: its lower left corner and its size. */
struct Rect {
    double x = 0, y = 0, width = 0, height = 0;
};

/** Whether two rectangles share more than an edge. */
bool overlap(const Rect &a, const Rect &b);

/** Whether a rectangle lies within another; it may touch its edges. */
bool inside(const Rect &inner, const Rect &outer);

/** Where a view puts the points it sees, in mm of the model, on paper. */
struct OnPaper {
    double x = 0, y = 0;   ///< Of the middle of the view on paper.
    double scale = 1;      ///< Paper per model.
    kernel::Point2 middle; ///< Of what the view sees.
    kernel::Point2 at(double px, double py) const { return {x + (px - middle.x) * scale, y + (py - middle.y) * scale}; }
    kernel::Point2 at(const kernel::Point2 &point) const { return at(point.x, point.y); }
};

/** The size of a sheet: `Letter`, `Tabloid`, `A4` or `A3` (C1); nothing for another name. */
std::optional<kernel::Point2> paper_of(std::string_view size, bool portrait);

/** The next larger sheet: Tabloid after Letter, A3 after A4; empty after those. */
std::string larger_than(std::string_view size);

/** The frame of a sheet of that size. */
Rect border_of(const kernel::Point2 &paper);

/** The title block of a sheet of that size, in the lower right corner of the frame. */
Rect title_block_of(const kernel::Point2 &paper);

/** The scales to choose from, largest first (C4): as how many mm on paper one mm of the part takes. */
std::vector<double> scales_for(Units units);

/** A scale as people write it: `1:4`, `2:1`, `1:1`. */
std::string scale_text(double scale);

/** A view of a new sheet: its kind and where its middle is on paper. */
struct PlacedView {
    std::string kind;
    double x = 0, y = 0;
    double width = 0, height = 0; ///< On paper, at the sheet's scale.
};

/** How large each view of the part is, in mm of the part, by kind. */
struct ViewSize {
    std::string kind;
    double width = 0, height = 0;
};

/** What a new sheet asks for. */
struct SheetWish {
    std::string size = "A4";
    bool portrait = false;
    std::string projection = "first"; ///< `first` or `third`.
    bool flat = false;                ///< Top, bottom and isometric instead of the standard views (C3).
    Units units = Units::mm;
};

/** Where the views go, or why they do not fit. */
struct SheetPlan {
    kernel::Point2 paper;
    bool fits = false;
    double scale = 0; ///< The one chosen; the smallest one when nothing fits.
    std::vector<PlacedView> views;
    std::string message; ///< When it does not fit: "Too big for A4 at 1:100 · Try A3" (C6).
    std::string next;    ///< The larger sheet that message names; empty when there is none.
};

/** The kinds of the views of a sheet: front, top, right and iso, or top, bottom and iso for a flat part. */
std::vector<std::string> kinds_of(bool flat);

/** Places the views of these sizes on a sheet at the largest scale at which they fit (C2, C3, C4, C6). */
SheetPlan plan_sheet(const SheetWish &wish, const std::vector<ViewSize> &sizes);

} // namespace core::drawing
