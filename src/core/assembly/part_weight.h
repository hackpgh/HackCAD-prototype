/**
 * @file
 * How much a part weighs (R-MOT-015 C1, C7): its volume times the density of its material, which is that of its stock, of the filament it
 * is printed from, or one that a member typed for it; or the weight that a member typed. A part keeps what was typed in `weight`: either
 * `density` in kg/m³, or `kg` with the `volume` in mm³ that it had then; and `material`, what it was made of then. When that has changed,
 * what was typed says nothing about the part as it is, and it has no weight until somebody types it again.
 */
#pragma once

#include "core/assembly/placed_parts.h"
#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"

#include <string>
#include <vector>

namespace assembly {

/** What a part weighs at one place, in kg. */
struct Weight {
    double least = 0, most = 0; ///< The same when it is known exactly enough.
    std::string made_of;        ///< Such as `Oak`, `PLA` or `typed weight`.
    bool assumed = false;       ///< Of the stock of the project, because nobody chose one for the part.
    bool unknown = false;       ///< Nothing says what it is made of (C7).
    std::string trouble;        ///< Another reason why it has no weight, as a sentence; empty when it has one.
};

/** The weight of a part, whose bodies at one place these are, without references. */
Weight weight_of(const core::Model &model, const eval::Plan &plan, const core::Part &part, const std::vector<const PlacedBody *> &bodies);

/** The command `set_weight`. */
std::vector<core::Command> weight_commands();

} // namespace assembly
