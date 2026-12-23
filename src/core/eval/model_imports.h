/**
 * @file
 * The step of a body that came from a file (R-XCH-006 C3, C4, R-XCH-008 C2), and what plan_of() takes from its feature.
 *
 * Step::data has the shape as the project keeps it, a text of kernel::shape_text() or eval::mesh_text(), and Step::references its
 * SHA-256 (`data`), its `kind` (`solid`, `surface` or `mesh`), `as` (`part` or `reference`), the name of the `file` and that of the
 * body in it (`name`). Step::values has `at0` to `at11`: nine numbers of the turn by rows and three of the shift, in mm; and `scale`.
 */
#pragma once

#include "core/eval/plan.h"
#include "core/eval/steps.h"
#include "core/kernel/motion.h"

#include <optional>
#include <string>
#include <string_view>

namespace eval::model_imports {

/** The body at its place. A shape that is not the one that was kept is a failure. */
kernel::Result<Solid> import(const Inputs &inputs);

/** Takes the kept shape, its place and what it is. */
void read_import(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part);

/** Places the body, which has the name that the file gave it. */
void place_import(Plan &plan, Step step, std::string_view part);

/** Whether a body is a reference: it is looked at and measured, never changed or exported. A file's or a library part's. */
bool is_reference(const Body &body);
/**
 * Whether a body is left out of exports and the Print tab (R-XCH-008 C7, R-LIB-004 C2): a reference, a library part inserted as a
 * footprint, or one that is bought.
 */
bool is_left_out(const Body &body);
/** Whether a body has triangles and no exact faces. */
bool is_mesh(const Body &body);

/** An exact shape from a file, and where it stands. */
struct Placed {
    std::string data; ///< The SHA-256 of the kept shape: bodies with the same are one part at several places.
    kernel::Motion at;
};
/** The shape that a body is without any change; nothing when a step changed it, or it did not come from a file. */
std::optional<Placed> unchanged(const Body &body);

} // namespace eval::model_imports
