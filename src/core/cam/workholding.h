/**
 * @file
 * What holds the blank in a setup, as the document keeps it (R-CAM-022 C1).
 */
#pragma once

#include "core/json.h"

#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** A clamp on the spoilboard: a block beside or on the blank. */
struct Clamp {
    double x = 0, y = 0;                       ///< Its left front corner, in mm from the left front corner of the blank as it lies in the setup.
    double width = 0, depth = 0, height = 0;   ///< In X, in Y, and up from the underside of the blank.
};

/** The workholding of a setup. */
struct Workholding {
    std::string kind = "none"; ///< `none` while nobody chose one, `clamps`, `vise` or `tape`.
    std::vector<Clamp> clamps = {};
    double jaw_width = 100, jaw_height = 25;   ///< Of a soft jaw of the vise, in mm.
    std::optional<json::Value> face = {};      ///< The name of the face that sits in the jaws.
    std::string confirmed = {};                ///< The key of the Grip that a member has checked; another one now means to ask again (C5).
    json::Object unknown = {};

    /** Whether there is anything to keep in a file. */
    bool is_set() const { return kind != "none" || !confirmed.empty(); }
};

json::Value to_json(const Workholding &holding);
Workholding workholding_of(const json::Value &value);

} // namespace core::cam
