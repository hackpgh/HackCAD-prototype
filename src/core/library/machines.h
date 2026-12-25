/**
 * @file
 * Machines among the inserted parts (R-LIB-012): where each one moves, where it stands, and which bodies reach into its travel box.
 */
#pragma once

#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <functional>

namespace core::library_commands {

/**
 * The view `machine_travel`: for each machine of a project its name, the corners of its travel box and of its feet where it stands
 * now, also when it is joined to a body, and the bodies that reach into the box (C2, C4). Neither a machine nor a body that only
 * touches the box counts. Builds the bodies, unless a rebuild has them; returns early when `stop` says so.
 */
json::Value machine_travel(const Model &model, const std::function<bool()> &stop = {});

/** The view, for Module::views. */
NamedView machine_view();

/** The same, read apart from the window, as it builds. */
ApartView machine_apart_view();

} // namespace core::library_commands
