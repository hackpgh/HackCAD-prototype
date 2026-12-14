/**
 * @file
 * The extrude feature (A-EVAL-1).
 */
#pragma once

#include "core/kernel/kernel.h"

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
kernel::Result<kernel::Shape> evaluate(const ExtrudeInputs &inputs, const ExtrudeParams &params);

} // namespace features
