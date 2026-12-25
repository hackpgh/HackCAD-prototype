/**
 * @file
 * A hole table as a sheet keeps it (M-DRW-1, R-DRW-008): its view, its place, the point its positions are measured from, and
 * which hole has which tag, so that tags stay while the part changes (C6). Never its rows: those are read off the bodies.
 */
#pragma once

#include "core/drawing/dimension.h"
#include "core/json.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace core::drawing {

struct FacingHole;

/** A tag that a hole has or had: `A1`. */
struct HoleTag {
    std::string key, kind; ///< Of the hole, as in FacingHole.
    kernel::Point2 at;     ///< Where the hole was last, in mm of the model in the coordinates of the view.
    std::string letter;
    int number = 0;
    bool gone = false;     ///< Its hole is no longer there, or has another size; the tag is not given again to another one.

    std::string text() const { return letter + std::to_string(number); }
    bool operator==(const HoleTag &) const = default;
};

struct HoleTable {
    std::string id;      ///< Such as `hole-table-1`.
    std::string view;    ///< The kind of its view; one table for each.
    double x = 0, y = 0; ///< Its upper left corner on the paper, in mm.
    std::optional<Anchor> origin = {}; ///< The corner or round edge that was picked as 0,0; otherwise the lower left corner of the view (C3).
    kernel::Point2 origin_at = {};     ///< Where that was last.
    std::vector<HoleTag> tags;
    json::Object unknown = {};         ///< As in SheetView.

};

/** The letter with a number counted from 0: A, B and so on without I, O and Q; AA after Z. */
std::string letter_at(std::size_t number);

/**
 * The tags of holes, in their order, and after them those that are gone. A hole keeps its tag while its size and type stay, a new
 * one gets the next number of its letter, and a new size the next letter (C2, C6).
 */
std::vector<HoleTag> tagged(const std::vector<HoleTag> &before, const std::vector<FacingHole> &holes);

/** As the document writes it: an entry of `holeTables` in the schema. */
json::Value to_json(const HoleTable &table);
HoleTable hole_table_of(const json::Value &value);

} // namespace core::drawing
