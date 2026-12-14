#include "core/features/extrude.h"

kernel::Result<kernel::Shape> features::evaluate(const ExtrudeInputs &inputs, const ExtrudeParams &params) {
    return kernel::extrude(inputs.profile, inputs.profile.plane.normal, params.distance);
}
