/**
 * @file
 * The operations that the shapes of a part ask for (R-CAM-009 C1, C2, C4, C5): one for each step of the history that made something
 * the bit reaches from above, and the outline that frees the part.
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/workpiece.h"
#include "core/model.h"

#include <string>
#include <vector>

namespace core::cam {

/** What a setup can cut, and what it cannot reach. */
struct Proposals {
    std::vector<Operation> operations = {}; ///< Without an ID and a bit, in the order they are cut.
    std::vector<std::string> other_side = {}; ///< The names of the steps whose shapes look down, each once.
};

/**
 * What nothing in the job cuts yet and one of its setups reaches. The outline belongs to the last setup: before that the part would
 * be loose in those after it. It also waits while the only setup leaves shapes for the other side.
 */
Proposals proposals(const Model &model, const Job &job, const Setup &setup, const Workpiece &piece);

} // namespace core::cam
