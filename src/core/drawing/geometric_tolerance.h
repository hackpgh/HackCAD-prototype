/**
 * @file
 * A geometric tolerance as a sheet keeps it (R-DRW-011, ASME Y14.5): what of a face must be how exact, measured from which datums.
 * On paper it is a frame with a symbol, a value and the letters of the datums.
 */
#pragma once

#include "core/attach/part_name.h"
#include "core/json.h"
#include "core/kernel/anatomy.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::drawing {

/** Of how many datums a frame has the letters at most (R-DRW-011 C4). */
inline constexpr std::size_t MOST_DATUMS = 3;

struct GeometricTolerance {
    std::string id;             ///< Such as `geometric-tolerance-1`.
    std::string view;           ///< The kind of the view its line leads to.
    std::string characteristic; ///< `flatness`, `circularity`, `perpendicularity`, `parallelism`, `position` or `runout`.
    double value = 0;           ///< In mm.
    attach::PartName face;
    std::vector<std::string> datums = {}; ///< Their letters, the first one counts first.
    double x = 0, y = 0;                  ///< The upper left corner of the frame on the paper, in mm.
    json::Object unknown = {};            ///< As in SheetView.

    bool operator==(const GeometricTolerance &other) const;
};

/** What a geometric tolerance asks of its face. */
struct Characteristic {
    const char *id;
    const char *name;    ///< In plain words, as in "Flatness".
    const char *meaning; ///< In one sentence.
    bool datum;          ///< Whether it is measured from at least one datum (C3); otherwise from none.
};

/** All of them, in the order of the panel. */
const std::vector<Characteristic> &characteristics();

/** The one with an ID; null when there is none. */
const Characteristic *characteristic_named(std::string_view id);

/** A face as the rules see it: its form, and its normal or axis. */
struct FaceForm {
    kernel::Form form = kernel::Form::point;
    std::optional<kernel::Vec3> direction;
};

/** Why a characteristic does not fit a face (C2), in words for people; empty when it does. */
std::string misfit(std::string_view characteristic, const FaceForm &face);

/** Why the datums do not fit a characteristic of a face (C3); empty when they do. `datums` are in the order of the frame. */
std::string misfit(std::string_view characteristic, const FaceForm &face, const std::vector<std::string> &letters, const std::vector<FaceForm> &datums);

/** Whether the zone is a cylinder around an axis, so that the value has a diameter sign (C4). */
bool around_axis(std::string_view characteristic, kernel::Form form);

/** As the document writes it: an entry of `geometricTolerances` in the schema. */
json::Value to_json(const GeometricTolerance &one);
GeometricTolerance geometric_tolerance_of(const json::Value &value);

} // namespace core::drawing
