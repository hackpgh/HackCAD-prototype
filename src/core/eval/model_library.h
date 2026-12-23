/**
 * @file
 * The steps of a library part placed in a project and of what it cuts into its host (R-LIB-004 to R-LIB-006), and what plan_of()
 * takes from their features. Only steps.cpp, which lists them in registry(), and the tests use this.
 *
 * A `library_part` feature has `part` (the ID of a part that the project keeps in Model::library), `size`, `as` (`reference`,
 * `part` or `footprint`), `at` (nine numbers of a turn by rows and three of a shift, in mm), `move` (three numbers in mm added to a
 * joined place) and, when it is joined, `joint`: the `body` it sits on, the flat `face` of that body and the round `hole` in it, by
 * their names, the `connector` of the part that sits on the face, and the `cut` (1 for the first piece of the footprint) whose axis
 * is the hole's; without `cut` the connector's is (R-LIB-005 C6). The formulas of its settings are its own formulas
 * named `set.<setting>`. Step::data has the part's file, references its SHA-256 (`data`) and each setting as worked out.
 *
 * A `footprint` feature has `of`, the ID of its `library_part`, and `body`, the body that it cuts. Its step reads the part's
 * settings, place and joint again, so that it needs no result of the part's body, and the gaps of the host's printer or machine
 * as values `gap.<fit>`.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"

#include <array>
#include <string_view>

namespace eval::model_library {

/**
 * The turn of a part that sits on a face with this outward normal (R-LIB-005 C6): `turn` (by rows), then the shortest turn that
 * takes the part's up, as `turn` leaves it, along the normal.
 */
std::array<double, 9> onto_face(const std::array<double, 9> &turn, const kernel::Vec3 &normal);

/** The part at its place: free, or on the face and in the hole of its joint. */
kernel::Result<Solid> library_part(const Inputs &inputs);

/** Takes the kept file, the size, the settings, the place and the joint. */
void read_library_part(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** Places the part as a body of its own, with its feature's name. */
void place_library_part(Plan &plan, Step step, std::string_view part);

/**
 * The host with the pieces of the part's footprint cut out (R-LIB-006 C1 to C4, C7): a round piece in a hole that the host has
 * there already, as large or larger, is left out; one that meets no material is counted in Solid::check.
 */
kernel::Result<Solid> footprint(const Inputs &inputs);

/** Takes what read_library_part() takes for the part it belongs to, the body it cuts and the gaps of the fits. */
void read_footprint(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

} // namespace eval::model_library
