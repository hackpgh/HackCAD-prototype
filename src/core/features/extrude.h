/**
 * @file
 * The extrude feature (A-EVAL-1).
 */
#pragma once

#include "core/kernel/history.h"
#include "core/naming/names.h"

#include <string>
#include <string_view>
#include <vector>

namespace features {

/** What an extrude is made from. */
struct ExtrudeInputs {
    kernel::Profile profile;
};

/** The settings of an extrude. */
struct ExtrudeParams {
    double distance = 0; ///< Along the normal of the profile's plane, in millimetres.
};

/** The solid of an extrude. A pure function: it reads nothing but its inputs and settings, and changes nothing. */
kernel::Result<kernel::Made> evaluate(const ExtrudeInputs &inputs, const ExtrudeParams &params);

/**
 * The names of its faces: `step/line-3/side`, and `step/region(line-1,...)/start` and `end`.
 * @param region the name of the region as it was chosen: a cap keeps it when a piece of the outline is drawn anew
 * @param pieces the IDs of the pieces of each outline, the outer one first, in the order of the profile
 */
naming::FaceNames names(const kernel::Made &made, std::string_view step, const std::string &region,
                        const std::vector<std::vector<std::string>> &pieces);

} // namespace features
