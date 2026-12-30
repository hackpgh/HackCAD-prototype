/**
 * @file
 * What a mirrored library part keeps when it is no longer linked (R-LIB-015 C5), as `frozenPart` in the settings of its mirror:
 * which part it is, how it is made, where its copies stand and what they cut, so that it needs nothing of the original.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/json.h"

#include <memory>
#include <string_view>
#include <vector>

namespace eval::model_kept_parts {

/** What the mirror `body`, whose own step made `solid`, keeps; an empty object when it holds no copies of a library part. */
json::Value kept(const Plan &plan, const Body &body, const Solid &solid);

/** Takes what the feature of an unlinked mirror keeps: references as a step `library_part` has them, and what footprints need. */
void read(Step &step, const core::Feature &feature, const core::Model &model, std::string_view part);

/** The copies of the part that such a step has; null when it is not a library part. */
std::shared_ptr<const std::vector<Copy>> copies(const Step &step);

} // namespace eval::model_kept_parts
