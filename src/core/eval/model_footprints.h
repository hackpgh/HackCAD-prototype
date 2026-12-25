/**
 * @file
 * The steps of what a library part cuts into the bodies it sits on (R-LIB-006), also at the copies that patterns and mirrors make
 * of it (R-LIB-015), and what plan_of() takes from their features.
 *
 * A `footprint` feature has `of`, the ID of its `library_part`, and `body`, the body that it cuts. Its step reads the part's
 * settings, place and joint again, so that it needs no result of the part's body, and the gaps of the host's printer or machine
 * as values `gap.<fit>`. When the part has copies already, `from` names the bodies that hold them, and the step cuts them all.
 *
 * A pattern or a mirror of such a part adds to every body of its part of the project that could be a host a step
 * `footprint_copies` with its own ID (Plan's is_added()), which reads from `from` where the copies stand and cuts those that
 * the pattern or mirror made. `hosts` says which bodies the member chose; the others are cut only by a copy that touches them.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace eval::model_footprints {

/**
 * The host with the pieces of the part's footprint cut out (R-LIB-006 C1 to C4, C7): a round piece in a hole that the host has
 * there already, as large or larger, is left out; one that meets no material is counted in Solid::check. For both types.
 */
kernel::Result<Solid> footprint(const Inputs &inputs);

/** Takes what take_part() takes for the part it belongs to, the body it cuts and the gaps of the fits. */
void read_footprint(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** Places a footprint onto its host; when its part has copies already, also onto the other bodies that these may touch. */
void place_footprint(Plan &plan, Step step, std::string_view part);

/** Adds the steps `footprint_copies` for a pattern or mirror `made`, which left copies of a library part in the body `of`. */
void add_copies(Plan &plan, const Step &made, const std::string &of, std::string_view part);

/** The body of the library part that a body holds copies of: itself, or what it is a mirror of; null for any other. */
const Body *origin_of(const Plan &plan, const Body &body);

/** How many copies of its library part a body holds, by its steps (R-LIB-015 C3); 1 when no pattern repeats it. */
std::size_t copies_in(const Plan &plan, const Body &body);

} // namespace eval::model_footprints
