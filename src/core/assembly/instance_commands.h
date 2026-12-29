/**
 * @file
 * The part of the table of the module `assembly` for instances and sub-assemblies: `insert_instance`, `set_instance`, `move_instances`,
 * `delete_instances`, `create_assembly`, `regroup_instances` and `dissolve_assembly`, and the view `assembly` with all of them.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <vector>

namespace assembly {

std::vector<core::Command> instance_commands();
/** The view `assembly`. */
json::Value instances_view(const core::Session &session, const json::Value &args);

} // namespace assembly
