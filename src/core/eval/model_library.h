/**
 * @file
 * The step of a library part placed in a project (R-LIB-004, R-LIB-005), and what plan_of() takes from its feature; what it cuts
 * into its host is in model_footprints.h. Used by steps.cpp, which lists them in registry(), by
 * drawing/sections.cpp, which leaves bolts and shafts uncut, and by the tests.
 *
 * A `library_part` feature has `part` (the ID of a part that the project keeps in Model::library), `size`, `as` (`reference`,
 * `part`, `footprint` or `mount`), `at` (nine numbers of a turn by rows and three of a shift, in mm), `move` (three numbers in mm added to a
 * joined place) and, when it is joined, `joint`: the `body` it sits on, the flat `face` of that body and the round `hole` in it, by
 * their names, the `connector` of the part that sits on the face, and the `cut` (1 for the first piece of the footprint) whose axis
 * is the hole's; without `cut` the connector's is (R-LIB-005 C6). The formulas of its settings are its own formulas
 * named `set.<setting>`. Step::data has the part's file, references its SHA-256 (`data`) and each setting as worked out.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/kernel/motion.h"
#include "core/library/build.h"
#include "core/params/names.h"

#include <array>
#include <optional>
#include <string>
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
 * A setting's formula, as Feature::formulas keeps it, worked out in a part of the project, as a formula the library part takes; a plain
 * number typed in inches is a length. Nothing, with the reason in `problem`, when it has no value.
 */
std::optional<std::string> setting_value(const core::params::Names &names, std::string_view scope, const json::Value &formula, std::string &problem);

/** The settings as a step of a library part has them worked out. */
library::Settings settings_of(const Step &step);

/** The part that the step's kept file holds. */
kernel::Result<library::Part> part_of(const Step &step);

/**
 * Where the part goes (R-LIB-005 C6, C7): as people placed it, moved by `move`; when it is joined, its seat on the face with its
 * up along the face's outward normal, and its connector where the hole's axis meets the face, or straight below where people put it.
 */
kernel::Result<kernel::Motion> placement(const Inputs &inputs, const library::Part &part);

/** What a library part's step and that of its footprint both take from the part's feature: file, size, place and joint. */
void take_part(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan);

/** Takes the file of the part `references["part"]`, which the project keeps; a problem when it does not. */
void take_file(Step &step, const core::Model &model);

/** Takes the settings of a library part's feature, worked out in the part of the project that it is in. */
void take_settings(Step &step, const core::Feature &feature, const core::Model &model);

/** Puts a place into the values of a step, as motion_of() reads it. */
void take_motion(Step &step, const kernel::Motion &at);
/** The place that people gave a step, by its values `at0` to `at11`: a turn and a shift. */
kernel::Motion motion_of(const Step &step);

} // namespace eval::model_library
