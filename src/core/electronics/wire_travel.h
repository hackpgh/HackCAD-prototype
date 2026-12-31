/**
 * @file
 * How far apart two pins get while the joints between them move over all that they may (R-ELEC-031 C4).
 */
#pragma once

#include "core/electronics/model_parts.h"
#include "core/model.h"

#include <functional>
#include <string>
#include <vector>

namespace core::electronics {

/** Two places on parts that move apart, and what was found about them. */
struct Travel {
    PinPlace from, to;
    double longest = 0;                  ///< The straight way at its longest, in mm.
    bool moves = false;                  ///< Whether any joint changes it.
    std::vector<std::string> open_ended = {}; ///< The joints that change it and slide without a limit; those are taken as they stand.
};

/**
 * Fills in the travels. Each free movement of the assembly is tried from end to end, a turn in steps of 5 degrees and a way in twelfths,
 * and for a wire over several joints then one after the other from the best place found; a mechanism that has its longest way only at one
 * combination of three or more joints can be a little under.
 */
void reckon(const Model &model, const Stances &now, std::vector<Travel> &travels, const std::function<bool()> &stop);

} // namespace core::electronics
