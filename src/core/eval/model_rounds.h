/**
 * @file
 * The steps of fillets and chamfers with edge groups (R-FEAT-010 to R-FEAT-012), and what plan_of() takes from their
 * features. Only steps.cpp, which lists them in registry(), and the tests use this.
 *
 * A feature has `groups`, each `{letter, edges, same}`: a letter from A to Z, the names of its edges, and the letter of the
 * group whose sizes it takes. The sizes of a group are `sizeA`, of a chamfer also `size2A` and `angleA`; each length may be a
 * formula. A step works on the body of its edges. Its picks are the edges, in the order of the groups; Step::references has
 * `groups` with the letter of each pick (`AAB`), `chain` (`no`), of a fillet `corners` (`smooth`), of a chamfer `type`
 * (`equal`, `two`, `angle`) and `flip` with the letters of the flipped groups. Step::values has the sizes of every group,
 * those that it takes from another group with them.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/kernel/rounds.h"

#include <functional>

#include <string>
#include <string_view>
#include <vector>

namespace eval::model_rounds {

/** The names of the sizes that a fillet or a chamfer may have: `sizeA` to `sizeZ`, then `size2A` to `size2Z`. */
std::vector<std::string> size_names();

/**
 * Rounds the edges of every group with its radius (R-FEAT-010 C2). Standard corners: the groups one after the other, the
 * largest radius first and groups of one radius together, so that their order does not count (R-FEAT-012 C2). Smooth blend:
 * all in one operation, which fills a corner where three or more meet with one face (C1); `blend_failed` when that fails
 * while standard corners can be made (C4).
 */
kernel::Result<Solid> fillet(const Inputs &inputs);

/** Bevels the edges of every group with its distances or distance and angle, all in one operation (R-FEAT-011). */
kernel::Result<Solid> chamfer(const Inputs &inputs);

/** What makes a smooth blend: the kernel's round_sized(), unless a test puts an adapter in its place (R-FEAT-012 TC-2). */
using Blend = std::function<kernel::Result<kernel::Made>(const kernel::Shape &shape, const std::vector<kernel::EdgeSize> &edges)>;
/** Puts an adapter in the place of the kernel for smooth blends; null for the kernel. Set it only while nothing is computed. */
void set_blend(Blend blend);

/** Takes the groups, their edges and sizes and the settings of a fillet or a chamfer. */
void read_rounds(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

} // namespace eval::model_rounds
