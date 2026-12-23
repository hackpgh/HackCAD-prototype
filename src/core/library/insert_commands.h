/**
 * @file
 * The commands that insert a library part into a project and change it there (R-LIB-004, R-LIB-005 C6, C7, R-LIB-006), and the
 * views of the inserted parts, the parts list and the joints a part may make (R-LIB-005 C1, C2). The module `library`.
 *
 * `insert_part` keeps the part's file in the project (library::keep) and adds a step `library_part`; a part inserted as
 * Footprint and joined to a body also gets a step `footprint` in each body it cuts into, "Footprint · <part>". `edit_part` changes
 * its mode, size, settings, place, joint or the bodies it cuts into, and adds or removes those steps with it, as one step of undo.
 */
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <vector>

namespace core::library_commands {

/** The commands of the module `library`: `insert_part` and `edit_part`. */
std::vector<Command> commands();

/** Its views: `inserted_parts`, `parts_list` and `part_matches`. */
std::vector<NamedView> views();

/** The parts list (R-LIB-004 C2): the parts inserted as Part or Footprint, counted by part and size. */
json::Value parts_list(const Model &model);

/** The joints that a library part may make with a face that it is dropped on, best first (R-LIB-005 C1, C2): view `part_matches`. */
json::Value read_part_matches(const Session &session, const json::Value &args);

} // namespace core::library_commands
