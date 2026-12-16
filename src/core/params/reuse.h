/**
 * @file
 * Commands that tidy up: one parameter for sizes that exist (R-PRM-007), and the order and groups of parameters (R-PRM-005).
 */
#pragma once

#include "core/params/edits.h"
#include "core/session.h"

namespace core::params {

/** Lets a new or an existing parameter give sizes; a new one takes over what the first of them has now. */
Outcome use_parameter(const Model &before, const json::Value &args);

/** The view `shared_size`: why one parameter can't give some sizes, for a menu that offers it. */
json::Value read_shared_size(const Session &session, const json::Value &args);

/** Puts parameters in a group, in another order, or both. */
Outcome arrange_parameters(const Model &before, const json::Value &args);

} // namespace core::params
