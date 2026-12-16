/**
 * @file
 * What a sketch has lost and what may be meant (R-HIST-006). Nothing here changes a document: what a person chooses goes
 * through `attach_sketch` and `relink_edge`.
 */
#pragma once

#include "core/session.h"

namespace core::attach {

/** The view `repair`: the faces and edges that a sketch cannot find, with candidates. */
json::Value read_repair(const Session &session, const json::Value &args);

/** The sketches that have lost something, for the view `rebuild`. Reads only what settle() has noted, so it is cheap. */
json::Value sketches_to_check(const Model &model);

} // namespace core::attach
