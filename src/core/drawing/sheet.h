/**
 * @file
 * A drawing sheet as the document keeps it (M-DRW-1, R-DRW-003 C4): its paper, its views with their scales and places, and the
 * cells of the title block that the member typed, and its dimensions (R-DRW-004). Never the lines of a view: those are computed from the bodies.
 */
#pragma once

#include "core/drawing/dimension.h"
#include "core/drawing/geometric_tolerance.h"
#include "core/drawing/hole_table.h"
#include "core/json.h"

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::drawing {

/**
 * Where a section or a detail is taken (R-DRW-006), in mm of the model in the coordinates of the view it is taken from. Of a section
 * two points of its line, of a detail the middle of its circle in `from`. An end that was put on a corner or on the centre of a
 * round edge follows it (C5); the points are where it was found last.
 */
struct Taken {
    std::string of;         ///< The kind of the view it is taken from.
    kernel::Point2 from = {}, to = {};
    double radius = 0;      ///< Of the circle of a detail; 0 for a section.
    bool back = false;      ///< A section looks to the right of its line, going from `from` to `to`; otherwise to the left.
    std::optional<Anchor> from_on = {}, to_on = {};

    bool operator==(const Taken &) const = default;
};

/** One view on a sheet. */
struct SheetView {
    /** `front`, `top`, `right`, `bottom` or `iso`; one of each on a sheet, so it is also its name. That of a section is `section-A`
     * and that of a detail `detail-B`, with its letter. */
    std::string kind;
    double x = 0;        ///< Of its middle on the paper, in mm from the left edge.
    double y = 0;        ///< Likewise, from the bottom edge.
    double scale = 0;    ///< Paper per model, such as 0.25 for 1:4; 0 for that of the sheet.
    bool hidden = true;  ///< Hidden lines drawn dashed (R-DRW-002 C3); off for an isometric view unless turned on.
    bool smooth = false; ///< Edges between tangent faces drawn (R-DRW-002 C3).
    bool refs = false;   ///< Bodies of the process ref drawn too (R-DRW-002 C5).
    bool free = false;   ///< Dragged out of line with the view it was projected from (R-DRW-002 C6).
    std::optional<Taken> taken = {}; ///< Of a section or a detail.
    json::Object unknown = {}; ///< Fields that this HackCAD does not know, as they were read.

    bool operator==(const SheetView &) const = default;
};

/** A sheet of paper with views of parts (M-DRW-1). */
struct Sheet {
    std::string id;         ///< Such as `sheet-1`.
    std::string name;       ///< Such as `Sheet 1`.
    std::string size;       ///< `Letter`, `Tabloid`, `A4` or `A3`.
    bool portrait = false;  ///< Otherwise landscape.
    std::string projection; ///< `third` or `first`.
    std::string layout;     ///< `plain`, `shop`, `woodworking` or `casting`: the template of M-DRW-1 F4.
    std::vector<std::string> parts; ///< What the views show; a part that was deleted stays named (SCR-DRAW-01 S4).
    double scale = 1;       ///< Paper per model, as the title block gives it.
    std::vector<SheetView> views;
    std::vector<SheetDimension> dimensions; ///< Each in one of the views.
    std::vector<HoleTable> hole_tables;
    std::vector<GeometricTolerance> frames; ///< The geometric tolerances (R-DRW-011).
    std::map<std::string, std::string, std::less<>> cells; ///< Title-block cells the member typed, by cell (R-DRW-003 C3).
    std::string drawn_by;   ///< The member who made it.
    std::string changed;    ///< The day it was last changed, as YYYY-MM-DD.
    bool depth_hint_off = false; ///< The hint about hidden depths was closed on this sheet (R-DRW-007 C3).
    json::Object unknown = {}; ///< As in SheetView.

    bool operator==(const Sheet &) const = default;
};

/** The sheet as the document writes it: `sheet` in the schema. */
json::Value to_json(const Sheet &sheet);

/** Reads what to_json() gave, which the schema has checked already. */
Sheet sheet_of(const json::Value &value);

/** `{x, y}`, as `paper_point` in the schema, and a field that is one; 0, 0 when it is missing. */
json::Value point_json(const kernel::Point2 &point);
kernel::Point2 point_of(const json::Value &value, std::string_view name);

/** The view of a kind on a sheet; null when it has none. */
const SheetView *view_of(const Sheet &sheet, std::string_view kind);

/** The letter of a section or a detail: `A` of `section-A`; empty for another view. */
std::string letter_of(const SheetView &view);

/** The first letter that no section or detail of a sheet has (R-DRW-006 C3): A, B and so on without I, O and Q; AA after Z. */
std::string next_letter(const Sheet &sheet);

/** The view a projected view stays in line with, and whether they share x (above or below it) rather than y (beside it). */
struct Parent {
    std::string kind;
    bool shares_x = true;
};

/**
 * That of a view of a kind on a sheet (R-DRW-002 C6); none for the front and isometric views, which stand alone, for a detail, and
 * for a section that runs aslant or whose way up is not that of the view it is taken from.
 */
std::optional<Parent> parent_of(const Sheet &sheet, std::string_view kind);

} // namespace core::drawing
