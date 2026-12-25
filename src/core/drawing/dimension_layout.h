/**
 * @file
 * How a dimension is drawn on paper in the Standard style (UXR-DRAW-001, A-DRW-1 P3): extension lines, dimension line, arrows and
 * a label 3.5 mm high. Computed from what is measured and where the label is, without the model.
 */
#pragma once

#include "core/drawing/dimension.h"
#include "core/drawing/layout.h"
#include "core/units.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::drawing {

/** How high the text of a dimension is, in mm on paper, at every scale (R-DRW-004 C5). */
inline constexpr double TEXT_HEIGHT = 3.5;
/** How long an arrow is, in mm on paper. */
inline constexpr double ARROW = 3;

/** A straight line on paper. */
struct Stroke {
    kernel::Point2 from, to;
};

/** A piece of a circle on paper; angles in radians, counter-clockwise. */
struct Bow {
    kernel::Point2 centre;
    double radius = 0, start = 0, sweep = 0;
};

/** An arrow: its tip, and the way it points. */
struct Arrow {
    kernel::Point2 tip, way;
};

/** A dimension on paper. */
struct Drawn {
    std::vector<Stroke> extensions; ///< From what is measured to the dimension line.
    std::vector<Stroke> lines;      ///< The dimension line, or the leader of a round one.
    std::vector<Bow> bows;          ///< The dimension line of an angle.
    std::vector<Arrow> arrows;
    Rect label;                     ///< Around the text.
    std::string text;
};

/** The room that a label with this text takes. */
Rect label_around(const kernel::Point2 &middle, const std::string &text);

/** What is measured when the dimension is turned (see SheetDimension::turn): the way and the value follow. */
Measured turned(Measured measured, int turn);

/** The label's text: `60`, `Ø8`, `4X R5`, `30°`, with what else a hole's callout says. */
std::string label_text(const Measured &measured, const Display &display);

/** The dimension on paper. `measured` is turned already. */
Drawn drawn(const Measured &measured, const Label &label, const OnPaper &paper, const std::string &text);

/** Where a label goes when its middle is put at a place on paper, and how the dimension then turns. */
struct Put {
    Label label;
    int turn = 0;
};
Put put(const Measured &measured, const kernel::Point2 &at, const OnPaper &paper, const Display &display);

/** As the view `sheet` gives it: `drawn_dimension_on_paper` in the schema. */
json::Object to_json(const Drawn &drawn);

} // namespace core::drawing
