/**
 * @file
 * The commands that insert a library part into a project and change it there (R-LIB-004, R-LIB-005 C6, C7, R-LIB-006), and the
 * views of the inserted parts, the parts list and the joints a part may make (R-LIB-005 C1, C2). The module `library`.
 *
 * `insert_part` keeps the part's file in the project (library::keep) and adds a step `library_part`; a part inserted as
 * Footprint and joined to a body also gets a step `footprint` in each body it cuts into, "Footprint · <part>". `edit_part` changes
 * its mode, size, settings, place, joint or the bodies it cuts into, and adds or removes those steps with it, as one step of undo.
 * `update_part` takes a newer version of a part that the project uses in place of the copy it keeps (R-LIB-007 C6).
 * `add_part_shape` and `show_part_shape` bring only the shape of a part into a sketch (R-LIB-019).
 */
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/library/part.h"
#include "core/model.h"
#include "core/queries.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <vector>

namespace core::library_commands {

/** The commands of the module `library`: `insert_part`, `edit_part`, `update_part` and those of shape_commands(). */
std::vector<Command> commands();

/** Its views: `inserted_parts`, `parts_list`, `part_matches`, `part_template`, `machine_travel` and `part_shapes`. */
std::vector<NamedView> views();

/** The view `part_template` (R-LIB-009, DLG-LIB-01): a part of the project as a template, with each named size built. */
NamedView template_view();

/** The same, read apart from the window, as it builds. */
ApartView template_apart_view();

/** `add_part_shape` and `show_part_shape`: the shape of a library part in a sketch, as its lines or as a reference (R-LIB-019 C4, C5). */
std::vector<Command> shape_commands();

/** The view `part_shapes` (R-LIB-019 C1, C10): what a library part looks like from each side, or why it has no shape from there. */
NamedView shapes_view();

/** The same, read apart from the window, as it builds. */
ApartView shapes_apart_view();

/**
 * Takes the formulas of `settings` as the settings of a library part in the project's part `in`, `set.<name>`; refuses a locked one
 * (R-LIB-004 C1, C5) and a value outside the limits of a template (R-LIB-009 C3).
 */
std::optional<Refusal> take_settings(Model &model, const std::string &in, const library::Part &part, const std::string &size, Feature &feature,
                                     const json::Value *settings);

/**
 * Cuts the footprint of a library part, or makes its mount, in a body of another part of the project, where `at` and `joint` say; both
 * as edit_part takes them (R-ASM-006 C5). Nothing for a part that is inserted as Part or Reference, and nothing twice at one place.
 */
void cut_into(Applied &result, const std::string &feature, const std::string &body, const json::Value &at, const json::Value &joint);

/** The inserted parts, each with the version of the copy that the project keeps: view `inserted_parts` (UXR-LIB-002). */
json::Value inserted_parts(const Model &model);

/**
 * The parts list (R-LIB-004 C2): the parts inserted as Part or Footprint with every copy that a pattern or a mirror makes
 * (R-LIB-015 C3), counted by part, size, process and the settings that shape the part (C6); a part cut to length says its length, and
 * each line what was changed from the size (C7).
 */
json::Value parts_list(const Model &model);

/** The joints that a library part may make with a face that it is dropped on, best first (R-LIB-005 C1, C2): view `part_matches`. */
json::Value read_part_matches(const Session &session, const json::Value &args);

} // namespace core::library_commands
