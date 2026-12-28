/**
 * @file
 * A dimension on a drawing sheet as the document keeps it (M-DRW-1 F6, R-DRW-004): what it measures, where its label is, and
 * what it measured when that was found last. The value that a sheet shows is worked out from the bodies, never typed.
 */
#pragma once

#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/naming/reference.h"
#include "core/tolerance/tolerance.h"

#include <optional>
#include <string>
#include <vector>

namespace core::drawing {

/** An edge or a corner that a dimension measures, by its name (R-DRW-004 C3). */
struct Anchor {
    bool corner = false; ///< Otherwise an edge.
    std::string feature; ///< The body, by the step that made it, such as `extrude-1`.
    std::string path;    ///< The name of the edge; for a corner that of an edge which ends there.
    std::string other = {}; ///< For a corner a second edge which ends there, so that it is the corner of both; empty when none has a name.
    std::optional<naming::Fingerprint> seen = {}; ///< What the edge looked like when it was found last.
    kernel::Vec3 at = {};   ///< Where the corner was then.

    bool operator==(const Anchor &) const = default;
};

/** A size of the model that an imported dimension shows (R-DRW-005). */
struct Source {
    std::string feature; ///< A sketch or another step.
    std::string size;    ///< The rule of the sketch, or the setting of the step; `hole` for the callout of a hole.

    bool operator==(const Source &) const = default;
};

/** One more thing that the callout of a hole says after its diameter. */
struct Extra {
    std::string kind;  ///< `thread`, which stands in place of the diameter, `through`, `depth`, `counterbore` or `countersink`.
    double value = 0;  ///< In mm: the depth or the diameter.
    double angle = 0;  ///< Of a countersink, in degrees.
    std::string text = {}; ///< Of a thread: `M5×0.8`.
    std::optional<tolerance::Tolerance> tolerance = {};

    bool operator==(const Extra &) const = default;
};

/** What a dimension measures, in the coordinates of its view: mm of the model, x to the right and y up. */
struct Measured {
    enum class Form { straight, diameter, radius, angle };
    Form form = Form::straight;
    /** Where extension lines may start: of a length the points at its two ends, of an angle the ends of its two edges. */
    std::vector<kernel::Point2> first = {}, second = {};
    kernel::Point2 way = {};    ///< Of a length: the way it is measured, of length 1.
    bool round = false;         ///< Of a length: straight across a turned part, so that it is a diameter.
    bool points = false;        ///< Between two points, so that it can also be level or upright.
    kernel::Point2 centre = {}; ///< Of a circle, or where the edges of an angle meet.
    double radius = 0;          ///< Of the circle.
    double start = 0;           ///< Of an arc, in radians, counter-clockwise.
    double sweep = 0;           ///< How far an arc goes; a full circle has 2 pi.
    double value = 0;           ///< In mm; of an angle it follows from the edges.
    int count = 1;              ///< How many equal holes or radii it stands for: "4X".
    std::vector<Extra> more = {};
    /** How far it may be off, of the size of the model or of a dimension that only the sheet has (R-MACH-002 C7). */
    std::optional<tolerance::Tolerance> tolerance = {};

    bool operator==(const Measured &) const = default;
};

/** What a tolerance is of: the size in mm, or an angle in degrees. */
double amount_of(const Measured &measured);

/** Where a label is, in mm on paper from what is measured, so that it follows when that changes or its view moves. */
struct Label {
    /** Of a length along it, from its middle. Of a circle the direction from its centre, in radians. Of an angle the share of the
     * way from its first edge to its second. */
    double along = 0;
    /** Of a length: past the points on its side. Of a circle: past the rim, negative inside. Of an angle: from where the edges
     * meet. */
    double across = 0;
    bool below = false; ///< Of a length: on the side away from its way turned by a quarter to the left.

    bool operator==(const Label &) const = default;
};

/** A dimension on a sheet. */
struct SheetDimension {
    std::string id;   ///< Such as `dimension-1`.
    std::string view; ///< The kind of its view.
    std::vector<Anchor> of;      ///< What was picked: one or two; none for an imported one.
    std::vector<Source> sources; ///< What was imported: one, or several equal ones; none for a picked one.
    /** Between two points: 0 along them, 1 level, 2 upright. Of an angle: 1 when the first edge is taken the other way round from
     * where they meet, 2 when the second is, 3 for both. */
    int turn = 0;
    Label label;
    Measured last; ///< What it measured when it was found last, shown while that is lost (C4); a picked one keeps its tolerance here.
    json::Object unknown = {}; ///< Fields that this HackCAD does not know, as they were read.

    bool operator==(const SheetDimension &) const = default;
};

/** As the document writes them: `sheet_dimension`, `measured` and `label_place` in the schema. */
json::Value to_json(const SheetDimension &dimension);
json::Value to_json(const Anchor &anchor);
json::Value to_json(const Measured &measured);
json::Value to_json(const Label &label);
json::Value to_json(const Source &source);

/** Reads what to_json() gave, which the schema has checked already. */
SheetDimension dimension_of(const json::Value &value);
Anchor anchor_of(const json::Value &value);
Measured measured_of(const json::Value &value);
Label label_of(const json::Value &value);
Source source_of(const json::Value &value);

} // namespace core::drawing
