/**
 * @file
 * The steps of splits and lips (R-FEAT-021, R-FEAT-022), and what plan_of() takes from their features. Only steps.cpp,
 * which lists them in registry(), and the tests use this.
 *
 * A split makes one step on the body it splits, which keeps the half behind the plane (Step::references `side` is
 * `back`), and one that starts a body of its own with the feature's ID, the half in front of it (`front`). The front step
 * reads the body as the step before the split left it: that step is its Step::after, its ID in references `after`, the
 * body in `original`. Both find the same plane and the same places for pins and bosses, so their halves fit. Step::values
 * has `offset`, `clearance`, `pinDiameter`, `pinLength`, `pins`, `dovetails` and `bosses`; Step::references has `plane`
 * (an origin plane) or `face` and `faceBody`, `screw`, `insert` (`yes`) and `places` and `bossPlaces`, each a JSON list of
 * places in the box of the cut face from 0 to 1, or null where the place is found.
 *
 * A lip makes one step on the body with the lip and one on the body with the groove; references `split` names the split
 * whose plane it uses and `side` is `lip` or `groove`. Step::values has `wall`, `clearance` and `nozzle`.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"

#include <string_view>

namespace eval::model_splits {

/** Half of a body, with pins or holes, dovetails or their grooves and screw bosses (R-FEAT-021). */
kernel::Result<Solid> split(const Inputs &inputs);

/** The lip on the inner side of the wall of one half of a hollow body, or the groove for it in the other (R-FEAT-022 C3). */
kernel::Result<Solid> lip(const Inputs &inputs);

/** Takes the body, the plane and the settings of a split. */
void read_split(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** The back half onto the body, the front half as a body of its own. */
void place_split(Plan &plan, Step step, std::string_view part);

/** Takes the split, the wall and the clearance of a lip. */
void read_lip(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** The lip onto one half of the split, the groove onto the other. */
void place_lip(Plan &plan, Step step, std::string_view part);

/** The ID of a step for Step::after: `id@body` when the ID stands on more than one body of the plan. */
std::string after_id(const Plan &plan, const std::string &id, const std::string &body);

/** The ID of the last step of a body that is not switched off, else of its first one; the body has steps. */
std::string last_step(const Body &body);

} // namespace eval::model_splits
