/**
 * @file
 * The lines of a view of bodies (A-DRW-1 P2, R-DRW-002): how each standard view looks at the model, its visible and hidden
 * edges after tidying, and the axes of its round faces. Lines are kept by the keys of the bodies and the view's settings, so that
 * a view is computed again only when one of its bodies changed (C7).
 */
#pragma once

#include "core/kernel/hidden_lines.h"
#include "core/kernel/kernel.h"
#include "core/kernel/project.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::drawing {

/** How a standard view (`front`, `top`, `right`, `bottom`, `iso`) looks at the model; nothing for another name. */
std::optional<kernel::Look> look_of(std::string_view kind);

/** Where a point of the model is in a view, in mm of the model: x to the right, y up. */
kernel::Point2 seen_at(const kernel::Look &look, const kernel::Vec3 &point);

/** The smallest box of a view that holds the eight corners of a box of the model: low and high corner. */
std::pair<kernel::Point2, kernel::Point2> seen_box(const kernel::Look &look, const kernel::Vec3 &low, const kernel::Vec3 &high);

/** An edge as a view draws it. */
struct Mark {
    bool hidden = false;
    kernel::Shadow shape; ///< In mm of the model, as kernel::hidden_lines() gives it: line, circle, arc, ellipse or curve.
};

/** Where the plane of a section cuts a body: the closed loops around what is solid there and around holes in it. */
struct CutFace {
    std::size_t body = 0; ///< Its place among the shapes.
    std::vector<std::vector<kernel::Point2>> loops; ///< In mm of the model, in the coordinates of the view.
};

/** What a view draws of bodies, in mm of the model. */
struct ViewLines {
    std::vector<Mark> marks;
    std::vector<kernel::RoundAxis> axes;
    std::vector<CutFace> cuts = {}; ///< Of a section (R-DRW-006); a body that stays whole has none.
};

/** The circle that a detail shows the inside of, in mm of the model in the coordinates of its view (R-DRW-006 C4). */
struct Ring {
    kernel::Point2 centre;
    double radius = 0;
};

/** How a view that is none of the standard ones sees the bodies (R-DRW-006). */
struct Special {
    std::optional<kernel::Look> look = {}; ///< Without one it looks as the kind of the key does.
    std::optional<kernel::Plane> cut = {}; ///< What is on the side of its normal is taken away; its x axis is the look's right.
    std::vector<bool> whole = {};          ///< By shape: stays uncut (C7).
    std::optional<Ring> ring = {};
};

/**
 * The edges merged where they lie on one another, and hidden ones left out where a visible one is drawn over them: one line for
 * an edge, however many pieces the kernel gave.
 */
std::vector<Mark> tidied(const std::vector<kernel::SeenEdge> &edges);

/** What a view's lines depend on: the keys of its bodies (as eval::text_of() gives them) and its settings. */
struct LinesKey {
    std::vector<std::string> bodies;
    std::string kind;
    bool hidden = true;
    bool smooth = false;
    Special special = {};
};

/**
 * The lines of a view of shapes, taken from those kept when the same key was asked for before; computed and kept otherwise. An
 * error when the kernel could not do it.
 */
kernel::Result<std::shared_ptr<const ViewLines>> lines_of(const std::vector<kernel::Shape> &shapes, const LinesKey &key);

/** How many views have been computed, not taken from those kept, since the program started (for R-DRW-002 C7). */
std::size_t computed_views();

/** How far an arc of a view goes, counter-clockwise from its start; pieces that were joined may run past a full turn. */
double sweep_of(const kernel::Shadow &arc);

} // namespace core::drawing
