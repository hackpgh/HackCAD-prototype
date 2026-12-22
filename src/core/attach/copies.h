/**
 * @file
 * The Sketches panel in the core (R-SKT-038, R-SKT-039): copying a sketch onto a face, tags, and the view `sketches` that lists
 * every sketch with its part, tags and uses.
 */
#pragma once

#include "core/commands.h"
#include "core/model.h"
#include "core/session.h"

#include <string>
#include <vector>

namespace core::attach {

/** `copy_sketch` and `tag_sketch`. */
std::vector<Command> copy_commands();

/** How many features are built from a sketch, besides itself (R-SKT-038 C2): those whose settings name it. A copy is none. */
int uses_of(const Model &model, const std::string &sketch);

/** The view `sketches`: every sketch of the project, in the order of the parts and their steps (R-SKT-038 C1). */
json::Value read_sketches(const Session &session, const json::Value &args);

} // namespace core::attach
