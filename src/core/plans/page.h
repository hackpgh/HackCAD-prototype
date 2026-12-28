/**
 * @file
 * A drawn page of the plans while it is filled (R-WOOD-019): views, dimensions, texts and rings with numbers, in mm on paper with x to
 * the right and y up from the lower left corner. It looks like a drawing sheet (R-DRW-001 to R-DRW-004) with a heading above.
 */
#pragma once

#include "core/drawing/dimension_room.h"
#include "core/drawing/layout.h"
#include "core/drawing/lines.h"
#include "core/drawing/title_block.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace plans {

using core::drawing::OnPaper;
using core::drawing::Rect;
using kernel::Point2;
using kernel::Vec3;

/** Bodies to draw, with a key for each that stays the same while its shape does, and the box around them. */
struct Seen {
    std::vector<kernel::Shape> shapes;
    std::vector<std::string> keys;
    Vec3 low, high;
    /** Adds a shape after a motion; false when that could not be done. */
    bool add(const kernel::Shape &shape, const std::string &key, const kernel::Motion &motion = {});
};

/** The text shortened with `…` to what has room in a width, for letters of a height (mm). */
std::string shortened(const std::string &text, double width, double height);

class Page {
  public:
    Page(std::string title, const Point2 &paper);
    /** A bare page, without a heading, a border and a title block. */
    explicit Page(const Point2 &paper) : paper_(paper) {}

    /** Lines below the title, each as long as it has room; they make the free area smaller. */
    void say(const std::vector<std::string> &lines);
    /** What is free between the heading and the title block. */
    Rect area() const;
    const Point2 &paper() const { return paper_; }

    void view(const std::string &kind, const OnPaper &paper, const Rect &box, const core::drawing::ViewLines &lines);
    void dimension(const core::drawing::Drawn &drawn);
    /** `align` is `left`, `middle` or `right` of the place, which is on the line that the letters stand on. */
    void text(const Point2 &at, const std::string &text, double height, const char *align = "left", bool bold = false);
    void line(const Point2 &from, const Point2 &to);
    /** A number in a circle. */
    void ring(const Point2 &centre, double radius, const std::string &number);

    /** The page with these cells in its title block. */
    json::Object json(const std::vector<core::drawing::TitleCell> &cells) const;
    /** A bare page, whose views are drawn only within a rectangle. */
    json::Object bare(const Rect &clip) const;

  private:
    json::Object drawn() const;

    std::string title_;
    Point2 paper_;
    double top_ = 0; ///< Where the free area ends.
    json::Array views_, dimensions_, texts_, lines_, rings_;
};

/** Draws a view of bodies as they are seen from a side; nothing when its lines could not be computed. */
struct DrawnView {
    std::string kind;
    OnPaper paper;
    Rect box;
    std::shared_ptr<const core::drawing::ViewLines> lines;
};
std::optional<DrawnView> draw(Page &page, const Seen &seen, const std::string &kind, const Point2 &at, double scale, bool hidden, const core::drawing::Special &special = {});

/** The largest usual scale at which something of this size (mm of the model) has room in a width and height on paper. */
double scale_that_fits(const Point2 &size, const Point2 &room, core::Units units);

} // namespace plans
