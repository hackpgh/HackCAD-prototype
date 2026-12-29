/**
 * @file
 * What a sheet shows of the marks on faces: a finish symbol for each machined face (R-DRW-010 C4), the letters of datums, and the
 * frames of geometric tolerances (R-DRW-011). Frames are where the member put them; the others look for room here. Their form:
 * geometric tolerances and datums as in ASME Y14.5, finish symbols as in ISO 1302 (docs architecture/drawings.md).
 */
#pragma once

#include "core/drawing/dimension_layout.h"
#include "core/drawing/dimensions.h"
#include "core/drawing/geometric_tolerance.h"
#include "core/drawing/page.h"
#include "core/drawing/sheet.h"
#include "core/marks/face_marks.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace core::drawing {

/** Some text of a symbol, around whose middle there is this much room. */
struct SymbolText {
    std::string text;
    Rect rect;
    double height = TEXT_HEIGHT;
};

/** A symbol on paper, as lines, circles, filled triangles and texts. */
struct Ink {
    std::vector<Stroke> lines;
    std::vector<Bow> bows;
    std::vector<std::array<kernel::Point2, 3>> filled;
    std::vector<SymbolText> texts;
};

/** A symbol that belongs to a face. */
struct LaidSymbol {
    enum class Kind { finish, datum, frame };
    Kind kind = Kind::finish;
    std::string id = {};      ///< Of the mark, or of the geometric tolerance.
    std::string view = {};
    Rect rect = {};          ///< Around it, without the line that leads to the face.
    Ink ink = {};
    std::string text = {};    ///< In words, such as `Ra 3.2`, `Datum A` or `Position 0.1 to A, B`.
    double finish = 0;        ///< Ra in µm, of a finish symbol.
    std::string characteristic = {}; ///< Of a frame.
    std::string missing = {}; ///< The letter of the datum that a frame has lost.
    std::string message = {}; ///< Unless the frame is right: what is wrong (C6).
};

struct LaidSymbols {
    std::vector<LaidSymbol> all;
    std::vector<std::string> not_shown; ///< Marks whose face no view of the sheet shows edge-on.
    std::vector<SymbolText> notes;      ///< Which standards the symbols follow, for those that are used.
};

/** What a frame says now of its face and datums. */
struct FrameNow {
    marks::MarkNow face;
    FaceForm form;
    std::string message; ///< Empty when all is right.
    std::string missing = {}; ///< The letter of the datum that is gone, when that is what is wrong.
};
FrameNow frame_now(const Evaluated &evaluated, const GeometricTolerance &frame);

/** The form of a face; `other` when it cannot be seen. */
std::optional<FaceForm> form_of(const Evaluated &evaluated, const marks::MarkNow &face);

/** The marks of the datums that a frame names, in its order; those that are not there are missing from `forms`. */
struct Datums {
    std::vector<FaceForm> forms;
    std::string missing; ///< The first letter that no face has now.
    bool own = false;    ///< One of them is the face itself.
};
Datums datums_of(const Evaluated &evaluated, const marks::MarkNow &face, const std::vector<std::string> &letters);

/** How wide the frame is; it is one FRAME_HEIGHT high. */
inline constexpr double FRAME_HEIGHT = 7;
double width_of(const GeometricTolerance &frame, kernel::Form form, const Display &display);

/** Lays out the symbols of a sheet and takes their room. With `right_only` frames with something wrong are left out. */
LaidSymbols symbols_on(const Evaluated &evaluated, const Sheet &sheet, Page &page, bool right_only);

/** Puts a frame where it has room near its face, in the first view that shows that edge-on; false when none does. */
bool find_place(GeometricTolerance &frame, const Evaluated &evaluated, Page &page);

/** The symbol of a characteristic around the point 0,0, as lines, circles and filled triangles in mm; at most 2.6 mm go each way. */
json::Value picture_of(const std::string &characteristic);

json::Array to_json(const std::vector<LaidSymbol> &symbols);
json::Array to_json(const std::vector<SymbolText> &texts);

} // namespace core::drawing
